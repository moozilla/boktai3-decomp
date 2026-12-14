// Headless mGBA harness for Boktai 3 reverse engineering.
//
// Runs the ROM from a command script and records:
//   * screenshots (PPM) on demand
//   * code coverage: every executed ROM/IWRAM/EWRAM address, with ARM/Thumb mode
//   * data coverage: every ROM byte read by a load (including DMA), with the
//     PC of the first instruction that read it
//
// Usage: harness ROM SCRIPT OUTDIR
//
// Script commands (one per line, # comments):
//   wait N              run N frames with no keys held
//   hold KEYS N         hold keys (e.g. A, START, A+UP) for N frames
//   tap KEYS            hold for 2 frames, release for 8
//   shot NAME           write OUTDIR/NAME.ppm
//   save NAME / load NAME   savestate to/from OUTDIR/NAME.ss
//   record PATH         start recording video and audio (mGBA's FFmpeg
//                       encoder, H.264/AAC in MP4, 4x scaled; needs an mGBA
//                       built with FFmpeg); "stoprecord" ends it (so does exit)
//   loadstate PATH      load an mGBA savestate (raw or PNG, e.g. one Centaur
//                       wrote); PATH relative to the script's directory
//   savefull PATH       write a raw mGBA savestate that also carries the cartridge's
//                       save data (extdata), so "loadstate PATH" in a fresh harness
//                       resumes exactly here (tools/pilot/checkpoint.mjs); PATH relative
//                       to OUTDIR. Tick counts restart at 0 in the new run.
//   dump NAME ADDR:LEN  raw memory dump (hex address and length)
//   peek ADDR           print the word, halfword and byte at ADDR (hex) read through the bus
//   watch ADDR:LEN      log stores into a RAM range (hex) to stderr
//   poke ADDR[:SIZE] V  write V (hex) to memory once (SIZE 1/2/4, default 4)
//   freeze ADDR[:SIZE] V  same, rewritten before every frame; "unfreeze" clears
//   lux N               solar sensor reading (0-255, game treats lower as brighter)
//   cable bike-lobby|bike-race|data-distribution  attach a modeled multiplayer peer (mGBA 0.11)
//   cable rfu-adapter   attach a modeled Wireless Adapter with an empty peer list (mGBA 0.11)
//   cable rfu-crossover attach a modeled RFU child to the Wireless Adapter
//   cable rfu-crossover-win uses the same model with a loss on the child's side
//   cable rfu-crossover-timeout allows the first round to time out before a decisive second round
//   cable rfu-crossover-four-timeouts allows four rounds to time out before the decisive fifth
//   cable rfu-crossover-fruit sends three different fruit to Boktai during the round
//   cable rfu-crossover-signal-loss reports zero slot strength after the first round status
//   cable rfu-crossover-recovery restores slot strength after a bounded run of zero reports
//   cable rfu-crossover-request-error rejects the first round status transfer
//   cable rfu-crossover-wrong-serial advertises a child with RFU serial 0x002A
//   cable rfu-crossover-oversize-status appends a byte to the first child status packet
//   rtc SECONDS         set the cartridge clock (unix seconds, UTC); it stays there
//   rtcfault status HEX | rtcfault absent  a faulty clock chip: the status register the game reads
//                       at boot, or no chip (an input pin keeps the level last driven onto it)
//   rtcrun SECONDS      the same, then the clock advances one GBA frame (280,896
//                       cycles) per counted tick (input poll), in whole ms; as the
//                       port's openSession({ runClock }) does
//   solarirqs HANDLER SYNC...  record solar timer interrupts to OUTDIR/solarirqs.tsv: the HANDLER's
//                       entry count at each SYNC function entry ("s K N F"), after which each lux
//                       command came ("l N V"), handler entries nested in the handler ("n N PC K A D":
//                       after the K-th data access of the call at depth D, at address A, by the
//                       instruction at PC; D = 0: inside another solar function, after K data
//                       accesses since the last sync, PC 0; S syncs logged before it: "n N PC K A
//                       D S"), "end SYNCS N POLLS NESTED"
//                       (tools/portcov/solar_log.mjs)
//   solartrace          with solarirqs: also each handler call's data accesses as "c K H" when it
//                       returns (K accesses, H their addresses' FNV-1a hash; inner calls first), to
//                       check the port's compiled handler makes the same ones (solar_irqs.mjs order)
//   vblanks WAIT HANDLER  record lag VBlanks to OUTDIR/vblanks.tsv: count entries to the
//                       VBlank wait WAIT and to the VBlank handler HANDLER (hex Thumb entries,
//                       each observed at its first PC-relative literal load). Sparse lines:
//                       "w K N" (handler entries N at the K-th wait entry, when not the previous
//                       wait's N + 1), "p T N" (at input poll T, when not the previous poll's
//                       N + 1), "end WAITS N POLLS" (tools/portcov/vblanks.py)
//   trace on|off        enable coverage recording (default on)
//   probe NAME ADDR     log registers before executing ADDR (hex) to probes.tsv
//   probemem NAME ADDR rN+OFF:SIZE ...  a probe that also reads memory at register + hex offset
//                       (SIZE 1, 2 or 4, at most 8) to probemem.tsv, keyed by probes.tsv sequence
//   watchpc ADDR LO HI  arm a latch: set when ADDR (hex) executes with r0 in
//                       [LO, HI] (decimal), e.g. Text_LookupString of a string
//   tick ADDR           the function holdt counts (hex), e.g. the game's input read
//   fasttick ADDR       count at a Thumb literal load at entry or immediately after PUSH.
//                       Samples can differ from tick in the stack written by PUSH.
//   tickdump NAME TICKS ADDR:LEN[,ADDR+OFFSET:LEN,...]  append the regions to OUTDIR/NAME.bin at the
//                       entry to each selected tick (decimal FROM:TO, end exclusive, or a comma-separated list).
//                       ADDR+OFFSET follows a RAM pointer; ADDR+O1+O2[+O3]:LEN follows a chain
//                       (each intermediate word read at pointer+Oi). task:L:D+O:LEN reads the first
//                       live task in gTaskLists[L] whose destroy callback is D (Thumb bit ignored);
//                       taskn:L:D:LEN writes the count of those tasks. Absent or broken: zeros.
//                       "keyinput" reads the current KEYINPUT halfword through the bus.
//   (env BOKTAI3_KEY_TICK_PC=hex enables keypad-load counting during untraced frames)
//   holdt KEYS N        hold keys (NONE for none) until ADDR has run N more times:
//                       inputs keyed to game ticks, so lag frames do not shift them
//   waitpc MAX [N]      run until the armed latch is set (N times, default 1; at most MAX frames;
//                       the rest of that frame runs too), then disarm it
//   unprobe             remove all probes; probes also work with trace off
//   (env BOKTAI3_SAV=file.sav loads a battery save first)
//   (env BOKTAI3_EXEC_ONLY=1 records executed addresses without ROM data reads)
//   (env BOKTAI3_EXEC_BRANCHES=1 records only branch targets, at full speed; see h_setActiveRegion)
//   mark NAME           start a new coverage segment: subsequent coverage is
//                       written to OUTDIR/cov-NAME.* in addition to the totals
//   portcov-v3 N MODE   compare N input polls to OUTDIR/portcov-expected.bin
//                       MODE is check or trace. Trace ends at the final observation.
//   covstage            let covcall/covblock run without portcov-v3 (no comparison; after fasttick),
//                       to stage a recipe's scene for probes
//   covcall TICK PROC [ARG...]   call a loaded GCL procedure on the first
//                       scheduler entry after the zero-based input poll TICK
//   covblock TICK ADDR HEX  write a synthesized GCL block (hex bytes) at the EWRAM
//                       address ADDR (hex) and run Script_RunBlock(ADDR, 0) on the
//                       first scheduler entry after poll TICK; ordered with covcall
//   covbody FIRST LAST ID MODE  observe one scene body on each inclusive poll
//   covwarp FIRST LAST observe the active Warp Circle's sprite lift
//   covresult FIRST LAST observe the active forge Result Menu
//   covhead FIRST LAST observe the Vanargand Head foreground sprite
//   covpile FIRST LAST observe the outdoor Pile Driver sprite
//   covtask FIRST LAST ID POS WIDTH HP  observe the task with this ID in the 14 priority lists,
//                       with its position (3 axes of WIDTH 2 or 4 bytes at hex offset POS) and
//                       health (s16 at hex offset HP); offset 0 means none

#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/config.h>
#include <mgba/core/serialize.h>
#include <mgba/gba/interface.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/arm/isa-inlines.h>
#include <mgba-util/vfs.h>
#if __has_include(<mgba-util/image.h>)  // mGBA 0.11 (tools/mgba/build_mgba.sh): savestates match Centaur's
#include <mgba-util/image.h>
#include <mgba/internal/gba/io.h>
#include "../../port/include/bike_peer.h"
#include "../../port/include/distribution_peer.h"
#include "../../port/include/rfu_code.h"
#include "../../port/include/rfu_peer.h"
#define HAS_CABLE_PEER 1
typedef mColor color_t;
#define desiredVideoDimensions baseVideoSize
#endif

#ifdef USE_FFMPEG
#include "feature/ffmpeg/ffmpeg-encoder.h"
#endif
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <stdint.h>
#include <ctype.h>
#include <errno.h>

#include "../studio/experiments/observe.h"
#include "../studio/experiments/draw_trace.h"
#include "portcov_projection.h"

#define ROM_SIZE 0x1000000

static struct mCore* core;
#ifdef HAS_CABLE_PEER
static uint16_t bike_parent_word;
static enum BikePeerKind bike_peer_kind;
static struct BikeRacePeer bike_race_peer;
static bool distribution_parent;
static enum RfuPeerKind rfu_kind;
static struct RfuPeer rfu_peer;
static uint32_t rfu_send_word;
static struct mTimingEvent distribution_event;

static void cable_reset(struct GBASIODriver* driver) {
	bike_race_peer = (struct BikeRacePeer) {0};
	rfu_peer_reset(&rfu_peer);
	if (driver->p)
		mTimingDeschedule(&driver->p->p->timing, &distribution_event);
}

static void distribution_finish(struct mTiming* timing, void* context, uint32_t late) {
	struct GBASIO* sio = context;
	uint16_t words[4];
	if (sio->mode != GBA_SIO_MULTI || !GBASIOMultiplayerIsIrq(sio->siocnt)) return;
	distribution_exchange(sio->p->memory.io[GBA_REG(SIOMLT_SEND)], words);
	GBASIOMultiplayerFinishTransfer(sio, words, late);
	mTimingSchedule(timing, &distribution_event, DISTRIBUTION_TRANSFER_PERIOD - late % DISTRIBUTION_TRANSFER_PERIOD);
}

static void cable_mode(struct GBASIODriver* driver, enum GBASIOMode mode) {
	if (mode != GBA_SIO_MULTI)
		mTimingDeschedule(&driver->p->p->timing, &distribution_event);
	if (rfu_kind && mode == GBA_SIO_GPIO)
		rfu_peer_reset(&rfu_peer);
}

static int cable_device_id(struct GBASIODriver* driver) {
	(void) driver;
	return distribution_parent ? 1 : 0;
}

static uint16_t cable_write_control(struct GBASIODriver* driver, uint16_t value) {
	struct GBASIO* sio = driver->p;
	if (rfu_kind && sio->mode == GBA_SIO_NORMAL_32)
		return rfu_peer_control(value);
	if (distribution_parent) {
		if (!GBASIOMultiplayerIsIrq(value)) {
			mTimingDeschedule(&sio->p->timing, &distribution_event);
		} else if (!GBASIOMultiplayerIsIrq(sio->siocnt)) {
			distribution_event.context = sio;
			distribution_event.callback = distribution_finish;
			distribution_event.name = "Data Distribution transfer";
			distribution_event.priority = 0x80;
			mTimingSchedule(&sio->p->timing, &distribution_event, DISTRIBUTION_TRANSFER_PERIOD);
		}
	}
	return GBASIOMultiplayerFillReady(value);
}

static bool cable_handles(struct GBASIODriver* driver, enum GBASIOMode mode) {
	(void) driver;
	return rfu_kind ? mode == GBA_SIO_NORMAL_32 : mode == GBA_SIO_MULTI;
}

static int cable_connected(struct GBASIODriver* driver) {
	return cable_handles(driver, driver->p->mode);
}

static bool cable_start(struct GBASIODriver* driver) {
	if (rfu_kind && driver->p->mode == GBA_SIO_NORMAL_32)
		rfu_send_word = driver->p->p->memory.io[GBA_REG(SIODATA32_LO)] |
			((uint32_t)driver->p->p->memory.io[GBA_REG(SIODATA32_HI)] << 16);
	else if (driver->p->mode == GBA_SIO_MULTI)
	    bike_parent_word = driver->p->p->memory.io[GBA_REG(SIOMLT_SEND)];
	return true; /* Schedule the core's normal completion event and IRQ. */
}

static void bike_finish(struct GBASIODriver* driver, uint16_t words[4]) {
	(void) driver;
	bike_peer_exchange(bike_peer_kind, &bike_race_peer, bike_parent_word, words);
}

static uint32_t rfu_finish(struct GBASIODriver* driver) {
	(void) driver;
	return rfu_peer_exchange(&rfu_peer, rfu_kind, rfu_send_word);
}

static struct GBASIODriver cable_driver = {
	.reset = cable_reset,
	.setMode = cable_mode,
	.handlesMode = cable_handles,
	.connectedDevices = cable_connected,
	.deviceId = cable_device_id,
	.writeSIOCNT = cable_write_control,
	.start = cable_start,
	.finishMultiplayer = bike_finish,
	.finishNormal32 = rfu_finish,
};
#endif
#ifdef USE_FFMPEG
static struct FFmpegEncoder encoder;
static int recording;
static void stop_recording(void) {
	if (recording) { core->setAVStream(core, NULL); FFmpegEncoderClose(&encoder); recording = 0; }
}
#endif
static struct ARMCore* cpu;
static struct ARMMemory orig;
static color_t* fb;
static unsigned W, H;
static const char* outdir;
static int tracing = 1;

// Per-byte ROM data read: PC of first reader (0 = never read)
static uint32_t* rom_reader;
// Per-halfword code execution: bit0 = executed in Thumb, bit1 = executed in ARM
static uint8_t* rom_exec;
// Per-word: PC of the first LDR/LDM that loaded it (pointer evidence), 0 = none
static uint32_t* rom_word32;
static uint8_t iwram_exec[0x8000 / 2];
static uint8_t ewram_exec[0x40000 / 2];
// Segment (per "mark") copies
static uint32_t* seg_reader;
static uint8_t* seg_exec;
static char seg_name[256] = "";

#define PROBE_MEM_MAX 8
static struct {
	char name[64];
	uint32_t pc;
	unsigned nmem;
	struct { int reg; uint32_t off; int size; } mem[PROBE_MEM_MAX];
} probes[32];
static unsigned nprobes;
static uint32_t probe_lo = UINT32_MAX, probe_hi;
static FILE* probe_file;
static FILE* probemem_file;
static unsigned probe_count;

static void add_probe(const char* name, const char* address) {
	char* end;
	unsigned long pc = strtoul(address, &end, 16);
	if (!*name || strlen(name) >= sizeof(probes[0].name) || !*address || *end ||
	    pc > UINT32_MAX || (pc & 1) || nprobes == 32) {
		fprintf(stderr, "invalid probe (use a name and an even hex address; at most 32)\n");
		exit(1);
	}
	for (const char* p = name; *p; ++p) {
		if (!isalnum((unsigned char)*p) && *p != '_' && *p != '-' && *p != '.') {
			fprintf(stderr, "probe names must use letters, digits, _, - or .\n");
			exit(1);
		}
	}
	if (!probe_file) {
		char path[1024];
		snprintf(path, sizeof(path), "%s/probes.tsv", outdir);
		probe_file = fopen(path, "w");
		if (!probe_file) { perror(path); exit(1); }
		fprintf(probe_file, "sequence\tframe\tsegment\tprobe\tpc\tmode");
		for (int i = 0; i < 16; ++i) fprintf(probe_file, "\tr%d", i);
		fputc('\n', probe_file);
	}
	strcpy(probes[nprobes].name, name);
	probes[nprobes].nmem = 0;
	probes[nprobes++].pc = pc;
	if (pc < probe_lo) probe_lo = pc;
	if (pc > probe_hi) probe_hi = pc;
}

static bool note_probes(uint32_t pc) {
	if (pc < probe_lo || pc > probe_hi) return false;
	bool entered = false;
	for (unsigned i = 0; i < nprobes; ++i) {
		if (pc != probes[i].pc) continue;
		entered = true;
		// Fail explicitly instead of silently delivering a truncated trace.
		if (probe_count == 100000) {
			fprintf(stderr, "probe trace exceeded 100000 records; narrow the replay\n");
			exit(1);
		}
		fprintf(probe_file, "%u\t%u\t%s\t%s\t%08X\t%s", ++probe_count,
		        core->frameCounter(core), seg_name, probes[i].name, pc,
		        cpu->executionMode == MODE_THUMB ? "thumb" : "arm");
		for (int r = 0; r < 16; ++r) fprintf(probe_file, "\t%08X", (uint32_t)cpu->gprs[r]);
		fputc('\n', probe_file);
		if (probes[i].nmem) {
			// probemem: the same record's memory reads, keyed by sequence (probemem.tsv).
			fprintf(probemem_file, "%u\t%u\t%s", probe_count, core->frameCounter(core), probes[i].name);
			for (unsigned m = 0; m < probes[i].nmem; ++m) {
				uint32_t a = (uint32_t)cpu->gprs[probes[i].mem[m].reg] + probes[i].mem[m].off;
				int size = probes[i].mem[m].size;
				uint32_t v = size == 4 ? core->busRead32(core, a & ~3u)
				           : size == 2 ? core->busRead16(core, a & ~1u) : core->busRead8(core, a);
				fprintf(probemem_file, "\t%0*X", size * 2, v);
			}
			fputc('\n', probemem_file);
		}
	}
	return entered;
}

// probemem NAME ADDR rN+OFF:SIZE ...: a probe that also reads memory relative to registers
// (OFF hex, SIZE 1, 2 or 4) when ADDR executes, through the bus; one row per hit in
// OUTDIR/probemem.tsv, whose first column is the probes.tsv sequence number.
static void add_probe_mem(const char* line) {
	char name[64] = "", address[64] = "";
	int used = 0;
	if (sscanf(line, "%*s %63s %63s%n", name, address, &used) != 2) {
		fprintf(stderr, "probemem NAME ADDR rN+OFF:SIZE ...\n");
		exit(1);
	}
	add_probe(name, address);
	unsigned i = nprobes - 1;
	const char* at = line + used;
	int reg, size, n;
	unsigned off;
	while (sscanf(at, " r%d+%x:%d%n", &reg, &off, &size, &n) == 3) {
		if (reg < 0 || reg > 15 || (size != 1 && size != 2 && size != 4) || probes[i].nmem == PROBE_MEM_MAX) {
			fprintf(stderr, "probemem: bad spec (r0-r15, size 1/2/4, at most %d)\n", PROBE_MEM_MAX);
			exit(1);
		}
		probes[i].mem[probes[i].nmem].reg = reg;
		probes[i].mem[probes[i].nmem].off = off;
		probes[i].mem[probes[i].nmem++].size = size;
		at += n;
	}
	if (!probes[i].nmem) { fprintf(stderr, "probemem: no rN+OFF:SIZE spec\n"); exit(1); }
	if (!probemem_file) {
		char path[1024];
		snprintf(path, sizeof(path), "%s/probemem.tsv", outdir);
		if (!(probemem_file = fopen(path, "w"))) { perror(path); exit(1); }
		fprintf(probemem_file, "sequence\tframe\tprobe\tvalues\n");
	}
}

static uint8_t lux = 0xE8;

static void quiet_log(struct mLogger* l, int cat, enum mLogLevel lvl, const char* fmt, va_list args) {
	(void) l; (void) cat;
	if (lvl & (mLOG_FATAL | mLOG_ERROR)) { vfprintf(stderr, fmt, args); fputc('\n', stderr); }
}
static struct mLogger quiet = { quiet_log, NULL };

static uint8_t readLux(struct GBALuminanceSource* s) { (void) s; return lux; }
static void sampleLux(struct GBALuminanceSource* s) { (void) s; }
static struct GBALuminanceSource luxsrc = { sampleLux, readLux };

static uint32_t cur_pc(void) {
	// gprs[15] is the prefetch address; subtract pipeline offset
	int thumb = cpu->executionMode == MODE_THUMB;
	return cpu->gprs[15] - (thumb ? 4 : 8);
}

// holdt normally counts function entries. The keypad load is an equivalent
// observation point when it runs once in the entry's straight-line prologue.
static uint32_t tick_pc, key_tick_pc;
static bool count_key_ticks;
static int tick_hits;
static long tick_total;

enum CovStatus { COV_RUNNING, COV_COMPLETE, COV_DIFFERENT, COV_ERROR };
#define COV_SCALAR_ARGS 16
#define COV_SCRIPT_TABLE 0x02000438
#define COV_SCRIPT_VM 0x02000610
#define COV_SCRIPT_CALL 0x0821AD08
#define COV_SCRIPT_RUN_BLOCK 0x0821AFB4
/* Free EWRAM between gRandomTable's end and gGameStateStorage (tools/portcov/measure.mjs). */
#define COV_STAGE_BLOCKS 0x0203BC00
#define COV_STAGE_BLOCKS_END 0x0203C400
#define COV_BODY_REGISTRY 0x030025F8
#define COV_WARP_CIRCLE 0x02000118
#define COV_WARP_LIFT 0x368
#define COV_RESULT_LIST (0x03005280 + 11 * 8)
#define COV_RESULT_UPDATE 0x0801CF31
#define COV_RESULT_DESTROY 0x0801CF61
#define COV_HEAD_SLOT 0x020000D4
#define COV_HEAD_UPDATE 0x081F1B15
#define COV_HEAD_DESTROY 0x081F1BF9
#define COV_HEAD_FOREGROUND 0x2C0
#define COV_PILE_DRIVER 0x020004A4
#define COV_PILE_UPDATE 0x0805C8D9
#define COV_PILE_DESTROY 0x0805CA21
#define COV_PILE_SPRITE 0x254
static struct {
	FILE* expected;
	FILE* observed;
	FILE* bodies;
	long body_first, body_last;
	unsigned body_id, body_mode;
	FILE* warp;
	long warp_first, warp_last;
	FILE* result;
	long result_first, result_last;
	FILE* head;
	long head_first, head_last;
	FILE* pile;
	long pile_first, pile_last;
	FILE* task;
	long task_first, task_last;
	unsigned task_id, task_pos, task_width, task_hp;
	long polls;
	int stage_only; /* "covstage": run covcall/covblock without a comparison */
	enum CovStatus status;
	struct CovCall {
		long tick;
		unsigned procedure, argc;
		int32_t args[COV_SCALAR_ARGS];
		uint32_t block; /* nonzero: a staged block at this address */
		unsigned length;
		uint8_t* bytes;
	}* calls;
	unsigned count, applied;
} cov;
static void (*orig_illegal)(struct ARMCore*, uint32_t);

static void h_illegal(struct ARMCore* c, uint32_t opcode) {
	if (cov.expected) cov.status = COV_ERROR;
	orig_illegal(c, opcode);
}

static inline void note_read(uint32_t addr, int width) {
	if (!tracing || !rom_reader) return;
	if (addr < 0x08000000 || addr >= 0x0E000000) return;
	uint32_t o = (addr - 0x08000000) & (ROM_SIZE - 1);
	uint32_t pc = cur_pc() | (cpu->executionMode == MODE_THUMB);
	for (int i = 0; i < width && o + i < ROM_SIZE; ++i) {
		if (!rom_reader[o + i]) rom_reader[o + i] = pc;
		if (seg_reader && !seg_reader[o + i]) seg_reader[o + i] = pc;
	}
}

// True if the current instruction is a word load (LDR/LDM), i.e. this access
// is the program loading a word -- not DMA or a BIOS copy.
static int cpu_is_word_load(void) {
	uint32_t pc = cur_pc();
	if (pc < 0x02000000) return 0; // BIOS (CpuSet/CpuFastSet/decompression)
	if (cpu->executionMode == MODE_THUMB) {
		uint16_t op = core->rawRead16(core, pc, -1);
		return (op & 0xF800) == 0x6800 || (op & 0xFE00) == 0x5800 || (op & 0xF800) == 0x4800 ||
		       (op & 0xF800) == 0x9800 || (op & 0xF800) == 0xC800 || (op & 0xFE00) == 0xBC00;
	}
	uint32_t op = core->rawRead32(core, pc, -1);
	return (op & 0x0C500000) == 0x04100000 || (op & 0x0E100000) == 0x08100000;
}

static inline void note_word(uint32_t addr, int nwords) {
	if (!tracing || !rom_word32 || addr < 0x08000000 || addr >= 0x0A000000) return;
	if (!cpu_is_word_load()) return;
	uint32_t w = ((addr - 0x08000000) & (ROM_SIZE - 1)) >> 2;
	uint32_t pc = cur_pc() | (cpu->executionMode == MODE_THUMB);
	for (int i = 0; i < nwords && w + i < ROM_SIZE / 4; ++i)
		if (!rom_word32[w + i]) rom_word32[w + i] = pc;
}
static uint32_t fast_tick_pc, fast_tick_address;
static int fast_tick_running;
static void count_tick(void);

// Lag VBlanks (vblanks WAIT HANDLER): hardware timing the port replays from the recipe.
static FILE* vbl_f;
static uint32_t vbl_wait_pc, vbl_wait_lit, vbl_handler_pc, vbl_handler_lit;
static long vbl_waits, vbl_handlers, vbl_last_wait = -1, vbl_last_poll = -1;
static void vbl_on_load(uint32_t a) {
	if (a == vbl_handler_lit && cur_pc() == vbl_handler_pc) vbl_handlers++;
	else if (a == vbl_wait_lit && cur_pc() == vbl_wait_pc) {
		if (vbl_handlers != vbl_last_wait + 1) fprintf(vbl_f, "w %ld %ld\n", vbl_waits, vbl_handlers);
		vbl_last_wait = vbl_handlers;
		vbl_waits++;
	}
}

// Solar timer interrupts (solarirqs HANDLER SYNC...): hardware timing the port replays.
// The ROM loses a timer 3 interrupt whenever the timer overflows twice while interrupts
// are masked (mostly during SoundMainRAM in the VCount handler), so its sensor handler
// runs fewer times than the overflow count; the port has no masked time.
#define SOL_SYNC_MAX 16
static FILE* sol_f;
static uint32_t sol_handler_pc, sol_handler_lit, sol_sync_pc[SOL_SYNC_MAX], sol_sync_lit[SOL_SYNC_MAX];
static uint32_t sol_lit_lo = UINT32_MAX, sol_lit_hi;
static int sol_nsync, sol_depth;
static long sol_handlers, sol_syncs, sol_nested;
static uint32_t sol_last[8];  // the last memory access of each active handler level
// The data accesses each active handler level has made (loads and stores by the handler's own
// instructions, not its literal pool, push or pop) and the address of the last one: a nested
// call comes after the K-th, which is where the port delivers it (port/game/game.c).
static uint32_t sol_count[8], sol_addr[8];
// solartrace: each level's FNV-1a hash of its data access addresses.
static int sol_trace;
static uint32_t sol_hash[8];
#define SOL_LO 0x08243D28u
#define SOL_HI 0x08243E10u
// The other solar functions (Solar_InitTimer .. Solar_GetInterruptCounter). A timer 3 interrupt
// can come while one of them runs, outside any handler call: "level 0". Its data accesses since
// the last sync (the port's sync is at the same function entries) say where; it counts only
// while the code the interrupt left was solar code: an access by any other code, except the
// BIOS's interrupt vector and IntrMain's IWRAM copy, ends it.
#define SOL0_LO 0x08243C10u
#define SOL0_HI 0x08243EFCu
#define SOL_INTRMAIN_LO 0x03003A60u
#define SOL_INTRMAIN_HI 0x03003BC0u
static uint32_t sol0_count, sol0_addr;
static int sol0_live;
static inline void sol_note(uint32_t a) {
	if (!sol_f || sol_depth > 8) return;
	// A DMA transfer (sound FIFO refills, mostly) can run in the middle of an instruction:
	// its accesses are not the handler's.
	if (cpu->memory.accessSource == mACCESS_DMA) return;
	uint32_t pc = cur_pc();
	if (!sol_depth) {
		if (pc >= SOL0_LO && pc < SOL0_HI && (pc < SOL_LO || pc >= SOL_HI)) {
			sol0_live = 1;
			if (a >= SOL0_LO && a < SOL0_HI) return;  // its literal pool
			sol0_count++;
			sol0_addr = a;
		} else if (pc >= 0x4000 && (pc < SOL_INTRMAIN_LO || pc >= SOL_INTRMAIN_HI))
			sol0_live = 0;
		return;
	}
	if (pc < SOL_LO || pc >= SOL_HI) return;
	sol_last[sol_depth - 1] = pc;
	if (a >= SOL_LO && a < SOL_HI) return;
	sol_count[sol_depth - 1]++;
	sol_addr[sol_depth - 1] = a;
	if (sol_trace) {
		uint32_t h = sol_hash[sol_depth - 1];
		for (int i = 0; i < 4; i++) h = (h ^ ((a >> (8 * i)) & 0xFF)) * 16777619u;
		sol_hash[sol_depth - 1] = h;
	}
}
#define SOL_HANDLER_EXIT 0x08243DFAu  // pop {r4, r5, r6} of Solar_OnTimerInterrupt
static void sol_on_load(uint32_t a) {
	if (a < sol_lit_lo || a > sol_lit_hi) return;
	if (a == sol_handler_lit && cur_pc() == sol_handler_pc) {
		// A timer 3 interrupt taken inside the handler (IntrMain lets the serial timer nest).
		if (sol_depth) {
			int o = sol_depth <= 8 ? sol_depth - 1 : 0;
			// D, the depth of the interrupted call (1: the outermost), tells two nested calls at
			// the same access count apart: one inside an inner call, or in the outer one after it.
			fprintf(sol_f, "n %ld %08X %u %08X %d %ld\n", sol_handlers, sol_depth <= 8 ? sol_last[o] : 0,
			        sol_depth <= 8 ? sol_count[o] : 0, sol_depth <= 8 ? sol_addr[o] : 0, sol_depth, sol_syncs);
			sol_nested++;
		} else if (sol0_live) {
			// Level 0: the interrupt came inside a solar function, after K of its data accesses
			// since the last sync (D = 0).
			fprintf(sol_f, "n %ld %08X %u %08X 0 %ld\n", sol_handlers, 0u, sol0_count, sol0_addr, sol_syncs);
			sol_nested++;
		}
		sol_depth++;
		if (sol_depth <= 8) { sol_last[sol_depth - 1] = cur_pc(); sol_count[sol_depth - 1] = 0; sol_addr[sol_depth - 1] = 0; sol_hash[sol_depth - 1] = 2166136261u; }
		sol_handlers++;
		return;
	}
	for (int i = 0; i < sol_nsync; i++)
		if (a == sol_sync_lit[i] && cur_pc() == sol_sync_pc[i]) {
			fprintf(sol_f, "s %ld %ld %d\n", sol_syncs++, sol_handlers, i);
			// Level 0 counts from here, inside a solar function (not at the input poll).
			sol0_count = 0;
			sol0_addr = 0;
			sol0_live = sol_sync_pc[i] >= SOL0_LO && sol_sync_pc[i] < SOL0_HI;
			return;
		}
}

static uint32_t h_load32(struct ARMCore* c, uint32_t a, int* cc) {
	if (vbl_f) vbl_on_load(a);
	if (sol_f) { sol_on_load(a); sol_note(a); }
	if (fast_tick_running && a == fast_tick_address && cur_pc() == fast_tick_pc)
		count_tick();
	note_read(a & ~3u, 4);
	note_word(a & ~3u, 1);
	return orig.load32(c, a, cc);
}
static uint32_t h_load16(struct ARMCore* c, uint32_t a, int* cc) {
	sol_note(a);
	if (a == 0x04000130 && count_key_ticks && cur_pc() == key_tick_pc) {
		tick_hits++;
		tick_total++;
	}
	note_read(a & ~1u, 2);
	return orig.load16(c, a, cc);
}
static uint32_t h_load8(struct ARMCore* c, uint32_t a, int* cc) { sol_note(a); note_read(a, 1); return orig.load8(c, a, cc); }
static uint32_t h_loadMultiple(struct ARMCore* c, uint32_t base, int mask, enum LSMDirection dir, int* cc) {
	int n = __builtin_popcount(mask & 0xFFFF);
	uint32_t start = base;
	if (dir & LSM_D) start = base - 4 * n + ((dir & LSM_B) ? 0 : 4);
	else if (dir & LSM_B) start = base + 4;
	note_read(start & ~3u, 4 * n);
	note_word(start & ~3u, n);
	if (sol_f && sol_depth && cur_pc() == SOL_HANDLER_EXIT) {
		if (sol_trace && sol_depth <= 8) fprintf(sol_f, "c %u %08X\n", sol_count[sol_depth - 1], sol_hash[sol_depth - 1]);
		sol_depth--;
	}
	return orig.loadMultiple(c, base, mask, dir, cc);
}

// Write watchpoint (watch ADDR:LEN): logs PC/value of stores into the range
static uint32_t watch_lo = 0, watch_hi = 0;
static void note_store(uint32_t a, uint32_t v, int w) {
	if (a + w > watch_lo && a < watch_hi)
		fprintf(stderr, "[watch] frame %u pc %08X store%d [%08X] = %08X\n", core->frameCounter(core), cur_pc(), w * 8, a, v);
}
static void h_store32(struct ARMCore* c, uint32_t a, int32_t v, int* cc) {
	sol_note(a);
	bool observe = observe_before_store(a & ~3u, 4);
	note_store(a & ~3u, v, 4);
	if (a >= 0x040000D4 && a <= 0x040000DC && draw_trace_active())
		draw_trace_dma(a & ~3u, v, cur_pc());
	orig.store32(c, a, v, cc);
	if (observe) observe_after_store(cur_pc());
}
static void h_store16(struct ARMCore* c, uint32_t a, int16_t v, int* cc) {
	sol_note(a);
	bool observe = observe_before_store(a & ~1u, 2);
	note_store(a & ~1u, (uint16_t)v, 2);
	orig.store16(c, a, v, cc);
	if (observe) observe_after_store(cur_pc());
}
static void h_store8(struct ARMCore* c, uint32_t a, int8_t v, int* cc) {
	sol_note(a);
	bool observe = observe_before_store(a, 1);
	note_store(a, (uint8_t)v, 1);
	orig.store8(c, a, v, cc);
	if (observe) observe_after_store(cur_pc());
}
static uint32_t h_storeMultiple(struct ARMCore* c, uint32_t base, int mask, enum LSMDirection dir, int* cc) {
	int n = __builtin_popcount(mask & 0xFFFF);
	uint32_t start = base;
	if (dir & LSM_D) start = base - 4 * n + ((dir & LSM_B) ? 0 : 4);
	else if (dir & LSM_B) start = base + 4;
	bool observe = observe_before_store(start & ~3u, 4 * n);
	if (watch_hi && start < watch_hi && start + 4 * n > watch_lo)
		fprintf(stderr, "[watch] frame %u pc %08X stm [%08X..+%d]\n", core->frameCounter(core), cur_pc(), start, 4 * n);
	uint32_t result = orig.storeMultiple(c, base, mask, dir, cc);
	if (observe) observe_after_store(cur_pc());
	return result;
}

static void note_exec(uint32_t pc) {
	uint8_t bit = cpu->executionMode == MODE_THUMB ? 1 : 2;
	if (pc >= 0x08000000 && pc < 0x0A000000) {
		uint32_t o = (pc - 0x08000000) & (ROM_SIZE - 1);
		rom_exec[o >> 1] |= bit;
		if (seg_exec) seg_exec[o >> 1] |= bit;
	} else if (pc >= 0x03000000 && pc < 0x03008000) {
		iwram_exec[(pc - 0x03000000) >> 1] |= bit;
#ifdef HAS_CABLE_PEER
		if (rfu_kind) {
			uint32_t source = rfu_copied_rom_pc(pc);
			if (source && ((bit == 1 && core->rawRead16(core, pc, -1) == core->rawRead16(core, source, -1)) ||
			               (bit == 2 && core->rawRead32(core, pc, -1) == core->rawRead32(core, source, -1))))
				rom_exec[(source - 0x08000000) >> 1] |= bit;
		}
#endif
	} else if (pc >= 0x02000000 && pc < 0x02040000) {
		ewram_exec[(pc - 0x02000000) >> 1] |= bit;
	}
}

/* BOKTAI3_EXEC_BRANCHES=1: record only the targets of PC writes (branches,
 * calls, returns, exception entries and returns) and run traced frames at full
 * speed instead of one instruction at a time. Every function entered by a
 * branch is recorded with its Thumb/ARM bit, as in the full map; code reached
 * only by running on from the previous instruction is not. Recording stops
 * once the portcov comparison has finished, where a stepped trace stops. */
static int exec_branches;
static void h_setActiveRegion(struct ARMCore* c, uint32_t address) {
	orig.setActiveRegion(c, address);
	if (tracing && cov.status == COV_RUNNING) note_exec(address);
}

// "freeze" entries: rewritten before every frame
static struct { uint32_t addr, size, val; } freezes[32];
static int nfreeze;

static void poke(uint32_t addr, uint32_t size, uint32_t val) {
	if (size == 1) core->busWrite8(core, addr, val);
	else if (size == 2) core->busWrite16(core, addr, val);
	else core->busWrite32(core, addr, val);
}

// waitpc: the PC and r0 range to stop at; hit is set when it executes
static uint32_t until_pc;
static int32_t until_lo, until_hi;
static int until_hit;
// tickdump: one record per selected tick since "tick", in ascending tick order.
static long tickdump_from = -1, tickdump_to = -1;
static long tickdump_ticks[256]; // at most 256 decimal tokens can fit on a script line
static size_t tickdump_count, tickdump_index;
static struct {
	uint32_t addr, offset, len;
	int indirect, keyinput;
	uint32_t chain[3]; // offsets before `offset` for a pointer chain
	int depth;         // number of entries in chain
	int task;          // 1: first matching task + offset, 2: matching task count
	uint32_t list, destroy;
} tickdump_r[32];
static int tickdump_n;
static FILE* tickdump_f;

static int tickdump_ram(uint32_t addr, uint32_t len) {
	return (addr >= 0x02000000 && addr < 0x02040000 && len <= 0x02040000 - addr) ||
	       (addr >= 0x03000000 && addr < 0x03008000 && len <= 0x03008000 - addr);
}

static int tickdump_schedule(const char* spec) {
	tickdump_index = tickdump_count = 0;
	if (!spec) return 0;
	if (strchr(spec, ':')) {
		int end = 0;
		return sscanf(spec, "%ld:%ld%n", &tickdump_from, &tickdump_to, &end) == 2 &&
		       !spec[end] && tickdump_from >= 0 && tickdump_to > tickdump_from;
	}
	long previous = -1;
	for (const char* p = spec;;) {
		char* end;
		errno = 0;
		long tick = strtol(p, &end, 10);
		if (errno || end == p || tick <= previous ||
		    tickdump_count == sizeof(tickdump_ticks) / sizeof(*tickdump_ticks))
			return 0;
		tickdump_ticks[tickdump_count++] = previous = tick;
		if (!*end) return 1;
		if (*end != ',') return 0;
		p = end + 1;
	}
}

static void tickdump_hit(void) {
	if (!tickdump_f) return;
	if (tickdump_count) {
		while (tickdump_index < tickdump_count && tickdump_ticks[tickdump_index] < tick_total)
			tickdump_index++;
		if (tickdump_index == tickdump_count || tickdump_ticks[tickdump_index] != tick_total) return;
		tickdump_index++;
	} else if (tick_total < tickdump_from || tick_total >= tickdump_to) return;
	for (int r = 0; r < tickdump_n; ++r) {
		if (tickdump_r[r].keyinput) {
			// The raw I/O image is updated by a keypad read and may hold the previous keys.
			uint16_t keys = core->busRead16(core, 0x04000130);
			fputc(keys & 0xff, tickdump_f);
			fputc(keys >> 8, tickdump_f);
			continue;
		}
		uint32_t addr = tickdump_r[r].addr, len = tickdump_r[r].len;
		int readable = 1;
		if (tickdump_r[r].task) {
			uint32_t found = 0, count = 0, seen = 0;
			for (uint32_t t = core->rawRead32(core, 0x03005280 + tickdump_r[r].list * 8, -1); t;
			     t = core->rawRead32(core, t + 4, -1)) {
				if (++seen > 1024 || !tickdump_ram(t, 0x14)) { found = 0; count = 0; break; }
				if (core->rawRead16(core, t + 0x12, -1) & 1) continue;
				if ((core->rawRead32(core, t + 0xc, -1) & ~1u) != tickdump_r[r].destroy) continue;
				if (!count++) found = t;
			}
			if (tickdump_r[r].task == 2) {
				for (uint32_t i = 0; i < len; ++i) fputc(i < 4 ? (count >> (8 * i)) & 0xff : 0, tickdump_f);
				continue;
			}
			addr = found + tickdump_r[r].offset;
			readable = found && tickdump_ram(addr, len);
		} else if (tickdump_r[r].indirect) {
			uint32_t ptr = core->rawRead32(core, addr, -1);
			for (int d = 0; d < tickdump_r[r].depth && readable; ++d) {
				uint32_t at = ptr + tickdump_r[r].chain[d];
				readable = tickdump_ram(ptr, 1) && at >= ptr && tickdump_ram(at, 4) && !(at & 3);
				if (readable) ptr = core->rawRead32(core, at, -1);
			}
			addr = ptr + tickdump_r[r].offset;
			readable = readable && tickdump_ram(ptr, 1) && addr >= ptr && tickdump_ram(addr, len);
		}
		for (uint32_t i = 0; i < len; ++i)
			fputc(readable ? core->rawRead8(core, addr + i, -1) : 0, tickdump_f);
	}
}

static uint32_t cov_word(uint32_t address) {
	return core->rawRead32(core, address, -1);
}

/* SceneBody_AppendToRegistry links bodies in creation order. This observer
 * requires exactly one or zero bodies for the specified id and mode. */
static bool cov_body(void) {
	if (!cov.bodies || tick_total < cov.body_first || tick_total > cov.body_last) return true;
	uint32_t registry = cov_word(COV_BODY_REGISTRY);
	if (!cov_ram(registry, 0x20)) return false;
	uint8_t sample[8] = {0};
	uint32_t body = cov_word(registry + 0x18), previous = 0;
	for (unsigned length = 0; body; ++length) {
		if (length == 256 || !cov_ram(body, 0x48) || cov_word(body + 0x40) != previous)
			return false;
		if (cov_word(body) == cov.body_id && core->rawRead8(core, body + 8, -1) == cov.body_mode) {
			if (sample[0]) return false;
			sample[0] = 1;
			for (unsigned i = 0; i < 3; ++i)
				cov_write(sample + 2 + i * 2, core->rawRead16(core, body + 0xC + i * 2, -1), 2);
		}
		previous = body;
		body = cov_word(body + 0x44);
	}
	return previous == cov_word(registry + 0x1C) &&
	       fwrite(sample, 1, sizeof(sample), cov.bodies) == sizeof(sample);
}

static bool cov_warp(void) {
	if (!cov.warp || tick_total < cov.warp_first || tick_total > cov.warp_last) return true;
	uint32_t circle = cov_word(COV_WARP_CIRCLE);
	int lift = 255; /* Absent. */
	if (circle) {
		if (!cov_ram(circle, COV_WARP_LIFT + 1)) return false;
		lift = core->rawRead8(core, circle + COV_WARP_LIFT, -1);
		if (lift > 24) return false;
	}
	return fputc(lift, cov.warp) != EOF;
}

/* ResultMenu_Open inserts a task at the head of priority list 11. Select
 * the original update/destruction pair and require zero or one live match. */
static bool cov_result_menu(void) {
	if (!cov.result || tick_total < cov.result_first || tick_total > cov.result_last) return true;
	uint8_t sample[8] = {0};
	uint32_t task = cov_word(COV_RESULT_LIST), previous = 0;
	for (unsigned length = 0; task; ++length) {
		if (length == 512 || !cov_ram(task, 0x18) || cov_word(task) != previous) return false;
		if (cov_word(task + 8) == COV_RESULT_UPDATE && cov_word(task + 12) == COV_RESULT_DESTROY &&
		    !(core->rawRead16(core, task + 0x12, -1) & 1)) {
			if (sample[0] || !cov_ram(task, 0xBC)) return false;
			sample[0] = 1;
			sample[1] = core->rawRead8(core, task + 0xBA, -1);
			sample[2] = core->rawRead8(core, task + 0xBB, -1);
			cov_write(sample + 4, cov_word(task + 0x3C), 4);
		}
		previous = task;
		task = cov_word(task + 4);
	}
	return fwrite(sample, 1, sizeof(sample), cov.result) == sizeof(sample);
}

static bool cov_head_foreground(void) {
	if (!cov.head || tick_total < cov.head_first || tick_total > cov.head_last) return true;
	uint8_t sample[8] = {0};
	uint32_t head = cov_word(COV_HEAD_SLOT);
	if (head) {
		if (!cov_ram(head, COV_HEAD_FOREGROUND + 0x20) ||
		    cov_word(head + 8) != COV_HEAD_UPDATE || cov_word(head + 12) != COV_HEAD_DESTROY) return false;
		uint32_t sprite = head + COV_HEAD_FOREGROUND;
		sample[0] = 1;
		sample[1] = !(cov_word(sprite) & 1);
		for (unsigned i = 0; i < 2; ++i)
			cov_write(sample + 2 + i * 2, core->rawRead16(core, sprite + 0x1C + i * 2, -1), 2);
	}
	return fwrite(sample, 1, sizeof(sample), cov.head) == sizeof(sample);
}

static bool cov_pile_sprite(void) {
	if (!cov.pile || tick_total < cov.pile_first || tick_total > cov.pile_last) return true;
	uint8_t sample[10] = {0};
	uint32_t panel = cov_word(COV_PILE_DRIVER);
	if (panel) {
		if (!cov_ram(panel, COV_PILE_SPRITE + 0x6A) ||
		    cov_word(panel + 8) != COV_PILE_UPDATE || cov_word(panel + 12) != COV_PILE_DESTROY) return false;
		uint32_t sprite = panel + COV_PILE_SPRITE;
		if (!core->rawRead16(core, panel + 0x1A, -1) &&
		    core->rawRead16(core, sprite + 0x68, -1) && !(cov_word(sprite) & 1)) {
			sample[0] = 1;
			cov_write(sample + 2, core->rawRead16(core, sprite + 0x10, -1), 2);
			for (unsigned i = 0; i < 3; ++i)
				cov_write(sample + 4 + i * 2, core->rawRead16(core, sprite + 0x1C + i * 2, -1), 2);
		}
	}
	return fwrite(sample, 1, sizeof(sample), cov.pile) == sizeof(sample);
}

/* One task by ID, wherever it is linked (tools/portcov/measure.mjs projectTask):
 * present, priority list, flags, update, destroy and address; zeros when no
 * list holds it. A second task with the ID or a broken list is invalid. */
#define COV_TASK_LISTS 0x03005280
static bool cov_task(void) {
	if (!cov.task || tick_total < cov.task_first || tick_total > cov.task_last) return true;
	uint8_t sample[32] = {0};
	for (unsigned list = 0; list < 14; ++list) {
		uint32_t task = cov_word(COV_TASK_LISTS + list * 8), previous = 0;
		for (unsigned length = 0; task; ++length) {
			/* Static tasks live in IWRAM; a relinked head can keep a stale prev. */
			bool iwram = task >= 0x03000000 && task < 0x03008000 - 0x18;
			if (length == 1024 || !(cov_ram(task, 0x18) || iwram) || (previous && cov_word(task) != previous))
				return false;
			if (core->rawRead16(core, task + 0x10, -1) == cov.task_id) {
				if (sample[0]) return false;
				sample[0] = 1;
				sample[1] = list;
				cov_write(sample + 2, core->rawRead16(core, task + 0x12, -1), 2);
				cov_write(sample + 4, cov_word(task + 8), 4);
				cov_write(sample + 8, cov_word(task + 12), 4);
				cov_write(sample + 12, task, 4);
				if (cov.task_pos) {
					if (!cov_ram(task, cov.task_pos + 3 * cov.task_width) &&
					    !(task >= 0x03000000 && task + cov.task_pos + 3 * cov.task_width <= 0x03008000)) return false;
					for (unsigned i = 0; i < 3; ++i) {
						uint32_t at = task + cov.task_pos + i * cov.task_width;
						int32_t value = cov.task_width == 4 ? (int32_t) cov_word(at) : (int16_t) core->rawRead16(core, at, -1);
						cov_write(sample + 16 + i * 4, (uint32_t) value, 4);
					}
				}
				if (cov.task_hp) cov_write(sample + 28, core->rawRead16(core, task + cov.task_hp, -1), 2);
			}
			previous = task;
			task = cov_word(task + 4);
		}
	}
	return fwrite(sample, 1, sizeof(sample), cov.task) == sizeof(sample);
}

static int rtc_running;
static int64_t rtc_base;
static void count_tick(void) {
	if (cov.expected) {
		if (cov.status) return;
		uint8_t sample[PORTCOV_SAMPLE], expected[PORTCOV_SAMPLE];
		unsigned size = cov_project(core, sample), expected_size;
		if (!size || fread(expected, 1, PORTCOV_HEADER, cov.expected) != PORTCOV_HEADER ||
		    !(expected_size = cov_sample_size(expected)) ||
		    fread(expected + PORTCOV_HEADER, 1, expected_size - PORTCOV_HEADER, cov.expected) != expected_size - PORTCOV_HEADER ||
		    !cov_body() || !cov_warp() || !cov_result_menu() || !cov_head_foreground() || !cov_pile_sprite() || !cov_task() ||
		    fwrite(sample, 1, size, cov.observed) != size) {
			cov.status = COV_ERROR;
			return;
		}
		if (size != expected_size || memcmp(sample, expected, size)) cov.status = COV_DIFFERENT;
		else if (tick_total + 1 == cov.polls)
			cov.status = cov.applied == cov.count && fgetc(cov.expected) == EOF && !ferror(cov.expected)
			             ? COV_COMPLETE : COV_ERROR;
	}
	tickdump_hit();
	if (vbl_f) {
		if (vbl_handlers != vbl_last_poll + 1) fprintf(vbl_f, "p %ld %ld\n", tick_total, vbl_handlers);
		vbl_last_poll = vbl_handlers;
	}
	tick_hits++;
	tick_total++;
	if (rtc_running) core->rtc.value = rtc_base + (int64_t) tick_total * 280896000 / 16777216;
}

static uint32_t next_pc(void) {
	return cpu->gprs[ARM_PC] - (cpu->executionMode == MODE_THUMB ? 2 : 4);
}

static bool cov_rom(uint32_t address, unsigned size) {
	return address >= 0x08000000 && address < 0x08000000 + ROM_SIZE &&
	       size <= 0x08000000 + ROM_SIZE - address;
}

/* Insert a synchronous Thumb call below the scheduler's stack pointer.
 * The two engines preserve the interpreter cursor and result of the caller. */
static bool cov_call(const struct CovCall* call, uint32_t scheduler) {
	uint32_t table = cov_word(COV_SCRIPT_TABLE);
	uint32_t count = cov_word(COV_SCRIPT_TABLE + 4);
	uint32_t body = cov_word(COV_SCRIPT_TABLE + 8);
	uint32_t game = cov_word(0x02000710);
	if (!cov_ram(game, 0x5A8) || !count || count > 65535 || call->procedure > count ||
	    (table & 3) || !cov_rom(table, count * 4) || !cov_rom(body, 1)) return false;
	uint32_t slot = cov_word(table + (call->procedure - 1) * 4);
	uint32_t packet = body + (slot & 0xFFFFFF);
	if (!cov_rom(packet, 1)) return false;
	uint32_t scene = cov_word(game + 0x5A4);
	uint32_t cursor = cov_word(COV_SCRIPT_VM);
	uint32_t previous_result = cov_word(COV_SCRIPT_VM + 4);
	uint32_t keyword_sp = cov_word(COV_SCRIPT_VM + 8);
	uint32_t arg_sp = cov_word(COV_SCRIPT_VM + 0x6C);
	struct ARMRegisterFile saved = cpu->regs;
	enum PrivilegeMode mode = cpu->privilegeMode;
	uint32_t sp = saved.gprs[ARM_SP], argp = 0;
	if (mode != MODE_SYSTEM || (sp & 3) || sp < 0x03000100 || sp > 0x03008000) return false;
	if (call->argc) {
		argp = (sp - (2 + call->argc) * 4) & ~7u;
		poke(argp, 4, call->argc);
		poke(argp + 4, 4, argp + 8);
		for (unsigned i = 0; i < call->argc; ++i) poke(argp + 8 + i * 4, 4, call->args[i]);
		cpu->gprs[ARM_SP] = argp;
	}
	cpu->gprs[0] = call->procedure;
	cpu->gprs[1] = argp;
	cpu->gprs[ARM_LR] = scheduler | 1;
	cpu->gprs[ARM_PC] = COV_SCRIPT_CALL;
	ThumbWritePC(cpu);
	unsigned entries = 0;
	int32_t seen_args[COV_SCALAR_ARGS];
	for (unsigned budget = 0; budget < 2000000; ++budget) {
		while (cpu->cycles >= cpu->nextEvent) cpu->irqh.processEvents(cpu);
		uint32_t pc = next_pc();
		if (cov.status || pc == tick_pc) return false;
		if (pc == COV_SCRIPT_CALL && cpu->executionMode == MODE_THUMB &&
		    (uint32_t)cpu->gprs[0] == call->procedure) {
			if (++entries != 1 || (uint32_t)cpu->gprs[1] != argp) return false;
			if (argp && (cov_word(argp) != call->argc || cov_word(argp + 4) != argp + 8)) return false;
			for (unsigned i = 0; i < call->argc; ++i) {
				seen_args[i] = (int32_t)cov_word(argp + 8 + i * 4);
				if (seen_args[i] != call->args[i]) return false;
			}
		}
		if (pc == scheduler && cpu->executionMode == MODE_THUMB) {
			if (entries != 1 || cpu->privilegeMode != mode ||
			    (uint32_t)cpu->gprs[ARM_SP] != (argp ? argp : sp) ||
			    cov_word(COV_SCRIPT_VM + 8) != keyword_sp || cov_word(COV_SCRIPT_VM + 0x6C) != arg_sp)
				return false;
			int32_t result = cpu->gprs[0];
			cpu->regs = saved;
			cpu->gprs[ARM_PC] = scheduler;
			ThumbWritePC(cpu);
			poke(COV_SCRIPT_VM, 4, cursor);
			poke(COV_SCRIPT_VM + 4, 4, previous_result);
			printf("covcall-return %ld %u %u %u %u %u %u %u %u %d",
			       call->tick, call->procedure, scene, table, count, body, packet, 1u, entries, result);
			for (unsigned i = 0; i < call->argc; ++i) printf(" %d", seen_args[i]);
			putchar('\n');
			return true;
		}
		if (tracing) note_exec(pc);
		ARMRun(cpu);
	}
	return false;
}

/* Write a synthesized block to free EWRAM and run it with the original
 * Script_RunBlock(block, 0), returning to the scheduler like cov_call. */
static bool cov_block(const struct CovCall* call, uint32_t scheduler) {
	uint32_t game = cov_word(0x02000710);
	if (!cov_ram(game, 0x5A8)) return false;
	for (unsigned i = 0; i < call->length; ++i)
		if (core->rawRead8(core, call->block + i, -1)) return false;
	uint32_t scene = cov_word(game + 0x5A4);
	uint32_t cursor = cov_word(COV_SCRIPT_VM);
	uint32_t previous_result = cov_word(COV_SCRIPT_VM + 4);
	uint32_t keyword_sp = cov_word(COV_SCRIPT_VM + 8);
	uint32_t arg_sp = cov_word(COV_SCRIPT_VM + 0x6C);
	struct ARMRegisterFile saved = cpu->regs;
	enum PrivilegeMode mode = cpu->privilegeMode;
	uint32_t sp = saved.gprs[ARM_SP];
	if (mode != MODE_SYSTEM || (sp & 3) || sp < 0x03000100 || sp > 0x03008000) return false;
	for (unsigned i = 0; i < call->length; ++i) poke(call->block + i, 1, call->bytes[i]);
	cpu->gprs[0] = call->block;
	cpu->gprs[1] = 0;
	cpu->gprs[ARM_LR] = scheduler | 1;
	cpu->gprs[ARM_PC] = COV_SCRIPT_RUN_BLOCK;
	ThumbWritePC(cpu);
	unsigned entries = 0;
	for (unsigned budget = 0; budget < 2000000; ++budget) {
		while (cpu->cycles >= cpu->nextEvent) cpu->irqh.processEvents(cpu);
		uint32_t pc = next_pc();
		if (cov.status || pc == tick_pc) return false;
		if (pc == COV_SCRIPT_RUN_BLOCK && cpu->executionMode == MODE_THUMB &&
		    (uint32_t)cpu->gprs[0] == call->block && !cpu->gprs[1])
			++entries;
		if (pc == scheduler && cpu->executionMode == MODE_THUMB) {
			if (entries != 1 || cpu->privilegeMode != mode || (uint32_t)cpu->gprs[ARM_SP] != sp ||
			    cov_word(COV_SCRIPT_VM + 8) != keyword_sp || cov_word(COV_SCRIPT_VM + 0x6C) != arg_sp)
				return false;
			int32_t result = cpu->gprs[0];
			cpu->regs = saved;
			cpu->gprs[ARM_PC] = scheduler;
			ThumbWritePC(cpu);
			poke(COV_SCRIPT_VM, 4, cursor);
			poke(COV_SCRIPT_VM + 4, 4, previous_result);
			printf("covblock-return %ld %u %u %u %u %d\n",
			       call->tick, call->block, call->length, scene, entries, result);
			return true;
		}
		if (tracing) note_exec(pc);
		ARMRun(cpu);
	}
	return false;
}

static void cov_scheduler(uint32_t pc) {
	if (!(cov.expected || cov.stage_only) || pc != 0x0821A054 || cpu->executionMode != MODE_THUMB) return;
	while (cov.applied < cov.count && cov.calls[cov.applied].tick < tick_total) {
		const struct CovCall* call = &cov.calls[cov.applied];
		if (call->tick + 1 != tick_total || !(call->block ? cov_block(call, pc) : cov_call(call, pc))) {
			if (call->block)
				fprintf(stderr, "covblock: block %08x did not complete at the scheduler after poll %ld\n",
				        call->block, call->tick);
			else
				fprintf(stderr, "covcall: procedure %u did not complete at the scheduler after poll %ld\n",
				        call->procedure, call->tick);
			cov.status = COV_ERROR;
			break;
		}
		cov.applied++;
	}
}

static int set_fast_tick(uint32_t entry) {
	uint32_t pc = entry;
	uint16_t opcode = core->rawRead16(core, pc, -1);
	if ((opcode & 0xfe00) == 0xb400) {
		pc += 2;
		opcode = core->rawRead16(core, pc, -1);
	}
	if ((opcode & 0xf800) != 0x4800) return 0;
	fast_tick_pc = pc;
	fast_tick_address = ((pc + 4) & ~3u) + (opcode & 0xff) * 4;
	return 1;
}

// The first Thumb PC-relative literal load in the first 8 halfwords of a function
// (after PUSH and BL): its PC and the literal's address.
static int first_literal(uint32_t entry, uint32_t* pc, uint32_t* literal) {
	for (uint32_t at = entry & ~1u; at < (entry & ~1u) + 16; at += 2) {
		uint16_t opcode = core->rawRead16(core, at, -1);
		if ((opcode & 0xf800) == 0x4800) {
			*pc = at;
			*literal = ((at + 4) & ~3u) + (opcode & 0xff) * 4;
			return 1;
		}
	}
	return 0;
}

static void run_frames(int n) {
	for (int f = 0; f < n; ++f) {
		for (int i = 0; i < nfreeze; ++i) poke(freezes[i].addr, freezes[i].size, freezes[i].val);
		if ((!tracing || exec_branches) && !nprobes && !until_pc && !draw_trace_active() && cov.applied == cov.count &&
		    (!tick_pc || fast_tick_pc ||
		     (!tickdump_f && key_tick_pc && key_tick_pc == tick_pc + 6))) {
			fast_tick_running = fast_tick_pc != 0;
			count_key_ticks = tick_pc != 0 && !fast_tick_pc;
			core->runFrame(core);
			fast_tick_running = 0;
			count_key_ticks = false;
			if (cov.status) return;
			continue;
		}
		uint32_t frame = core->frameCounter(core);
		while (core->frameCounter(core) == frame) {
			// ARMRun processes events before executing an instruction. Drain
			// them before sampling: an IRQ can redirect PC, otherwise a probe
			// can report an instruction that has not actually executed yet.
			while (cpu->cycles >= cpu->nextEvent) cpu->irqh.processEvents(cpu);
			// Between steps PC points one instruction beyond the next one;
			// cur_pc() is instead for in-instruction memory hooks.
			uint32_t pc = next_pc();
			cov_scheduler(pc);
			if (cov.status) return;
			if (cov.expected && pc == tick_pc) {
				count_tick();
				if (cov.status) return;
			}
			if (tracing) note_exec(pc);
			if (draw_trace_active())
				draw_trace_step(pc, cpu->gprs[ARM_SP], cpu->gprs[ARM_LR], cpu->gprs[0], cpu->privilegeMode);
			if (nprobes) {
				observe_instruction(pc, cpu->gprs[ARM_SP], cpu->gprs[ARM_LR],
				                    cpu->privilegeMode, note_probes(pc));
			}
			if (until_pc && pc == until_pc && (int32_t)cpu->gprs[0] >= until_lo && (int32_t)cpu->gprs[0] <= until_hi)
				until_hit++;
			if (!cov.expected && tick_pc && pc == tick_pc) count_tick();
			if (cov.expected) ARMRun(cpu);
			else core->step(core);
		}
	}
}

static uint32_t parse_keys(const char* s) {
	static const struct { const char* n; uint32_t k; } map[] = {
		{"A", 1}, {"B", 2}, {"SELECT", 4}, {"START", 8}, {"RIGHT", 16}, {"LEFT", 32},
		{"UP", 64}, {"DOWN", 128}, {"R", 256}, {"L", 512}, {NULL, 0}};
	uint32_t keys = 0;
	char buf[128];
	strncpy(buf, s, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	for (char* t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
		int found = 0;
		for (int i = 0; map[i].n; ++i) if (!strcmp(map[i].n, t)) { keys |= map[i].k; found = 1; }
		if (!found) { fprintf(stderr, "unknown key %s\n", t); exit(1); }
	}
	return keys;
}

static void shot(const char* name) {
	char path[1024];
	snprintf(path, sizeof(path), "%s/%s.ppm", outdir, name);
	FILE* f = fopen(path, "wb");
	fprintf(f, "P6\n%u %u\n255\n", W, H);
	for (unsigned i = 0; i < W * H; ++i) {
		color_t c = fb[i];
		// mGBA default color_t is 32-bit XBGR8
		uint8_t px[3] = { c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF };
		fwrite(px, 1, 3, f);
	}
	fclose(f);
}

static void write_cov(const char* tag, uint32_t* reader, uint8_t* exec) {
	char path[1024];
	if (reader) {
		snprintf(path, sizeof(path), "%s/%s.read", outdir, tag);
		FILE* f = fopen(path, "wb"); fwrite(reader, 4, ROM_SIZE, f); fclose(f);
	}
	snprintf(path, sizeof(path), "%s/%s.exec", outdir, tag);
	FILE* f = fopen(path, "wb"); fwrite(exec, 1, ROM_SIZE / 2, f); fclose(f);
}

static void end_segment(void) {
	if (!seg_name[0]) return;
	char tag[160];
	snprintf(tag, sizeof(tag), "cov-%s", seg_name);
	write_cov(tag, seg_reader, seg_exec);
	seg_name[0] = 0;
}

static void savestate(const char* name, int load) {
	char path[1024];
	snprintf(path, sizeof(path), "%s/%s.ss", outdir, name);
	size_t size = core->stateSize(core);
	// mGBA leaves unscheduled event fields and reserved bytes unwritten.
	void* state = load ? malloc(size) : calloc(1, size);
	if (!state) { fprintf(stderr, "cannot allocate savestate buffer\n"); exit(1); }
	FILE* f = fopen(path, load ? "rb" : "wb");
	if (!f) { perror(path); exit(1); }
	if (load) {
		if (fread(state, 1, size, f) != size || fgetc(f) != EOF || !core->loadState(core, state)) {
			fprintf(stderr, "incompatible savestate %s\n", path);
			exit(1);
		}
	} else if (!core->saveState(core, state) || fwrite(state, 1, size, f) != size) {
		fprintf(stderr, "cannot write savestate %s\n", path);
		exit(1);
	}
	if (fclose(f)) { perror(path); exit(1); }
	free(state);
}

static char scriptdir[1024] = ".";

static void loadstate(const char* rel) {
	char path[2048];
	if (rel[0] == '/') snprintf(path, sizeof(path), "%s", rel);
	else snprintf(path, sizeof(path), "%s/%s", scriptdir, rel);
	struct VFile* vf = VFileOpen(path, O_RDONLY);
	if (!vf) { fprintf(stderr, "no state %s\n", path); exit(1); }
	if (!mCoreLoadStateNamed(core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC)) {
		fprintf(stderr, "cannot load state %s (made by a newer mGBA?)\n", path); exit(1);
	}
	vf->close(vf);
}

static void savefull(const char* rel) {
	char path[2048];
	if (rel[0] == '/') snprintf(path, sizeof(path), "%s", rel);
	else snprintf(path, sizeof(path), "%s/%s", outdir, rel);
	struct VFile* vf = VFileOpen(path, O_CREAT | O_TRUNC | O_RDWR);
	if (!vf) { perror(path); exit(1); }
	if (!mCoreSaveStateNamed(core, vf, SAVESTATE_SAVEDATA)) { fprintf(stderr, "cannot write state %s\n", path); exit(1); }
	vf->close(vf);
}

int main(int argc, char** argv) {
	if (argc != 4) { fprintf(stderr, "usage: %s ROM SCRIPT OUTDIR\n", argv[0]); return 1; }
	outdir = argv[3];
	// mGBA's cartridge RTC converts the clock with localtime_r: pin the zone so
	// "rtc SECONDS" (and BOKTAI3_RTC) mean UTC on every host, as the port's clock does
	setenv("TZ", "UTC", 1);
	tzset();
	mLogSetDefaultLogger(&quiet);
	core = mCoreFind(argv[1]);
	if (!core || !core->init(core)) { fprintf(stderr, "core init failed\n"); return 1; }
	mCoreInitConfig(core, NULL);
	core->desiredVideoDimensions(core, &W, &H);
	if (!getenv("BOKTAI3_HEADLESS")) {
		fb = calloc(W * H, sizeof(color_t));
		core->setVideoBuffer(core, fb, W);
	}
	if (!mCoreLoadFile(core, argv[1])) { fprintf(stderr, "load failed\n"); return 1; }
	core->setPeripheral(core, mPERIPH_GBA_LUMINANCE, &luxsrc);
	// Optional battery save: BOKTAI3_SAV=path (copied, never modified)
	const char* sav = getenv("BOKTAI3_SAV");
	if (sav) {
		char path[1024];
		snprintf(path, sizeof(path), "%s/battery.sav", outdir);
		FILE* in = fopen(sav, "rb");
		FILE* out = fopen(path, "wb");
		if (!in || !out) { fprintf(stderr, "cannot copy save %s\n", sav); return 1; }
		char buf[4096]; size_t n;
		while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
		fclose(in); fclose(out);
		core->loadSave(core, VFileOpen(path, O_RDWR));
	}
	// Deterministic clock: fixed RTC (override with BOKTAI3_RTC=unix seconds)
	const char* rtc_env = getenv("BOKTAI3_RTC");
	core->rtc.override = RTC_FIXED;
	core->rtc.value = (int64_t) (rtc_env ? strtoll(rtc_env, NULL, 10) : 1128150000LL) * 1000; // 2005-10-01 07:00 UTC
	core->reset(core);

	cpu = core->cpu;
	const char* key_tick_env = getenv("BOKTAI3_KEY_TICK_PC");
	if (key_tick_env) key_tick_pc = (uint32_t)strtoul(key_tick_env, NULL, 16);
	orig = cpu->memory;
	orig_illegal = cpu->irqh.hitIllegal;
	cpu->irqh.hitIllegal = h_illegal;
	cpu->memory.load32 = h_load32;
	cpu->memory.load16 = h_load16;
	cpu->memory.load8 = h_load8;
	cpu->memory.loadMultiple = h_loadMultiple;
	if (getenv("BOKTAI3_EXEC_BRANCHES")) {
		exec_branches = 1;
		cpu->memory.setActiveRegion = h_setActiveRegion;
	}
#ifdef STUDIO_EXPERIMENTS
	cpu->memory.store32 = h_store32;
	cpu->memory.store16 = h_store16;
	cpu->memory.store8 = h_store8;
	cpu->memory.storeMultiple = h_storeMultiple;
	observe_attach(core, outdir);
#endif


	if (!getenv("BOKTAI3_EXEC_ONLY")) {
		rom_reader = calloc(ROM_SIZE, 4);
		rom_word32 = calloc(ROM_SIZE / 4, 4);
	}
	rom_exec = calloc(ROM_SIZE / 2, 1);
	seg_reader = NULL;
	seg_exec = NULL;

	FILE* s = fopen(argv[2], "r");
	{
		const char* sl = strrchr(argv[2], '/');
		if (sl) snprintf(scriptdir, sizeof(scriptdir), "%.*s", (int) (sl - argv[2]), argv[2]);
	}
	if (!s) { perror("script"); return 1; }
	static char line[16384];
	while (fgets(line, sizeof(line), s)) {
		char cmd[64] = "", a1[256] = "", a2[64] = "";
		char* hash = strchr(line, '#');
		if (hash) *hash = 0;
		if (sscanf(line, "%63s %255s %63s", cmd, a1, a2) < 1) continue;
		if (!strcmp(cmd, "wait")) { core->setKeys(core, 0); run_frames(atoi(a1)); }
		else if (!strcmp(cmd, "hold")) { core->setKeys(core, parse_keys(a1)); run_frames(atoi(a2)); core->setKeys(core, 0); }
		else if (!strcmp(cmd, "tick") || !strcmp(cmd, "fasttick")) {
			tick_pc = (uint32_t)strtoul(a1, NULL, 16);
			fast_tick_pc = 0;
			tick_hits = 0;
			tick_total = 0;
			tickdump_index = 0;
			if (cmd[0] == 'f' && !set_fast_tick(tick_pc)) {
				fprintf(stderr, "fasttick needs a Thumb literal load at entry or after PUSH\n");
				return 1;
			}
		}
		else if (!strcmp(cmd, "portcov-v3")) {
			char* end;
			char path[1024];
			cov.polls = strtol(a1, &end, 10);
			if (cov.expected || *end || cov.polls < 2 || !fast_tick_pc ||
			    (strcmp(a2, "check") && strcmp(a2, "trace"))) return 1;
			tracing = !strcmp(a2, "trace");
			snprintf(path, sizeof(path), "%s/portcov-expected.bin", outdir);
			cov.expected = fopen(path, "rb");
			snprintf(path, sizeof(path), "%s/portcov-v3.bin", outdir);
			cov.observed = fopen(path, "wb");
			if (!cov.expected || !cov.observed) { perror("portcov-v3"); return 1; }
		}
		else if (!strcmp(cmd, "covstage")) {
			/* Staging without a port comparison: covcall/covblock lines that follow run
			 * their procedures and blocks at their polls; nothing is compared. */
			if (cov.expected || !fast_tick_pc) return 1;
			cov.stage_only = 1;
			cov.polls = LONG_MAX;
		}
		else if (!strcmp(cmd, "covcall")) {
			char* end;
			long tick = strtol(a1, &end, 10);
			if (!(cov.expected || cov.stage_only) || *end || tick < 0 || tick >= cov.polls - 1 || tick_total ||
			    (cov.count && tick < cov.calls[cov.count - 1].tick)) return 1;
			unsigned long procedure = strtoul(a2, &end, 10);
			if (*end || !procedure || procedure > 65535) return 1;
			struct CovCall call = { .tick = tick, .procedure = procedure };
			int prefix = 0;
			sscanf(line, "%*s %*s %*s%n", &prefix);
			const char* rest = line + prefix;
			while (*rest) {
				if (isspace((unsigned char)*rest)) { ++rest; continue; }
				long long value = strtoll(rest, &end, 10);
				if (end == rest || (*end && !isspace((unsigned char)*end)) ||
				    value < INT32_MIN || value > INT32_MAX || call.argc == COV_SCALAR_ARGS) return 1;
				call.args[call.argc++] = (int32_t)value;
				rest = end;
			}
			struct CovCall* calls = realloc(cov.calls, (cov.count + 1) * sizeof(*calls));
			if (!calls) return 1;
			cov.calls = calls;
			cov.calls[cov.count++] = call;
		}
		else if (!strcmp(cmd, "covblock")) {
			char* end;
			long tick = strtol(a1, &end, 10);
			if (!(cov.expected || cov.stage_only) || *end || tick < 0 || tick >= cov.polls - 1 || tick_total ||
			    (cov.count && tick < cov.calls[cov.count - 1].tick)) return 1;
			unsigned long block = strtoul(a2, &end, 16);
			if (*end || (block & 3) || block < COV_STAGE_BLOCKS || block >= COV_STAGE_BLOCKS_END) return 1;
			int prefix = 0;
			sscanf(line, "%*s %*s %*s %n", &prefix);
			const char* hex = line + prefix;
			size_t digits = strspn(hex, "0123456789abcdef");
			if (!digits || (digits & 1) || hex[digits + strspn(hex + digits, " \r\n\t")] ||
			    block + digits / 2 > COV_STAGE_BLOCKS_END) return 1;
			for (unsigned i = 0; i < cov.count; ++i)
				if (cov.calls[i].block && block < cov.calls[i].block + cov.calls[i].length &&
				    cov.calls[i].block < block + digits / 2) return 1;
			struct CovCall call = { .tick = tick, .block = block, .length = digits / 2 };
			call.bytes = malloc(call.length);
			if (!call.bytes) return 1;
			for (unsigned i = 0; i < call.length; ++i) {
				unsigned value;
				sscanf(hex + i * 2, "%2x", &value);
				call.bytes[i] = value;
			}
			struct CovCall* calls = realloc(cov.calls, (cov.count + 1) * sizeof(*calls));
			if (!calls) return 1;
			cov.calls = calls;
			cov.calls[cov.count++] = call;
		}
		else if (!strcmp(cmd, "covbody")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.bodies || tick_total ||
			    sscanf(line, "%*s %ld %ld %u %u%n", &cov.body_first, &cov.body_last,
			           &cov.body_id, &cov.body_mode, &end) != 4 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.body_first < 0 ||
			    cov.body_last < cov.body_first || cov.body_last >= cov.polls ||
			    !cov.body_id || cov.body_mode > 255) return 1;
			snprintf(path, sizeof(path), "%s/scene-body.bin", outdir);
			cov.bodies = fopen(path, "wb");
			if (!cov.bodies) { perror("covbody"); return 1; }
		}
		else if (!strcmp(cmd, "covwarp")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.warp || tick_total ||
			    sscanf(line, "%*s %ld %ld%n", &cov.warp_first, &cov.warp_last, &end) != 2 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.warp_first < 0 ||
			    cov.warp_last < cov.warp_first || cov.warp_last >= cov.polls) return 1;
			snprintf(path, sizeof(path), "%s/warp-circle-lift.bin", outdir);
			cov.warp = fopen(path, "wb");
			if (!cov.warp) { perror("covwarp"); return 1; }
		}
		else if (!strcmp(cmd, "covresult")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.result || tick_total ||
			    sscanf(line, "%*s %ld %ld%n", &cov.result_first, &cov.result_last, &end) != 2 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.result_first < 0 ||
			    cov.result_last < cov.result_first || cov.result_last >= cov.polls) return 1;
			snprintf(path, sizeof(path), "%s/result-menu.bin", outdir);
			cov.result = fopen(path, "wb");
			if (!cov.result) { perror("covresult"); return 1; }
		}
		else if (!strcmp(cmd, "covhead")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.head || tick_total ||
			    sscanf(line, "%*s %ld %ld%n", &cov.head_first, &cov.head_last, &end) != 2 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.head_first < 0 ||
			    cov.head_last < cov.head_first || cov.head_last >= cov.polls) return 1;
			snprintf(path, sizeof(path), "%s/head-foreground.bin", outdir);
			cov.head = fopen(path, "wb");
			if (!cov.head) { perror("covhead"); return 1; }
		}
		else if (!strcmp(cmd, "covpile")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.pile || tick_total ||
			    sscanf(line, "%*s %ld %ld%n", &cov.pile_first, &cov.pile_last, &end) != 2 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.pile_first < 0 ||
			    cov.pile_last < cov.pile_first || cov.pile_last >= cov.polls) return 1;
			snprintf(path, sizeof(path), "%s/pile-driver-sprite.bin", outdir);
			cov.pile = fopen(path, "wb");
			if (!cov.pile) { perror("covpile"); return 1; }
		}
		else if (!strcmp(cmd, "covtask")) {
			int end;
			char path[1024];
			if (!cov.expected || cov.task || tick_total ||
			    sscanf(line, "%*s %ld %ld %u %x %u %x%n", &cov.task_first, &cov.task_last, &cov.task_id,
			           &cov.task_pos, &cov.task_width, &cov.task_hp, &end) != 6 ||
			    (cov.task_pos && cov.task_width != 2 && cov.task_width != 4) || cov.task_pos > 0x2000 || cov.task_hp > 0x2000 ||
			    line[end + strspn(line + end, " \r\n\t")] || cov.task_first < 0 ||
			    cov.task_last < cov.task_first || cov.task_last >= cov.polls ||
			    !cov.task_id || cov.task_id > 0xFFFF) return 1;
			snprintf(path, sizeof(path), "%s/staged-task.bin", outdir);
			cov.task = fopen(path, "wb");
			if (!cov.task) { perror("covtask"); return 1; }
		}
		else if (!strcmp(cmd, "tickdump")) {
			// Ticks are decimal. Addresses, offsets and lengths are hex.
			char path[1024], *rest = line;
			snprintf(path, sizeof(path), "%s/%s.bin", outdir, a1);
			if (tickdump_f) fclose(tickdump_f);
			tickdump_f = fopen(path, "wb");
			if (!tickdump_f) { perror(path); return 1; }
			strtok(rest, " \t\r\n");
			strtok(NULL, " \t\r\n");
			const char* schedule = strtok(NULL, " \t\r\n");
			if (!tickdump_schedule(schedule)) {
				fprintf(stderr, "invalid tickdump schedule: %s\n", schedule ? schedule : "");
				return 1;
			}
			tickdump_n = 0;
			for (char* t = strtok(NULL, ", \t\r\n"); t; t = strtok(NULL, ", \t\r\n")) {
				unsigned addr = 0, offset = 0, len = 2, o[4] = {0}, list = 0, destroy = 0;
				int indirect = 0, end = 0, depth = 0, task = 0;
				int keyinput = !strcmp(t, "keyinput");
				if (keyinput) {
					end = sizeof("keyinput") - 1;
				} else if (!strncmp(t, "taskn:", 6)) {
					task = 2;
					if (sscanf(t, "taskn:%x:%x:%x%n", &list, &destroy, &len, &end) != 3 || list > 15 || len > 4)
						end = 0;
				} else if (!strncmp(t, "task:", 5)) {
					task = 1;
					if (sscanf(t, "task:%x:%x+%x:%x%n", &list, &destroy, &offset, &len, &end) != 4 || list > 15)
						end = 0;
				} else if (sscanf(t, "%x+%x+%x+%x+%x:%x%n", &addr, &o[0], &o[1], &o[2], &o[3], &len, &end) == 6) {
					indirect = 1, depth = 3, offset = o[3];
				} else if (sscanf(t, "%x+%x+%x+%x:%x%n", &addr, &o[0], &o[1], &o[2], &len, &end) == 5) {
					indirect = 1, depth = 2, offset = o[2];
				} else if (sscanf(t, "%x+%x+%x:%x%n", &addr, &o[0], &o[1], &len, &end) == 4) {
					indirect = 1, depth = 1, offset = o[1];
				} else {
					indirect = sscanf(t, "%x+%x:%x%n", &addr, &offset, &len, &end) == 3;
					if (!indirect && sscanf(t, "%x:%x%n", &addr, &len, &end) != 2) end = 0;
				}
				if (!end || t[end] || !len || tickdump_n == 32 ||
				    (indirect && ((addr & 3) || !tickdump_ram(addr, 4)))) {
					fprintf(stderr, "invalid tickdump region: %s\n", t);
					return 1;
				}
				tickdump_r[tickdump_n].addr = addr;
				tickdump_r[tickdump_n].offset = offset;
				tickdump_r[tickdump_n].len = len;
				tickdump_r[tickdump_n].keyinput = keyinput;
				tickdump_r[tickdump_n].depth = depth;
				for (int d = 0; d < depth; ++d) tickdump_r[tickdump_n].chain[d] = o[d];
				tickdump_r[tickdump_n].task = task;
				tickdump_r[tickdump_n].list = list;
				tickdump_r[tickdump_n].destroy = destroy & ~1u;
				tickdump_r[tickdump_n++].indirect = indirect;
			}
			if (!tickdump_n) { fprintf(stderr, "tickdump needs at least one region\n"); return 1; }
		}
		else if (!strcmp(cmd, "holdt")) {
			int want = atoi(a2), f = 0;
			core->setKeys(core, strcmp(a1, "NONE") ? parse_keys(a1) : 0);
			tick_hits = 0;
			while (tick_pc && !cov.status && tick_hits < want && f < want * 60 + 600) { run_frames(1); ++f; }
			if (tick_hits < want && cov.status != COV_DIFFERENT) {
				fprintf(stderr, "holdt: %d of %d ticks\n", tick_hits, want);
				if (cov.expected) cov.status = COV_ERROR;
			}
		}
		else if (!strcmp(cmd, "tap")) { core->setKeys(core, parse_keys(a1)); run_frames(2); core->setKeys(core, 0); run_frames(8); }
		else if (!strcmp(cmd, "shot")) {
			if (!fb) { fprintf(stderr, "shot needs a video buffer\n"); return 1; }
			shot(a1);
		}
		else if (!strcmp(cmd, "save")) savestate(a1, 0);
		else if (!strcmp(cmd, "load")) savestate(a1, 1);
		else if (!strcmp(cmd, "loadstate")) loadstate(a1);
		else if (!strcmp(cmd, "savefull")) savefull(a1);
#ifdef USE_FFMPEG
		else if (!strcmp(cmd, "record")) {
			FFmpegEncoderInit(&encoder);
			if (!FFmpegEncoderSetAudio(&encoder, "aac", 192 * 1024) || !FFmpegEncoderSetVideo(&encoder, "libx264", -18, 0)
			    || !FFmpegEncoderSetContainer(&encoder, "mp4")) { fprintf(stderr, "encoder setup failed\n"); exit(1); }
			FFmpegEncoderSetDimensions(&encoder, W * 4, H * 4);
			if (!FFmpegEncoderOpen(&encoder, a1)) { fprintf(stderr, "cannot record to %s\n", a1); exit(1); }
			core->setAVStream(core, &encoder.d);
			recording = 1;
		}
		else if (!strcmp(cmd, "stoprecord")) stop_recording();
#endif
		else if (!strcmp(cmd, "peek")) {
			/* Through the bus, so the BIOS region shows its open-bus value. */
			uint32_t addr = (uint32_t)strtoul(a1, NULL, 16);
			printf("peek %08x %08x %04x %02x\n", addr, core->busRead32(core, addr & ~3u),
			       core->busRead16(core, addr & ~1u), core->busRead8(core, addr));
		}
		else if (!strcmp(cmd, "dump")) {
			// dump NAME ADDR:LEN  (hex) -> OUTDIR/NAME.bin
			unsigned addr = 0, len = 0;
			sscanf(a2, "%x:%x", &addr, &len);
			char path[1024];
			snprintf(path, sizeof(path), "%s/%s.bin", outdir, a1);
			FILE* f = fopen(path, "wb");
			for (unsigned i = 0; i < len; ++i) fputc(core->rawRead8(core, addr + i, -1), f);
			fclose(f);
		}
		else if (!strcmp(cmd, "watch")) {
			unsigned addr = 0, len = 4;
			sscanf(a1, "%x:%x", &addr, &len);
			watch_lo = addr; watch_hi = addr + len;
			cpu->memory.store32 = h_store32;
			cpu->memory.store16 = h_store16;
			cpu->memory.store8 = h_store8;
			cpu->memory.storeMultiple = h_storeMultiple;
		}
		else if (!strcmp(cmd, "poke") || !strcmp(cmd, "freeze")) {
			// poke ADDR[:SIZE] VALUE   (hex; SIZE 1/2/4, default 4)
			// freeze ADDR[:SIZE] VALUE  same, rewritten before every frame
			unsigned addr = 0, size = 4, val = 0;
			sscanf(a1, "%x:%x", &addr, &size);
			sscanf(a2, "%x", &val);
			poke(addr, size, val);
			if (cmd[0] == 'f' && nfreeze < 32) {
				freezes[nfreeze].addr = addr; freezes[nfreeze].size = size; freezes[nfreeze].val = val;
				nfreeze++;
			}
		}
		else if (!strcmp(cmd, "unfreeze")) nfreeze = 0;
		else if (!strcmp(cmd, "cable")) {
#ifdef HAS_CABLE_PEER
			distribution_parent = false;
			rfu_kind = RFU_PEER_NONE;
			if (!strcmp(a1, "bike-lobby")) bike_peer_kind = BIKE_PEER_LOBBY;
			else if (!strcmp(a1, "bike-race")) bike_peer_kind = BIKE_PEER_RACE;
			else if (!strcmp(a1, "data-distribution")) distribution_parent = true;
			else if (!strcmp(a1, "rfu-adapter")) rfu_kind = RFU_PEER_ADAPTER;
			else if (!strcmp(a1, "rfu-crossover")) rfu_kind = RFU_PEER_CROSSOVER;
			else if (!strcmp(a1, "rfu-crossover-win")) rfu_kind = RFU_PEER_CROSSOVER_WIN;
			else if (!strcmp(a1, "rfu-crossover-timeout")) rfu_kind = RFU_PEER_CROSSOVER_TIMEOUT;
			else if (!strcmp(a1, "rfu-crossover-four-timeouts")) rfu_kind = RFU_PEER_CROSSOVER_FOUR_TIMEOUTS;
			else if (!strcmp(a1, "rfu-crossover-fruit")) rfu_kind = RFU_PEER_CROSSOVER_FRUIT;
			else if (!strcmp(a1, "rfu-crossover-signal-loss")) rfu_kind = RFU_PEER_CROSSOVER_SIGNAL_LOSS;
			else if (!strcmp(a1, "rfu-crossover-recovery")) rfu_kind = RFU_PEER_CROSSOVER_RECOVERY;
			else if (!strcmp(a1, "rfu-crossover-request-error")) rfu_kind = RFU_PEER_CROSSOVER_REQUEST_ERROR;
			else if (!strcmp(a1, "rfu-crossover-wrong-serial")) rfu_kind = RFU_PEER_CROSSOVER_WRONG_SERIAL;
			else if (!strcmp(a1, "rfu-crossover-oversize-status")) rfu_kind = RFU_PEER_CROSSOVER_OVERSIZE_STATUS;
			else { fprintf(stderr, "Unknown cable peer: %s\n", a1); return 1; }
			cable_reset(&cable_driver);
			GBASIOSetDriver(&((struct GBA*)core->board)->sio, &cable_driver);
#else
			fprintf(stderr, "The cable peer requires the mGBA 0.11 SIO driver API\n");
			return 1;
#endif
		}
		else if (!strcmp(cmd, "lux")) {
			lux = atoi(a1);
			if (sol_f) fprintf(sol_f, "l %ld %d\n", sol_handlers, lux);
		}
		else if (!strcmp(cmd, "rtcfault")) {
			// A faulty clock chip, as the port's recipe field "rtcFault" (hw_set_rtc_fault).
			struct GBA* gba = core->board;
			if (!strcmp(a1, "status") && *a2) gba->memory.hw.rtc.control = (uint8_t)strtoul(a2, NULL, 16);
			else if (!strcmp(a1, "absent")) gba->memory.hw.devices &= ~HW_RTC;
			else { fprintf(stderr, "rtcfault status HEX | rtcfault absent\n"); return 1; }
		}
		else if (!strcmp(cmd, "solarirqs")) {
			char path[1024], *at = line, *end;
			uint32_t pc, lit;
			snprintf(path, sizeof(path), "%s/solarirqs.tsv", outdir);
			while (*at && !isspace((unsigned char)*at)) at++;
			for (int n = 0;; n++) {
				unsigned long entry = strtoul(at, &end, 16);
				if (end == at) break;
				at = end;
				if (sol_f || n > SOL_SYNC_MAX || !first_literal((uint32_t)entry, &pc, &lit)) { n = -1; sol_nsync = -1; break; }
				if (!n) { sol_handler_pc = pc; sol_handler_lit = lit; }
				else { sol_sync_pc[n - 1] = pc; sol_sync_lit[n - 1] = lit; sol_nsync = n; }
				if (lit < sol_lit_lo) sol_lit_lo = lit;
				if (lit > sol_lit_hi) sol_lit_hi = lit;
			}
			if (sol_nsync < 1 || !(sol_f = fopen(path, "w"))) {
				fprintf(stderr, "solarirqs HANDLER SYNC...: needs a literal load near each entry\n");
				return 1;
			}
			// The handler's stores count as data accesses too (sol_note).
			cpu->memory.store32 = h_store32;
			cpu->memory.store16 = h_store16;
			cpu->memory.store8 = h_store8;
		}
		else if (!strcmp(cmd, "solartrace")) sol_trace = 1;
		else if (!strcmp(cmd, "rtc")) core->rtc.value = (int64_t) strtoll(a1, NULL, 10) * 1000;
		else if (!strcmp(cmd, "rtcrun")) {
			rtc_base = (int64_t) strtoll(a1, NULL, 10) * 1000;
			rtc_running = 1;
			core->rtc.value = rtc_base;
		}
		else if (!strcmp(cmd, "vblanks")) {
			char path[1024];
			snprintf(path, sizeof(path), "%s/vblanks.tsv", outdir);
			if (vbl_f || !first_literal((uint32_t)strtoul(a1, NULL, 16), &vbl_wait_pc, &vbl_wait_lit) ||
			    !first_literal((uint32_t)strtoul(a2, NULL, 16), &vbl_handler_pc, &vbl_handler_lit) ||
			    !(vbl_f = fopen(path, "w"))) {
				fprintf(stderr, "vblanks WAIT HANDLER: needs a literal load near each entry\n");
				return 1;
			}
		}
		else if (!strcmp(cmd, "trace")) tracing = !strcmp(a1, "on");
		else if (!strcmp(cmd, "probe")) add_probe(a1, a2);
		else if (!strcmp(cmd, "probemem")) add_probe_mem(line);
		else if (!strcmp(cmd, "watchpc")) {
			unsigned addr = 0; int lo = 0, hi = 0;
			if (sscanf(line, "%*s %x %d %d", &addr, &lo, &hi) != 3) { fprintf(stderr, "watchpc ADDR LO HI\n"); return 1; }
			until_pc = addr; until_lo = lo; until_hi = hi; until_hit = 0;
		}
		else if (!strcmp(cmd, "waitpc")) {
			int f = 0, max = atoi(a1), want = *a2 ? atoi(a2) : 1;
			while (until_pc && until_hit < want && f < max) { run_frames(1); ++f; }
			if (until_hit < want) fprintf(stderr, "waitpc %X: reached %d of %d times in %d frames\n", until_pc, until_hit, want, max);
			until_pc = 0;
		}
		else if (!strcmp(cmd, "unprobe")) { nprobes = 0; probe_lo = UINT32_MAX; probe_hi = 0; }
		else if (!strcmp(cmd, "mark")) {
			end_segment();
			if (!seg_exec) {
				if (rom_reader) seg_reader = calloc(ROM_SIZE, 4);
				seg_exec = calloc(ROM_SIZE / 2, 1);
			}
			if (seg_reader) memset(seg_reader, 0, ROM_SIZE * 4);
			memset(seg_exec, 0, ROM_SIZE / 2);
			strncpy(seg_name, a1, sizeof(seg_name) - 1);
		}
		else if (!observe_command(line) && !draw_trace_command(core, outdir, line)) { fprintf(stderr, "unknown command %s\n", cmd); return 1; }
		fprintf(stderr, "[frame %u] %s %s %s\n", core->frameCounter(core), cmd, a1, a2);
		if (cov.status) break;
	}
	if (cov.expected) {
		if (fclose(cov.expected) || fclose(cov.observed)) return 1;
		if (cov.bodies && fclose(cov.bodies)) return 1;
		if (cov.warp && fclose(cov.warp)) return 1;
		if (cov.result && fclose(cov.result)) return 1;
		if (cov.head && fclose(cov.head)) return 1;
		if (cov.pile && fclose(cov.pile)) return 1;
		if (cov.task && fclose(cov.task)) return 1;
		printf("portcov-v3 %s %ld %u\n",
		       cov.status == COV_COMPLETE ? "complete" : cov.status == COV_DIFFERENT ? "different" : "error",
		       tick_total, cov.applied);
		for (unsigned i = 0; i < cov.count; ++i) free(cov.calls[i].bytes);
		free(cov.calls);
	}
	end_segment();
	observe_close();
	draw_trace_close();
#ifdef USE_FFMPEG
	stop_recording();
#endif
	if (probe_file && fclose(probe_file)) { perror("probes.tsv"); return 1; }
	if (probemem_file && fclose(probemem_file)) { perror("probemem.tsv"); return 1; }
	if (tickdump_f && fclose(tickdump_f)) { perror("tickdump"); return 1; }
	if (vbl_f) {
		fprintf(vbl_f, "end %ld %ld %ld\n", vbl_waits, vbl_handlers, tick_total);
		if (fclose(vbl_f)) { perror("vblanks.tsv"); return 1; }
	}
	if (sol_f) {
		fprintf(sol_f, "end %ld %ld %ld %ld\n", sol_syncs, sol_handlers, tick_total, sol_nested);
		if (fclose(sol_f)) { perror("solarirqs.tsv"); return 1; }
	}
	if (getenv("BOKTAI3_NO_COVERAGE") || (cov.expected && cov.status != COV_COMPLETE)) {
		core->deinit(core);
		return 0;
	}
#ifdef STUDIO_EXPERIMENTS
	if (getenv("BOKTAI3_OBSERVATIONS_ONLY")) {
		core->deinit(core);
		return 0;
	}
#endif
	write_cov("total", rom_reader, rom_exec);
	char path[1024];
	if (rom_word32) {
		snprintf(path, sizeof(path), "%s/total.word32", outdir);
		FILE* fw = fopen(path, "wb"); fwrite(rom_word32, 4, ROM_SIZE / 4, fw); fclose(fw);
	}
	snprintf(path, sizeof(path), "%s/total.iwram_exec", outdir);
	FILE* f = fopen(path, "wb"); fwrite(iwram_exec, 1, sizeof(iwram_exec), f); fclose(f);
	snprintf(path, sizeof(path), "%s/total.ewram_exec", outdir);
	f = fopen(path, "wb"); fwrite(ewram_exec, 1, sizeof(ewram_exec), f); fclose(f);
	core->deinit(core);
	return 0;
}
