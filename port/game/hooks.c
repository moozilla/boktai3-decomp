/* Function entry/exit hooks for the agent harness (port/agent/).
 *
 * port/build_game.py calls port_hook_enter(address, r0..r3) at the start of
 * every game function that has a GBA address and port_hook_exit(address, r0)
 * before each return. With nothing armed both return at the first test.
 *
 * The host arms them through the state block (port_hook_state) and the flag
 * table (port_hook_flags, one byte per ROM halfword):
 *   tracing: append an event per entry/exit to a ring in free GBA address
 *            space (0x02100000; the port maps nothing between EWRAM's end and
 *            IWRAM), optionally only inside one function's calls (root);
 *   flags:   BREAK_ENTER / BREAK_EXIT call the host's hook import, which can
 *            stop there and serve commands (read memory, call functions, run
 *            C snippets) before the game continues.
 * suspend is set by the host while it runs its own calls into the game. */
#include <stdint.h>
#include "host.h"
#include "platform.h"

#define BREAK_ENTER 1u
#define BREAK_EXIT 2u
#define ROM_CODE_BASE 0x08000000u
#define ROM_CODE_SPAN 0x00400000u
#define IWRAM_CODE 0x03000000u
#define IWRAM_CODE_ROM 0x08000350u
#define IWRAM_CODE_SIZE 0x110cu
#define RING_BASE 0x02100000u
#define RING_BYTES 0x00700000u
#define EVENT_WORDS 6u /* kind|address, frame, r0..r3 (exit: r0 = result) */
#define EVENT_EXIT 1u  /* low bit of word 0: addresses are halfword aligned */
#define EVENT_FRAME 0xfffffffeu
#define EVENT_CHANGE 0xfffffffcu
/* The headless ledger records first-entry input ticks in unused wasm RAM. */
#define COVERAGE_TICKS_BASE 0x03800000u

struct HookState {
    uint32_t active;   /* tracing || armed breakpoints: the fast-path test */
    uint32_t tracing;
    uint32_t suspend;
    uint32_t root;     /* trace only inside this function (0 = everything) */
    uint32_t inside;
    uint32_t count;    /* events in the ring */
    uint32_t capacity;
    uint32_t overflow; /* events dropped because the ring was full */
    uint32_t hit_kind; /* last stop: 1 entry, 2 exit */
    uint32_t hit_address;
    uint32_t args[4];  /* entry: r0..r3; exit: result in args[0] */
    uint32_t depth;
    uint32_t frame;
    uint32_t coverage;  /* collect function entries in the port_trace_map bitmap */
    uint32_t coverage_tick; /* input polls already sampled, in first-entry mode */
};

static struct HookState state = {0, 0, 0, 0, 0, 0, RING_BYTES / (4 * EVENT_WORDS)};
static uint8_t flags[ROM_CODE_SPAN / 2];

PORT_IMPORT(hook) void port_host_hook(uint32_t kind, uint32_t address);
void port_trace(uint32_t address);

struct HookState *port_hook_state(void) { return &state; }
uint8_t *port_hook_flags(void) { return flags; }
uint32_t port_hook_ring(void) { return RING_BASE; }

void port_hook_unwind(void)
{
    state.depth = 0;
    state.inside = 0;
    state.suspend = 0;
}

static uint32_t index_of(uint32_t address)
{
    if (address - IWRAM_CODE < IWRAM_CODE_SIZE)
        address = address - IWRAM_CODE + IWRAM_CODE_ROM;
    return (address - ROM_CODE_BASE) >> 1;
}

static void append(uint32_t word0, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    uint32_t *event;
    if (state.count >= state.capacity) {
        state.overflow++;
        return;
    }
    event = (uint32_t *)(uintptr_t)(RING_BASE + state.count * 4 * EVENT_WORDS);
    event[0] = word0;
    event[1] = state.frame;
    event[2] = a0;
    event[3] = a1;
    event[4] = a2;
    event[5] = a3;
    state.count++;
}

/* Studio can follow one actor field while tracing. Sample at C boundaries
 * only. An event identifies the interval of a change, including inside
 * nested callbacks. A cartridge store requires an independent ROM replay.
 * Existing traces, including their fourth argument, keep the same format. */
static uint32_t sample_address, sample_width, sample_value;

static uint32_t sample(void)
{
    const uint8_t *p = (const uint8_t *)(uintptr_t)sample_address;
    uint32_t value = p[0];
    if (sample_width >= 2)
        value |= (uint32_t)p[1] << 8;
    if (sample_width == 4)
        value |= (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    return value;
}

int port_hook_sample(uint32_t address, uint32_t width)
{
    if (!address && !width) {
        sample_address = 0;
        return 1;
    }
    if (width != 1 && width != 2 && width != 4)
        return 0;
    if (address - 0x02000000u > 0x40000u - width &&
        address - 0x03000000u > 0x8000u - width)
        return 0;
    sample_address = address;
    sample_width = width;
    sample_value = sample();
    return 1;
}

static void record(uint32_t word0, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    if (sample_address) {
        uint32_t value = sample();
        if (value != sample_value) {
            append(EVENT_CHANGE, sample_address, sample_value, value, sample_width);
            sample_value = value;
        }
    }
    append(word0, a0, a1, a2, a3);
}

void port_hook_frame(uint32_t frame)
{
    state.frame = frame;
    if (state.tracing && !state.suspend && !state.root)
        record(EVENT_FRAME, frame, 0, 0, 0);
}

extern uint32_t port_lag_armed;
void port_lag_enter(uint32_t address);

static inline void enter(uint32_t address, uint32_t trace, uint32_t a0, uint32_t a1,
                         uint32_t a2, uint32_t a3)
{
    uint32_t i;
    if (port_lag_armed) port_lag_enter(address & ~1u);
    if (state.coverage && !state.suspend) {
        port_trace(trace - IWRAM_CODE < IWRAM_CODE_SIZE ? trace - IWRAM_CODE + IWRAM_CODE_ROM : trace);
        if (state.coverage == 2) {
            uint32_t index = index_of(trace);
            uint32_t *ticks = (uint32_t *)(uintptr_t)COVERAGE_TICKS_BASE;
            if (index < ROM_CODE_SPAN / 2 && !ticks[index])
                ticks[index] = state.coverage_tick + 1;
        }
    }
    if (!state.active || state.suspend)
        return;
    state.depth++;
    if (state.tracing) {
        if (address == state.root)
            state.inside++;
        if (!state.root || state.inside)
            record(address & ~1u, a0, a1, a2, a3);
    }
    i = index_of(address);
    if (i < sizeof(flags) && (flags[i] & BREAK_ENTER)) {
        state.hit_kind = 1;
        state.hit_address = address & ~1u;
        state.args[0] = a0;
        state.args[1] = a1;
        state.args[2] = a2;
        state.args[3] = a3;
        port_host_hook(1, address & ~1u);
    }
}

void port_hook_enter(uint32_t address, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    enter(address, address, a0, a1, a2, a3);
}

void port_hook_enter_replacement(uint32_t address, uint32_t trace, uint32_t a0, uint32_t a1,
                                 uint32_t a2, uint32_t a3)
{
    enter(address, trace, a0, a1, a2, a3);
}

void port_hook_exit(uint32_t address, uint32_t result)
{
    uint32_t i;
    if (!state.active || state.suspend)
        return;
    if (state.depth)
        state.depth--;
    if (state.tracing) {
        if (!state.root || state.inside)
            record((address & ~1u) | EVENT_EXIT, result, 0, 0, 0);
        if (address == state.root && state.inside)
            state.inside--;
    }
    i = index_of(address);
    if (i < sizeof(flags) && (flags[i] & BREAK_EXIT)) {
        state.hit_kind = 2;
        state.hit_address = address & ~1u;
        state.args[0] = result;
        port_host_hook(2, address & ~1u);
    }
}
