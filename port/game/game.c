/* Full-game entry for the source port: runs the original AgbMain. Time passes
 * only at wait points (BIOS waits, spin loops), where core timing draws
 * scanlines, raises interrupts and presents each frame to the host. */
#include "platform.h"
#include "devices.h"
#include "hw.h"
#include "host.h"

void AgbMain(void);
int port_video_init(void);
const uint16_t *port_video_framebuffer(void);
int port_code_invoke(uint32_t address);
void port_bus_enable_spin(int enabled);
void port_timing_unwind(void);
void port_hook_unwind(void);

static uint32_t frames;
static int reset_pending;
static uint32_t solar_level = 232; /* the hardware model's default: no sunlight */
static uint8_t save_stage[HW_SAVE_MAX];

static int solar_skip(uint32_t address);

static int invoke(void *context, uint32_t address)
{
    (void)context;
    if (solar_skip(address)) return 0;
    /* The BIOS dispatcher leaves the CPU's BIOS latch at E25EF004 while the
     * handler runs and E55EC002 once it has returned (core/memory.c). The port
     * models only the second: with HBlank interrupts on, switching the 16 KiB
     * window twice per interrupt cost ~500 rewrites per frame, and no handler
     * is known to read through NULL. */
    if (port_code_invoke(address) < 0) {
        port_host_fatal("interrupt handler at unknown address", address);
        __builtin_trap();
    }
    port_bios_open_bus(PORT_BIOS_AFTER_IRQ);
    return 0;
}

void port_bus_frame_elapsed(void);
void port_watchdog(const char *what, uint32_t value) { port_host_log(what, value); }

void port_hook_frame(uint32_t frame);
static int lag_frame;
static int solar_armed, solar_driving, lag_armed;
static void frame(void)
{
    Hw *hw = port_devices_hardware();
    port_bus_frame_elapsed();
    /* SoundMain leaves one VBlank of mixed PCM in the hardware model. */
    if (hw->audio_frames) {
        port_host_audio(hw->audio_buffer, (uint32_t)hw->audio_frames, hw->audio_rate);
        hw->audio_frames = 0;
    }
    /* A lag VBlank is hardware time only: no movie frame, keys unchanged. */
    if (lag_frame) return;
    port_hook_frame(frames);
    uint32_t keys = port_host_frame(port_video_framebuffer(), frames++);
    hw_set_keys(port_devices_hardware(), (uint16_t)(keys & 0x3ff));
}


/* Lag VBlanks: the ROM's VBlanks that fire while the game is still working on a
 * frame (its CPU time runs past the next VBlank). The port runs game code in no
 * time, so it has none. A recipe can supply the ROM's recorded schedule (movie
 * "vblanks", tools/portcov/vblanks.py; the harness's "vblanks" command measures
 * it): the VBlank handler's entry count at each entry to the frame wait. At each
 * wait the port runs whole extra frames (scanlines, every interrupt, sound,
 * timers) until its own handler count reaches the ROM's. The schedule is
 * hardware timing, like the pad: no game memory is written. Pairs (K, N): from
 * the K-th wait on, the target is N + (waits since K); wait 0 starts at 0. */
#define LAG_WAIT 0x08213F80u     /* InterruptsAndVideo_WaitForVBlank */
#define LAG_HANDLER 0x08213FD8u  /* InterruptsAndVideo_OnVBlank */
#define LAG_PAIRS 16384u
uint32_t port_lag_armed;
static uint32_t lag_pairs[2 * LAG_PAIRS], lag_count, lag_next;
/* waits, handler entries, extra frames run, waits where the port was ahead, stalls */
static uint32_t lag_stats[5];

uint32_t *port_lag_schedule(uint32_t pairs)
{
    unsigned i;
    if (pairs > LAG_PAIRS) return 0;
    lag_count = pairs;
    lag_next = 0;
    for (i = 0; i < 5; i++) lag_stats[i] = 0;
    lag_armed = 1;
    port_lag_armed = 1;
    return lag_pairs;
}

uint32_t *port_lag_stats(void) { return lag_stats; }

static uint32_t lag_target(uint32_t wait)
{
    while (lag_next < lag_count && lag_pairs[2 * lag_next] <= wait) lag_next++;
    if (!lag_next) return wait;
    return lag_pairs[2 * lag_next - 1] + (wait - lag_pairs[2 * lag_next - 2]);
}

/* Solar timer interrupts. The sensor handler (Solar_OnTimerInterrupt, timer 3,
 * about 22 overflows a frame) clocks the light sensor once per interrupt, so a
 * conversion's length in frames is set by how many interrupts the CPU takes.
 * On the GBA an overflow that comes while timer 3 is still pending and
 * interrupts are masked (SoundMainRAM in the VCount handler, mostly) is lost:
 * the ROM runs the handler about 20 times a frame, the port, whose game code
 * takes no time, all 22. The timer's phase also depends on the cycle at which
 * Solar_InitTimer ran. A recipe can supply the ROM's recorded handler count at
 * each entry to a solar function (movie "solarIrqs", tools/portcov/solar_irqs.mjs;
 * the harness's "solarirqs" command measures it). The port then takes no
 * interrupt of its own from the solar handler's slot: at each such entry it
 * runs the game's handler until its count reaches the ROM's, and applies each
 * sensor change after the handler call the ROM applied it after. Like the
 * pad, this is input; the game's own handler computes every reading.
 *
 * Nesting. IntrMain lets timer 3 interrupt its own handler: about one call in
 * a thousand comes while the previous one is still running (another
 * interrupt delayed the outer call until the timer overflowed again). The
 * outer call then finishes with the values it loaded before the inner call,
 * so a GPIO clock edge or a counter increment can be lost. The CPU takes an
 * interrupt between two instructions; what the outer call has done by then
 * is the data accesses (loads and stores, not literal-pool loads) it has
 * made. The schedule's "nested" list gives each nested call as [N, K, A, D, S]:
 * handler call N (zero-based) came after K data accesses of the call it
 * interrupted, the K-th at address A, that call at depth D (1: outermost),
 * after the ROM's S-th sync. The port's build puts a preemption
 * point after every data access of the replayed handler (port/build_game.py
 * PREEMPTIBLE), in source order with no load reused across it, and delivers
 * the nested call at the K-th; A checks that the port's K-th access is the
 * ROM's (the same C, compiled by agbcc and by clang, makes the same accesses
 * in the same order, or the replay reports a mismatch).
 *
 * Depth 0. The interrupt can also come while another solar function runs, as
 * when Solar_InitTimer enables it and Solar_StartMeasurement then clears the
 * counter: a call before that store is undone by it, one after is not. A nest
 * at depth 0 is a call after K data accesses the solar functions made since
 * the last sync, the S-th (Solar_StopMeasurement and the Solar_Disable it
 * calls both read the enabled flag first: K and A alone do not tell them
 * apart); the port's build puts preemption points in those functions too. */
#define SOLAR_HANDLER 0x08243D28u   /* Solar_OnTimerInterrupt */
#define SOLAR_SYNCS (1u << 21)
#define SOLAR_LUX 4096u
#define SOLAR_NEST (1u << 16)
#define SOLAR_LEVELS 8u
static const uint32_t solar_sync_functions[] = {
    0x08243C10u, /* Solar_InitTimer */
    0x08243CDCu, /* Solar_ShutdownTimer */
    0x08243E10u, /* Solar_Enable */
    0x08243E30u, /* Solar_Disable */
    0x08243E4Cu, /* Solar_StartMeasurement */
    0x08243E8Cu, /* Solar_StopMeasurement */
    0x08243EB8u, /* Solar_GetMeasurement */
    0x08243ED8u, /* Solar_IsEnabled */
    0x08243EE4u, /* Solar_GetMeasurementPhase */
    0x08243EF0u, /* Solar_GetInterruptCounter */
    0x08219B24u, /* Input_UpdatePadStates: every poll sees the ROM's state */
};
void port_game_set_solar(uint32_t level);
static void solar_nest_at(uint32_t address, const uint32_t *accesses);
/* The handler count's increase at each sync (the movie's deltas; t77's 733,000 polls make about
 * 1.5 million syncs), then the sensor changes and nested calls. */
static uint16_t solar_deltas[SOLAR_SYNCS];
static uint32_t solar_counts[2 * SOLAR_LUX + 5 * SOLAR_NEST], solar_sync_count, solar_lux_count,
    solar_lux_next, solar_nest_count, solar_nest_next, solar_target;
/* syncs, handler entries, handler calls driven, syncs where the port was ahead,
 * stalls, timer interrupts not taken, syncs past the end of the schedule, the
 * first sync that stalled or was ahead plus one, nested calls delivered, and
 * nested calls the port could not deliver where the ROM took them (its
 * access there was at another address, or the outer call ended first) */
#define SOLAR_STATS 10u
static uint32_t solar_stats[SOLAR_STATS];
/* Per active handler level: the data accesses it has made. Level 0: the data accesses the
 * other solar functions made since the last sync (a nest at depth 0). */
static uint32_t solar_level_accesses[SOLAR_LEVELS], solar_levels, solar_level0_accesses;
/* port_solar_trace(1): each call's access count and the FNV-1a hash of the addresses, logged
 * when it returns, as the harness's "solartrace" does on the ROM (solar_irqs.mjs order). */
static uint32_t solar_level_hash[SOLAR_LEVELS], solar_trace;
void port_solar_trace(uint32_t on) { solar_trace = on; }

uint32_t *port_solar_schedule(uint32_t syncs, uint32_t changes, uint32_t nested)
{
    unsigned i;
    if (syncs > SOLAR_SYNCS || changes > SOLAR_LUX || nested > SOLAR_NEST) return 0;
    solar_sync_count = syncs;
    solar_lux_count = changes;
    solar_lux_next = 0;
    solar_nest_count = nested;
    solar_nest_next = 0;
    solar_target = 0;
    solar_levels = 0;
    for (i = 0; i < SOLAR_STATS; i++) solar_stats[i] = 0;
    solar_armed = 1;
    port_lag_armed = 1;
    return solar_counts;
}

/* A paused Studio recording may resume under direct control. Restore live
 * timer 3 overflows without restarting the conversion already in flight. */
int port_solar_playback(int keep)
{
    if (!keep && solar_armed) {
        solar_armed = 0;
        port_lag_armed = lag_armed;
    }
    return solar_armed;
}

uint32_t *port_solar_stats(void) { return solar_stats; }
uint16_t *port_solar_deltas(void) { return solar_deltas; }

static const uint32_t *solar_nest(uint32_t n)
{
    return solar_counts + 2 * solar_lux_count + 5 * n;
}

/* With a schedule the handler runs only from it: the port's own overflow is not taken. */
static int solar_skip(uint32_t address)
{
    if (!solar_armed || solar_driving || (address & ~1u) != SOLAR_HANDLER) return 0;
    solar_stats[5]++;
    return 1;
}

/* One handler call from the schedule, at the top level or nested. */
static int solar_call(void)
{
    /* IntrMain's table slot for timer 3 (port/core/timing.c order). */
    uint32_t target = *(volatile uint32_t *)(uintptr_t)0x03003A18u, before = solar_stats[1];
    const uint32_t *changes = solar_counts;
    int driving = solar_driving;
    while (solar_lux_next < solar_lux_count && changes[2 * solar_lux_next] <= solar_stats[1]) {
        port_game_set_solar(changes[2 * solar_lux_next + 1]);
        solar_lux_next++;
    }
    if ((target & ~1u) != SOLAR_HANDLER || solar_levels >= SOLAR_LEVELS) return 0;
    solar_level_accesses[solar_levels] = 0;
    solar_level_hash[solar_levels] = 2166136261u;
    solar_levels++;
    solar_driving = 1;
    (void)invoke(0, target);
    if (solar_trace) {
        port_host_log("solar call accesses", solar_level_accesses[solar_levels - 1]);
        port_host_log("solar call hash", solar_level_hash[solar_levels - 1]);
    }
    solar_driving = driving;
    solar_levels--;
    /* Back at the top level: a nested call the ROM took inside a call that has
     * ended, which the port never reached (a depth-0 call is still to come). */
    while (!solar_levels && solar_nest_next < solar_nest_count &&
           (solar_nest(solar_nest_next)[0] < solar_stats[1] ||
            (solar_nest(solar_nest_next)[0] == solar_stats[1] && solar_nest(solar_nest_next)[3]))) {
        solar_stats[9]++;
        solar_nest_next++;
    }
    return solar_stats[1] != before;
}

static int solar_drive(void)
{
    if (!solar_call()) return 0;
    solar_stats[2]++;
    return 1;
}

/* A preemption point in the replayed handler (port/build_game.py): address 0
 * at its entry, else after a data access at that address. */
void port_preempt_point(uint32_t address)
{
    uint32_t level, *accesses;
    if (!solar_armed) return;
    if (!solar_levels) {
        /* Level 0, a solar function outside the handler: counted from its sync (solar_enter,
         * which also delivers a nest before the first access), so not at its entry. */
        if (solar_driving || !address) return;
        ++solar_level0_accesses;
        solar_nest_at(address, &solar_level0_accesses);
        return;
    }
    level = solar_levels - 1;
    accesses = &solar_level_accesses[level];
    if (address) {
        ++*accesses;
        if (solar_trace) {
            uint32_t h = solar_level_hash[level], i;
            for (i = 0; i < 4; i++) h = (h ^ ((address >> (8 * i)) & 0xFFu)) * 16777619u;
            solar_level_hash[level] = h;
        }
    }
    solar_nest_at(address, accesses);
}

/* Deliver the nested calls the ROM took here: after *accesses data accesses of the current
 * call (or of level 0), the last at address. */
static void solar_nest_at(uint32_t address, const uint32_t *accesses)
{
    const uint32_t *nest;
    while (solar_nest_next < solar_nest_count) {
        nest = solar_nest(solar_nest_next);
        /* The next nested call interrupts this call at this access: no handler
         * call began since the ROM's previous one, and the call is at the depth
         * the ROM's was (two nested calls can come at the same access count, the
         * second in the outer call after the first returned). */
        if (nest[0] != solar_stats[1] || nest[1] != *accesses || nest[3] != solar_levels ||
            (!solar_levels && nest[4] != 0xFFFFFFFFu && nest[4] != solar_stats[0]))
            return;
        solar_nest_next++;
        if (address != nest[2]) { solar_stats[9]++; continue; }
        if (solar_call()) solar_stats[8]++;
        else solar_stats[9]++;
    }
}

static void solar_enter(uint32_t address)
{
    unsigned i;
    uint32_t target;
    if (address == SOLAR_HANDLER) { solar_stats[1]++; return; }
    for (i = 0; i < sizeof(solar_sync_functions) / sizeof(solar_sync_functions[0]); i++)
        if (address == solar_sync_functions[i]) break;
    if (i == sizeof(solar_sync_functions) / sizeof(solar_sync_functions[0])) return;
    if (solar_stats[0] >= solar_sync_count) { solar_stats[0]++; solar_stats[6]++; return; }
    target = solar_target += solar_deltas[solar_stats[0]++];
    while (solar_stats[1] < target)
        if (!solar_drive()) { solar_stats[4]++; break; }
    if (solar_stats[1] > target) solar_stats[3]++;
    if (solar_stats[1] != target && !solar_stats[7]) solar_stats[7] = solar_stats[0];
    /* Level 0 counts from here inside a solar function; at the input poll (the last sync) a
     * level-0 nest cannot come. */
    solar_level0_accesses = 0;
    if (i + 1 < sizeof(solar_sync_functions) / sizeof(solar_sync_functions[0]))
        solar_nest_at(0, &solar_level0_accesses);
}

void port_lag_enter(uint32_t address)
{
    uint32_t target, before, line;
    if (solar_armed && !solar_driving) solar_enter(address);
    else if (solar_armed && address == SOLAR_HANDLER) solar_stats[1]++;
    if (!lag_armed) return;
    if (address == LAG_HANDLER) { lag_stats[1]++; return; }
    if (address != LAG_WAIT || lag_frame) return;
    target = lag_target(lag_stats[0]++);
    while (lag_stats[1] < target) {
        before = lag_stats[1];
        lag_frame = 1;
        for (line = 0; line < 2 * 228 && lag_stats[1] == before; line++)
            if (port_run_scanline() < 0) break;
        lag_frame = 0;
        if (lag_stats[1] == before) { lag_stats[4]++; break; }
        lag_stats[2]++;
    }
    if (lag_stats[1] > target) lag_stats[3]++;
}

void port_system_call(unsigned number) { hw_system_call(number); }

/* Stop the live C call stack at SWI 0. The host restores the shadow stack
 * pointer and enters the restart export in the same wasm instance. */
static void soft_reset(void *context)
{
    (void)context;
    reset_pending = 1;
    __builtin_trap();
}

int port_game_reset_pending(void) { return reset_pending; }

int port_game_resume(void)
{
    if (!reset_pending) return -1;
    reset_pending = 0;
    port_timing_unwind();
    port_hook_unwind();
    port_bus_enable_spin(1);
    AgbMain();
    return 0;
}

/* Hot reload (port/hot_build.py, port/web/worker.js). The host stops the running
 * instance at the exit of TaskSystem_RunFrame, back in AgbMain's endless loop, and
 * instantiates a rebuilt module on the same memory: every game and port variable is
 * already there, only the wasm call stack is gone. The new instance re-enters the loop. */
void TaskSystem_RunFrame(void);
void port_game_continue(void)
{
    for (;;)
        TaskSystem_RunFrame();
}

/* 0 = bright sunlight .. 255 = dark (the cartridge's light sensor). */
void port_game_set_solar(uint32_t level)
{
    solar_level = level > 255 ? 255 : level;
    if (port_devices_hardware()) hw_set_solar(port_devices_hardware(), solar_level);
}

/* The replay attaches its cable before power-on. */
static enum BikePeerKind bike_peer;
static uint8_t distribution_peer;
static enum RfuPeerKind rfu_kind;
void port_game_attach_bike_lobby_peer(void) { bike_peer = BIKE_PEER_LOBBY; }
void port_game_attach_bike_race_peer(void) { bike_peer = BIKE_PEER_RACE; }
void port_game_attach_distribution_peer(void) { distribution_peer = 1; }
void port_game_attach_rfu_adapter(void) { rfu_kind = RFU_PEER_ADAPTER; }
void port_game_attach_rfu_crossover_fruit(void) { rfu_kind = RFU_PEER_CROSSOVER_FRUIT; }
void port_game_attach_rfu_crossover_signal_loss(void) { rfu_kind = RFU_PEER_CROSSOVER_SIGNAL_LOSS; }
void port_game_attach_rfu_crossover_recovery(void) { rfu_kind = RFU_PEER_CROSSOVER_RECOVERY; }
void port_game_attach_rfu_crossover_request_error(void) { rfu_kind = RFU_PEER_CROSSOVER_REQUEST_ERROR; }
void port_game_attach_rfu_crossover_wrong_serial(void) { rfu_kind = RFU_PEER_CROSSOVER_WRONG_SERIAL; }
void port_game_attach_rfu_crossover_oversize_status(void) { rfu_kind = RFU_PEER_CROSSOVER_OVERSIZE_STATUS; }
void port_game_attach_rfu_crossover(int player_wins, int timeout_rounds)
{
    if (timeout_rounds == 4)
        rfu_kind = RFU_PEER_CROSSOVER_FOUR_TIMEOUTS;
    else if (timeout_rounds)
        rfu_kind = RFU_PEER_CROSSOVER_TIMEOUT;
    else
        rfu_kind = player_wins ? RFU_PEER_CROSSOVER_WIN : RFU_PEER_CROSSOVER;
}

/* A faulty RTC (recipe "rtcFault", the harness's "rtcfault"): kind HW_RTC_STATUS sets the
 * status register the game reads at boot (value), HW_RTC_ABSENT removes the chip. */
static uint32_t rtc_fault_kind, rtc_fault_value;
void port_game_set_rtc_fault(uint32_t kind, uint32_t value)
{
    rtc_fault_kind = kind;
    rtc_fault_value = value;
    if (port_devices_hardware()) hw_set_rtc_fault(port_devices_hardware(), kind, value);
}

/* RTC wall clock in seconds since 1970 (the host passes local time). */
void port_game_set_time(uint32_t unix_seconds) { port_devices_set_time((int64_t)unix_seconds); }

/* Battery save (EEPROM, 8 KiB, emulator .sav byte order). The host writes a
 * save into the stage buffer before port_game_run and polls for changes. */
uint8_t *port_game_save_stage(void) { return save_stage; }
int port_game_save_dirty(void)
{
    Hw *hw = port_devices_hardware();
    return hw && hw->save_dirty;
}
const uint8_t *port_game_save_data(void)
{
    Hw *hw = port_devices_hardware();
    if (!hw) return 0;
    hw_save_clean(hw);
    return hw->save;
}
uint32_t port_game_save_size(void) { return 8192; }

int port_game_run(uint32_t save_size)
{
    if (port_rom_size() < 0x200000) return -1;
    port_devices_init(NULL, NULL);
    port_devices_set_game(invoke, frame, NULL);
    port_devices_hardware()->host.reset = soft_reset;
    hw_open_bus = port_bios_open_bus;
    hw_set_solar(port_devices_hardware(), solar_level);
    port_devices_hardware()->bike_peer = bike_peer;
    port_devices_hardware()->distribution_peer = distribution_peer;
    port_devices_hardware()->rfu_kind = rfu_kind;
    hw_set_rtc_fault(port_devices_hardware(), rtc_fault_kind, rtc_fault_value);
    /* AgbMain's Eeprom_SetCapacity(64) keeps a save already configured. */
    hw_save_configure(port_devices_hardware(), HW_SAVE_EEPROM_8K);
    if (save_size == 8192) hw_save_load(port_devices_hardware(), save_stage, save_size);
    if (port_video_init() < 0) return -2;
    port_bus_enable_spin(1);
    AgbMain();
    return 0;
}
