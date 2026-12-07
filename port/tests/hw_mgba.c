/* Optional independent oracle. Reads the user's ROM; writes no ROM data. */
#include "hw.h"
#include "hw_rtc.h"
#include "gba/types.h"
#include <mgba/core/core.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/arm/isa-inlines.h>
#include <mgba/internal/gba/bios.h>
#include <mgba/internal/gba/gba.h>
#undef UNUSED
#include "gba/m4a_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level, const char *format, va_list args)
{
    (void)logger; (void)category;
    if (!strncmp(format, "Attempting to divide", 20)) return; /* arm_arith_oracle's BIOS cases */
    if (level & (mLOG_FATAL | mLOG_ERROR)) vfprintf(stderr, format, args);
}
static struct mLogger logger = {quiet_log, NULL};

static void swi(struct mCore *core, unsigned n, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    struct ARMCore *cpu = core->cpu;
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b;
    cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    GBASwi16(cpu, (int)n);
}

static int rom_call(struct mCore *core, uint32_t entry, uint32_t a, uint32_t b, uint32_t c)
{
    struct ARMCore *cpu = core->cpu;
    unsigned instructions;
    core->busWrite16(core, 0x0203f000, 0xe7fe);
    cpu->cpsr.i = 1; cpu->halted = 0;
    ARMSetPrivilegeMode(cpu, MODE_SYSTEM);
    _ARMSetMode(cpu, MODE_THUMB);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b; cpu->gprs[2] = (int32_t)c;
    cpu->gprs[ARM_SP] = 0x03007d00; cpu->gprs[ARM_LR] = 0x0203f001;
    cpu->gprs[ARM_PC] = (int32_t)entry;
    ThumbWritePC(cpu);
    for (instructions = 0; instructions < 2000000; ++instructions) {
        if ((uint32_t)cpu->gprs[ARM_PC] == 0x0203f002) return 0;
        core->step(core);
    }
    fprintf(stderr, "ROM call %08X did not return (pc %08X)\n", entry, cpu->gprs[ARM_PC]);
    return 1;
}

static int eeprom_oracle(struct mCore *core)
{
    struct GBA *gba = core->board;
    static Hw hw;
    uint16_t data[] = {0x1234,0x5678,0x9abc,0xdef0};
    extern uint16_t Eeprom_WriteBlock(uint16_t, const uint16_t *, uint8_t);
    unsigned i;
    GBASavedataForceType(&gba->memory.savedata, SAVEDATA_EEPROM);
    if (rom_call(core, 0x082485ec, 64, 0, 0) || ((struct ARMCore *)core->cpu)->gprs[0]) return 1;
    for (i = 0; i < 4; ++i) core->busWrite16(core, 0x02003000 + i * 2, data[i]);
    if (rom_call(core, 0x08248778, 17, 0x02003000, 0) || ((struct ARMCore *)core->cpu)->gprs[0]) {
        fprintf(stderr,"Original EEPROM write failed\n"); return 1;
    }
    if (rom_call(core, 0x082486b4, 17, 0x02003020, 0) || ((struct ARMCore *)core->cpu)->gprs[0]) return 1;
    for (i = 0; i < 4; ++i) if (core->busRead16(core, 0x02003020 + i * 2) != data[i]) {
        fprintf(stderr, "Original EEPROM readback failed\n"); return 1;
    }
    hw_init(&hw, NULL); hw_bind(&hw);
    if (Eeprom_WriteBlock(17, data, 0)) return 1;
    for (i = 0; i < 8; ++i) if (hw.save[17 * 8 + i] != gba->memory.savedata.data[17 * 8 + i]) {
        fprintf(stderr,"EEPROM backing byte %u: original %u / port %u\n", i, gba->memory.savedata.data[17 * 8 + i], hw.save[17 * 8 + i]); return 1;
    }
    hw_bind(NULL);
    puts("Original EEPROM SDK: PASS (block readback and save-file bytes)");
    return 0;
}

static int mixer_oracle(struct mCore *core)
{
    struct ARMCore *cpu = core->cpu;
    struct SoundInfo sound = {0};
    struct { uint16_t type, status; uint32_t freq, loop, size; int8_t data[20]; } wave =
        {0, 0x4000, 4000 * 1024, 0, 16, {0,32,64,96,127,96,64,32,0,-32,-64,-96,-128,-96,-64,-32,0,0,0,0}};
    unsigned i, instructions;
    int16_t pcm[32];
    for (i = 0; i < 0x1c00; ++i) core->busWrite8(core, 0x02000000 + i, 0);
    for (i = 0; i < 0x400; ++i) core->busWrite8(core, 0x030035f0 + i, core->busRead8(core, 0x0822f248 + i));
    for (i = 0; i < sizeof(wave); ++i) core->busWrite8(core, 0x02002000 + i, ((uint8_t *)&wave)[i]);
    core->busWrite32(core, 0x03007ff0, 0x02000000);
    core->busWrite32(core, 0x02000000, ID_NUMBER);
    core->busWrite8(core, 0x02000006, 1);
    core->busWrite8(core, 0x02000007, 15);
    core->busWrite8(core, 0x0200000b, 1);
    core->busWrite32(core, 0x02000010, 16);
    core->busWrite32(core, 0x02000018, 1049);
    core->busWrite32(core, 0x02000028, 0x0822fe19); /* existing bx lr */
    core->busWrite8(core, 0x02000050, 0x80);
    core->busWrite8(core, 0x02000052, 255); core->busWrite8(core, 0x02000053, 255);
    core->busWrite8(core, 0x02000054, 255); core->busWrite8(core, 0x02000055, 255);
    core->busWrite8(core, 0x02000056, 128); core->busWrite8(core, 0x02000057, 128);
    core->busWrite32(core, 0x02000070, 4000); core->busWrite32(core, 0x02000074, 0x02002000);
    sound.maxChans = 1; sound.masterVolume = 15; sound.pcmDmaPeriod = 1;
    sound.pcmFreq = 8000; sound.divFreq = 1049;
    sound.chans[0].wav = (struct WaveData *)&wave;
    sound.chans[0].statusFlags = 0x80;
    sound.chans[0].leftVolume = sound.chans[0].rightVolume = 255;
    sound.chans[0].attack = sound.chans[0].decay = 255;
    sound.chans[0].sustain = sound.chans[0].release = 128;
    sound.chans[0].frequency = 4000;
    core->busWrite16(core, 0x0203f000, 0xe7fe);
    cpu->cpsr.i = 1; cpu->halted = 0;
    ARMSetPrivilegeMode(cpu, MODE_SYSTEM);
    _ARMSetMode(cpu, MODE_THUMB);
    cpu->gprs[ARM_SP] = 0x03007d00; cpu->gprs[ARM_LR] = 0x0203f001;
    cpu->gprs[ARM_PC] = 0x0822f1c4;
    ThumbWritePC(cpu);
    for (instructions = 0; instructions < 100000; ++instructions) {
        if ((uint32_t)cpu->gprs[ARM_PC] == 0x0203f002) break;
        core->step(core);
    }
    if (instructions == 100000) { fprintf(stderr, "Mixer call did not return (pc %08X)\n", cpu->gprs[ARM_PC]); return 1; }
    if (hw_mp2k_mix(&sound, pcm, 16, 8000)) return 1;
    FILE *comparison = fopen("build/demo/mixer-comparison.csv", "w");
    if (comparison) fputs("sample,original,portable\n", comparison);
    for (i = 0; i < 16; ++i) {
        int reference = (int8_t)core->busRead8(core, 0x02000350 + i);
        int actual = sound.pcmBuffer[i];
        if (comparison) fprintf(comparison, "%u,%d,%d\n", i, reference, actual);
        if (abs(reference - actual) > 1) {
            fprintf(stderr, "Mixer sample %u: original %d / port %d\n", i, reference, actual); return 1;
        }
    }
    if (comparison) fclose(comparison);
    if (core->busRead32(core, 0x0200006c) != sound.chans[0].fw || core->busRead32(core, 0x02000068) != sound.chans[0].count) {
        fprintf(stderr, "Mixer channel position differs\n"); return 1;
    }
    puts("Original ROM mixer: PASS (PCM within one 8-bit unit, exact phase/count)");
    return 0;
}

static int mixer_state_oracle(struct mCore *core)
{
    unsigned variant, frame, i, cases = 0;
    for (variant = 0; variant < 8; ++variant) {
        struct SoundInfo sound = {0};
        struct { uint16_t type, status; uint32_t freq, loop, size; int8_t data[36]; } wave =
            {0, 0x4000, 4000 * 1024, 0, 32, {0}};
        struct SoundChannel *c = sound.chans;
        int16_t pcm[32];
        for (i = 0; i < 32; ++i) wave.data[i] = (int8_t)((i < 16 ? i : 32 - i) * 7 - 56);
        wave.data[32] = wave.data[0]; /* interpolation guard agrees with loop */
        if (variant & 4) { wave.status = 0; wave.data[32] = 0; }
        for (i = 0; i < 0x1c00; ++i) core->busWrite8(core, 0x02000000 + i, 0);
        for (i = 0; i < sizeof(wave); ++i) core->busWrite8(core, 0x02002000 + i, ((uint8_t *)&wave)[i]);
        sound.maxChans = 1; sound.masterVolume = 11; sound.pcmDmaPeriod = 1;
        sound.pcmFreq = 8000; sound.divFreq = 1049;
        c->wav = (struct WaveData *)&wave; c->statusFlags = 0x80;
        c->type = variant & 1 ? TONEDATA_TYPE_FIX : 0;
        c->leftVolume = 230; c->rightVolume = 130;
        c->attack = variant & 2 ? 64 : 255; c->decay = 180;
        c->sustain = 70; c->release = 128; c->frequency = 4000;
        c->pseudoEchoVolume = 12; c->pseudoEchoLength = 3;
        core->busWrite32(core, 0x02000000, ID_NUMBER);
        core->busWrite8(core, 0x02000006, sound.maxChans);
        core->busWrite8(core, 0x02000007, sound.masterVolume);
        core->busWrite8(core, 0x0200000b, 1);
        core->busWrite32(core, 0x02000010, 16);
        core->busWrite32(core, 0x02000018, 1049);
        core->busWrite32(core, 0x02000028, 0x0822fe19);
        for (i = 0; i < 36; ++i) core->busWrite8(core, 0x02000050 + i, ((uint8_t *)c)[i]);
        core->busWrite32(core, 0x02000074, 0x02002000);
        for (frame = 0; frame < 12; ++frame) {
            if (frame == 5 && c->statusFlags) {
                c->statusFlags |= 0x40;
                core->busWrite8(core, 0x02000050, core->busRead8(core, 0x02000050) | 0x40);
            }
            if (rom_call(core, 0x0822f1c4, 0, 0, 0) || hw_mp2k_mix(&sound, pcm, 16, 8000)) return 1;
            for (i = 0; i < 16; ++i) {
                int ref_right = (int8_t)core->busRead8(core, 0x02000350 + i);
                int ref_left = (int8_t)core->busRead8(core, 0x02000980 + i);
                if (abs(ref_right - sound.pcmBuffer[i]) > 1 || abs(ref_left - sound.pcmBuffer[PCM_DMA_BUF_SIZE + i]) > 1) {
                    fprintf(stderr, "Mixer case %u frame %u sample %u: original %d/%d port %d/%d\n", variant, frame, i, ref_left, ref_right, sound.pcmBuffer[PCM_DMA_BUF_SIZE + i], sound.pcmBuffer[i]); return 1;
                }
            }
            if (core->busRead8(core, 0x02000050) != c->statusFlags ||
                (c->statusFlags && (core->busRead8(core, 0x02000059) != c->envelopeVolume ||
                 core->busRead32(core, 0x02000068) != c->count || core->busRead32(core, 0x0200006c) != c->fw))) {
                fprintf(stderr, "Mixer state case %u frame %u: flags %u/%u env %u/%u count %u/%u phase %u/%u\n", variant, frame,
                    core->busRead8(core, 0x02000050), c->statusFlags, core->busRead8(core, 0x02000059), c->envelopeVolume,
                    core->busRead32(core, 0x02000068), c->count, core->busRead32(core, 0x0200006c), c->fw); return 1;
            }
            ++cases;
        }
    }
    printf("Original mixer state: PASS (%u frames: fixed/interpolated, loop/end, ADSR and pseudo echo)\n", cases);
    return 0;
}

static int mixer_reverb_oracle(struct mCore *core)
{
    static const unsigned reverbs[] = {1, 32, 64, 127};
    unsigned counter, level, i, cases = 0;
    for (counter = 0; counter <= 3; ++counter) for (level = 0; level < 4; ++level) {
        struct SoundInfo sound = {0};
        int16_t pcm[32];
        for (i = 0; i < 0x350; ++i) core->busWrite8(core, 0x02000000 + i, 0);
        sound.reverb = (uint8_t)reverbs[level];
        sound.pcmDmaCounter = (uint8_t)counter;
        sound.pcmDmaPeriod = 3;
        for (i = 0; i < PCM_DMA_BUF_SIZE * 2; ++i) {
            sound.pcmBuffer[i] = (int8_t)((i * 71 % 201) - 100);
            core->busWrite8(core, 0x02000350 + i, (uint8_t)sound.pcmBuffer[i]);
        }
        core->busWrite32(core, 0x02000000, ID_NUMBER);
        core->busWrite8(core, 0x02000004, sound.pcmDmaCounter);
        core->busWrite8(core, 0x02000005, sound.reverb);
        core->busWrite8(core, 0x0200000b, sound.pcmDmaPeriod);
        core->busWrite32(core, 0x02000010, 16);
        core->busWrite32(core, 0x02000028, 0x0822fe19);
        if (rom_call(core, 0x0822f1c4, 0, 0, 0) || hw_mp2k_mix(&sound, pcm, 16, 8000)) return 1;
        for (i = 0; i < PCM_DMA_BUF_SIZE * 2; ++i) if ((int8_t)core->busRead8(core, 0x02000350 + i) != sound.pcmBuffer[i]) {
            fprintf(stderr, "Reverb counter %u level %u byte %u differs\n", counter, reverbs[level], i); return 1;
        }
        ++cases;
    }
    printf("Original mixer reverb: PASS (%u ring/feedback cases, exact full buffer)\n", cases);
    return 0;
}

/* port/tests/arm_arith_cases.c, built through port/core/armops.py (port/hw/build.py). */
extern int32_t arm_case_lsl(int32_t, int32_t);
extern uint32_t arm_case_lsr(uint32_t, int32_t);
extern int32_t arm_case_asr(int32_t, int32_t);
extern int32_t arm_case_const_asr(uint8_t);
extern int32_t arm_case_sdiv(int32_t, int32_t);
extern int32_t arm_case_srem(int32_t, int32_t);
extern uint32_t arm_case_udiv(uint32_t, uint32_t);
extern uint32_t arm_case_urem(uint32_t, uint32_t);
extern int32_t arm_case_mul(int32_t, int32_t), arm_case_add(int32_t, int32_t), arm_case_neg(int32_t, int32_t);
extern double arm_case_dadd(double, double), arm_case_dsub(double, double), arm_case_dmul(double, double),
    arm_case_ddiv(double, double), arm_case_dfloat(int32_t);
extern float arm_case_fadd(float, float), arm_case_fsub(float, float), arm_case_fmul(float, float),
    arm_case_fdiv(float, float), arm_case_dtrunc(double);
extern int32_t arm_case_dfix(double);
extern uint32_t arm_case_dfixu(double);
extern uint8_t arm_case_ffixu8(float);

/* One Thumb instruction (op r0, r1; bx lr) run on the emulated ARM7. */
static int thumb_op(struct mCore *core, uint16_t opcode, uint32_t a, uint32_t b, uint32_t *result)
{
    core->busWrite16(core, 0x0203e000, opcode);
    core->busWrite16(core, 0x0203e002, 0x4770);
    if (rom_call(core, 0x0203e000, a, b, 0)) return 1;
    *result = (uint32_t)((struct ARMCore *)core->cpu)->gprs[0];
    return 0;
}

/* The C operators the game compiles to a Thumb register shift or a libgcc division
 * routine, as the port builds them (armops.py), against the ARM7 and the ROM's own
 * __divsi3 / __modsi3 / __udivsi3 / __umodsi3; and the BIOS Div/Mod SWI for the
 * divisors the BIOS cases above skip (0, and INT_MIN / -1). */
static int arm_arith_oracle(struct mCore *core)
{
    static const uint32_t values[] = {0, 1, 2, 20, 0x7f, 0x80, 0xff, 0x1234, 0x7fffffff, 0x80000000u,
                                      0x80000001u, 0xfffffffeu, 0xffffffffu, 0xdeadbeefu, 0x40000000u, 0x00010000u};
    static const uint32_t counts[] = {0, 1, 5, 15, 16, 30, 31, 32, 33, 63, 64, 65, 127, 128, 200, 255, 256, 257,
                                      288, 0x7fffffff, 0x80000000u, 0xffffffe0u, 0xffffffffu, 0xfffffffeu};
    static const uint32_t divisors[] = {0, 1, 2, 3, 7, 10, 0x7fffffff, 0x80000000u, 0xffffffffu, 0xfffffffdu,
                                        0x12345678u, 0x10000u};
    static const struct { const char *name; uint16_t opcode; } shifts[] = {
        {"lsl", 0x4088}, {"lsr", 0x40c8}, {"asr", 0x4108}};
    static const struct { const char *name; uint32_t entry; } routines[] = {
        {"__divsi3", 0x08249274}, {"__modsi3", 0x08249350}, {"__udivsi3", 0x08249420}, {"__umodsi3", 0x08249498}};
    struct ARMCore *cpu = core->cpu;
    uint32_t random = 0x2468ace1u, a, b, rom, port;
    unsigned i, j, k, cases = 0;
    for (k = 0; k < 3; ++k) for (i = 0; i < 16 + 4096; ++i) for (j = 0; j < 24; ++j) {
        if (i < 16) a = values[i];
        else { random = random * 1664525u + 1013904223u; a = random; }
        b = j < 24 ? counts[j] : 0;
        if (i >= 16 && j == 23) { random = random * 1664525u + 1013904223u; b = random; }
        if (thumb_op(core, shifts[k].opcode, a, b, &rom)) return 1;
        port = k == 0 ? (uint32_t)arm_case_lsl((int32_t)a, (int32_t)b)
             : k == 1 ? arm_case_lsr(a, (int32_t)b) : (uint32_t)arm_case_asr((int32_t)a, (int32_t)b);
        if (rom != port) {
            fprintf(stderr, "%s %08x by %08x: ARM %08x / port %08x\n", shifts[k].name, a, b, rom, port); return 1;
        }
        ++cases;
    }
    for (k = 0; k < 3; ++k) for (i = 0; i < 16 + 2048; ++i) {
        static const uint16_t opcodes[] = {0x4348, 0x1840, 0x4248}; /* muls r0, r1; adds r0, r0, r1; negs r0, r1 */
        if (i < 16) { a = values[i]; b = values[(i * 7 + 3) & 15]; }
        else { a = random = random * 1664525u + 1013904223u; b = random = random * 1664525u + 1013904223u; }
        if (thumb_op(core, opcodes[k], a, b, &rom)) return 1;
        port = (uint32_t)(k == 0 ? arm_case_mul((int32_t)a, (int32_t)b) : k == 1 ? arm_case_add((int32_t)a, (int32_t)b)
                                 : arm_case_neg((int32_t)a, (int32_t)b));
        if (rom != port) { fprintf(stderr, "op %04x %08x %08x: ARM %08x / port %08x\n", opcodes[k], a, b, rom, port); return 1; }
        ++cases;
    }
    for (i = 0; i < 256; ++i) {
        if (thumb_op(core, 0x4108, 20, i >> 1, &rom)) return 1;
        if ((int32_t)rom != arm_case_const_asr((uint8_t)i)) {
            fprintf(stderr, "20 >> (%u >> 1): ARM %d / port %d\n", i, (int32_t)rom, arm_case_const_asr((uint8_t)i)); return 1;
        }
        ++cases;
    }
    for (k = 0; k < 4; ++k) for (i = 0; i < 16 + 2048; ++i) for (j = 0; j < 12; ++j) {
        if (i < 16) a = values[i];
        else { random = random * 1664525u + 1013904223u; a = random >> (random & 15); }
        b = divisors[j];
        if (rom_call(core, routines[k].entry, a, b, 0)) return 1;
        rom = (uint32_t)cpu->gprs[0];
        port = k == 0 ? (uint32_t)arm_case_sdiv((int32_t)a, (int32_t)b)
             : k == 1 ? (uint32_t)arm_case_srem((int32_t)a, (int32_t)b)
             : k == 2 ? arm_case_udiv(a, b) : arm_case_urem(a, b);
        if (rom != port) {
            fprintf(stderr, "%s(%08x, %08x): ROM %08x / port %08x\n", routines[k].name, a, b, rom, port); return 1;
        }
        ++cases;
    }
    for (i = 0; i <= 16; ++i) {
        for (j = 0; j < 2; ++j) {
            int32_t n = i < 16 ? (int32_t)values[i] : INT32_MIN, d = j ? -1 : 0, r;
            if (j && i < 16) n = (int32_t)values[i] - 3;
            swi(core, 6, (uint32_t)n, (uint32_t)d, 0, 0);
            if (cpu->gprs[0] != Div(n, d) || cpu->gprs[1] != Mod(n, d) || cpu->gprs[0] != hw_bios_div(n, d, &r) || cpu->gprs[1] != r) {
                fprintf(stderr, "BIOS Div(%d, %d): mGBA %d rem %d / port %d rem %d\n", n, d, cpu->gprs[0], cpu->gprs[1], Div(n, d), Mod(n, d));
                return 1;
            }
            ++cases;
        }
    }
    printf("ARM7 shifts, wrapping mul/add/neg, libgcc division (armops.py), BIOS Div by 0 and INT_MIN/-1: PASS (%u cases)\n", cases);
    return 0;
}

static uint64_t bits64(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }
static double from64(uint64_t u) { double d; memcpy(&d, &u, 8); return d; }
static uint32_t bits32(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float from32(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

/* A ROM soft-float routine on doubles: the GBA keeps the high word first (r0, r2). */
static uint64_t rom_double(struct mCore *core, uint32_t entry, uint64_t a, uint64_t b)
{
    struct ARMCore *cpu = core->cpu;
    cpu->gprs[3] = (int32_t)(uint32_t)b;
    if (rom_call(core, entry, (uint32_t)(a >> 32), (uint32_t)a, (uint32_t)(b >> 32))) exit(1);
    return (uint64_t)(uint32_t)cpu->gprs[0] << 32 | (uint32_t)cpu->gprs[1];
}

static uint32_t lcg(uint32_t *state) { return *state = *state * 1664525u + 1013904223u; }

/* A normal double with a random sign and mantissa, exponent 2^(e - 40) for e in 0..span-1. */
static uint64_t random_double(uint32_t *r, unsigned span, unsigned below)
{
    uint32_t high = (lcg(r) & 0x800fffffu) | ((0x3ffu + lcg(r) % span - below) << 20);
    return (uint64_t)high << 32 | lcg(r);
}

/* The ROM's fp-bit soft-float (libgcc_dp.c / libgcc_fp.c: the routines agbcc calls for
 * every float and double operator) against the host IEEE arithmetic clang gives the port.
 * Everything must agree bit for bit (measured: it does, for normal operands; denormal,
 * infinite and NaN operands are not drawn; notes/port-differences-4_2026-12-06.md). */
static int soft_float_oracle(struct mCore *core)
{
    static const struct { const char *name; uint32_t entry; } dops[] = {
        {"__adddf3", 0x082499E4}, {"__subdf3", 0x08249A14}, {"__muldf3", 0x08249A4C}, {"__divdf3", 0x08249CF4}};
    static const struct { const char *name; uint32_t entry; } fops[] = {
        {"__addsf3", 0x0824A5A4}, {"__subsf3", 0x0824A5D0}, {"__mulsf3", 0x0824A604}, {"__divsf3", 0x0824A768}};
    static const uint64_t edges[] = {0x7ff8000000000000ull, 0x41e0000000000000ull, 0xc1e0000000200000ull,
                                     0x41dfffffffffffffull, 0xc1e0000000000000ull, 0x3fe0000000000000ull};
    struct ARMCore *cpu = core->cpu;
    uint32_t r = 0x9e3779b9u;
    unsigned k, i, differ, cases = 0;
    for (k = 0; k < 4; ++k) {
        differ = 0;
        for (i = 0; i < 20000; ++i) {
            uint64_t a = random_double(&r, 81, 40), b = random_double(&r, 81, 40), rom, port;
            double x = from64(a), y = from64(b);
            rom = rom_double(core, dops[k].entry, a, b);
            port = bits64(k == 0 ? arm_case_dadd(x, y) : k == 1 ? arm_case_dsub(x, y)
                        : k == 2 ? arm_case_dmul(x, y) : arm_case_ddiv(x, y));
            if (rom != port) {
                if (differ < 2)
                    printf("    %s(%016llx, %016llx): ROM %016llx / port %016llx\n", dops[k].name,
                           (unsigned long long)a, (unsigned long long)b, (unsigned long long)rom, (unsigned long long)port);
                ++differ;
            }
            ++cases;
        }
        printf("  soft-float %s: %u of 20000 random cases differ from IEEE\n", dops[k].name, differ);
        if (differ) return 1;
    }
    for (k = 0; k < 4; ++k) {
        differ = 0;
        for (i = 0; i < 20000; ++i) {
            uint32_t a = (lcg(&r) & 0x807fffffu) | ((127u + lcg(&r) % 41u - 20u) << 23);
            uint32_t b = (lcg(&r) & 0x807fffffu) | ((127u + lcg(&r) % 41u - 20u) << 23), port;
            float x = from32(a), y = from32(b);
            if (rom_call(core, fops[k].entry, a, b, 0)) return 1;
            port = bits32(k == 0 ? arm_case_fadd(x, y) : k == 1 ? arm_case_fsub(x, y)
                        : k == 2 ? arm_case_fmul(x, y) : arm_case_fdiv(x, y));
            if ((uint32_t)cpu->gprs[0] != port) {
                if (differ < 2) printf("    %s(%08x, %08x): ROM %08x / port %08x\n", fops[k].name, a, b, (uint32_t)cpu->gprs[0], port);
                ++differ;
            }
            ++cases;
        }
        printf("  soft-float %s: %u of 20000 random cases differ from IEEE\n", fops[k].name, differ);
        if (differ) return 1;
    }
    /* Conversions: exact, across the int range and past it (saturation), and NaN. */
    for (i = 0; i < 40000; ++i) {
        uint64_t a = i < sizeof(edges) / sizeof(*edges) ? edges[i] : random_double(&r, 40, 4);
        int32_t n = (int32_t)lcg(&r) >> (lcg(&r) & 31);
        uint64_t f;
        if (rom_call(core, 0x0824A1EC, (uint32_t)(a >> 32), (uint32_t)a, 0)) return 1;
        if (cpu->gprs[0] != arm_case_dfix(from64(a))) {
            fprintf(stderr, "__fixdfsi(%016llx): ROM %d / port %d\n", (unsigned long long)a, cpu->gprs[0], arm_case_dfix(from64(a)));
            return 1;
        }
        f = rom_double(core, 0x0824A170, (uint64_t)(uint32_t)n << 32, 0); /* n in r0 */
        if (f != bits64(arm_case_dfloat(n))) { fprintf(stderr, "__floatsidf(%d): ROM %016llx / port %016llx\n", n, (unsigned long long)f, (unsigned long long)bits64(arm_case_dfloat(n))); return 1; }
        if (rom_call(core, 0x0824A2B0, (uint32_t)(a >> 32), (uint32_t)a, 0)) return 1;
        if ((uint32_t)cpu->gprs[0] != bits32(arm_case_dtrunc(from64(a))) && i) {
            fprintf(stderr, "__truncdfsf2(%016llx): ROM %08x / port %08x\n", (unsigned long long)a,
                    (uint32_t)cpu->gprs[0], bits32(arm_case_dtrunc(from64(a))));
            return 1;
        }
        cases += 3;
    }
    /* (unsigned) of a double (armops.py arm_float) against Libgcc_ConvertDoubleToUint32:
     * negative values (they wrap), 2^31 .. 2^32 and past it (saturation), NaN, infinities. */
    {
        static const uint64_t uedges[] = {0x7ff8000000000000ull, 0x7ff0000000000000ull, 0xfff0000000000000ull,
            0x41e0000000000000ull, 0x41efffffffe00000ull, 0x41f0000000000000ull, 0xbff8000000000000ull,
            0xbfe0000000000000ull, 0x8000000000000000ull, 0xc1e0000000000000ull, 0xc1e0000000200000ull,
            0xc1f0000000000000ull, 0x41dfffffffc00000ull};
        unsigned negative = 0;
        for (i = 0; i < 40000; ++i) {
            uint64_t a = i < sizeof(uedges) / sizeof(*uedges) ? uedges[i] : random_double(&r, 44, 8);
            uint32_t port = arm_case_dfixu(from64(a));
            if (rom_call(core, 0x0824930C, (uint32_t)(a >> 32), (uint32_t)a, 0)) return 1;
            if ((uint32_t)cpu->gprs[0] != port) {
                fprintf(stderr, "(unsigned)(double %016llx): ROM %08x / port %08x\n", (unsigned long long)a,
                        (uint32_t)cpu->gprs[0], port);
                return 1;
            }
            negative += (int32_t)port < 0 && from64(a) < 0;
            ++cases;
        }
        if (arm_case_ffixu8(-1.5f) != 0xff || arm_case_ffixu8(300.0f) != 44) {
            fprintf(stderr, "(unsigned char)(float): -1.5 -> %u, 300 -> %u\n", arm_case_ffixu8(-1.5f), arm_case_ffixu8(300.0f));
            return 1;
        }
        printf("  (unsigned)(double): 40000 cases agree with the ROM, %u negative values that wrap\n", negative);
    }
    printf("ROM soft-float arithmetic and conversions (fp-bit against IEEE): PASS (%u cases)\n", cases);
    core->reset(core); /* the later oracles start from a reset CPU */
    return 0;
}

static int bios_memory_oracle(struct mCore *core)
{
    struct ARMCore *cpu = core->cpu;
    uint32_t random = 0x13579bdf, source[80], actual[80];
    unsigned i, variant, count, cases = 0;
    for (i = 0; i < 2048; ++i) {
        int32_t numerator, denominator, remainder;
        random = random * 1664525u + 1013904223u;
        swi(core, 8, random, 0, 0, 0);
        if ((uint32_t)cpu->gprs[0] != Sqrt(random)) return 1;
        numerator = (int32_t)random;
        random = random * 1664525u + 1013904223u;
        denominator = (int32_t)(random | 1);
        swi(core, 6, (uint32_t)numerator, (uint32_t)denominator, 0, 0);
        if (cpu->gprs[0] != hw_bios_div(numerator, denominator, &remainder) || cpu->gprs[1] != remainder) return 1;
        cases += 2;
    }
    for (i = 0; i < 80; ++i) source[i] = 0x01234567u + i * 0x01010101u;
    for (variant = 0; variant < 6; ++variant) for (count = 1; count <= 65; ++count) {
        unsigned swi_number = variant >= 4 ? 12 : 11;
        uint32_t control = count | (variant & 1 ? 0x01000000 : 0) | (variant >= 2 ? 0x04000000 : 0);
        for (i = 0; i < 80; ++i) {
            actual[i] = 0xa5a5a5a5;
            core->busWrite32(core, 0x02000000 + i * 4, source[i]);
            core->busWrite32(core, 0x02001000 + i * 4, actual[i]);
        }
        if (swi_number == 12) CpuFastSet(source, actual, control);
        else CpuSet(source, actual, control);
        /* mGBA executes copy SWIs through its replacement BIOS, so run the
         * Thumb caller through return instead of assuming immediate HLE. */
        core->busWrite16(core, 0x0203e000, (uint16_t)(0xdf00 | swi_number));
        core->busWrite16(core, 0x0203e002, 0x4770);
        if (rom_call(core, 0x0203e000, 0x02000000, 0x02001000, control)) return 1;
        for (i = 0; i < 80; ++i) if (actual[i] != core->busRead32(core, 0x02001000 + i * 4)) {
            fprintf(stderr, "BIOS copy variant %u count %u word %u differs\n", variant, count, i); fprintf(stderr, "actual %08x expected %08x source %08x\n", actual[i], core->busRead32(core, 0x02001000 + i * 4), core->busRead32(core, 0x02000000 + i * 4)); return 1;
        }
        ++cases;
    }
    for (variant = 1; variant <= 7; ++variant) for (count = 1; count <= 32; count += 3) {
        for (i = 0; i < 80; ++i) {
            actual[i] = source[i];
            core->busWrite32(core, 0x02000000 + i * 4, source[i]);
        }
        CpuFastSet(actual + 16, actual + 16 + variant, count);
        core->busWrite16(core, 0x0203e000, 0xdf0c);
        core->busWrite16(core, 0x0203e002, 0x4770);
        if (rom_call(core, 0x0203e000, 0x02000040, 0x02000040 + variant * 4, count)) return 1;
        for (i = 0; i < 80; ++i) if (actual[i] != core->busRead32(core, 0x02000000 + i * 4)) {
            fprintf(stderr, "CpuFastSet overlap %u count %u word %u differs\n", variant, count, i); return 1;
        }
        ++cases;
    }
    {
        static const struct { unsigned swi, size; uint8_t bytes[16]; } streams[] = {
            {0x13, 12, {0x28,4,0,0,1,0xc0,'A','B',0,0,0,0x60}},
            {0x13, 12, {0x24,4,0,0,1,0xc0,3,12,0,0,0,0x66}},
            {0x14, 9, {0x30,8,0,0,1,'a','b',0x83,'c'}},
            {0x16, 8, {0x81,4,0,0,250,10,2,255}},
            {0x18, 8, {0x82,4,0,0,255,255,2,0}}
        };
        for (variant = 0; variant < sizeof(streams) / sizeof(*streams); ++variant) {
            uint8_t decoded[16]; size_t written;
            for (i = 0; i < streams[variant].size; ++i) core->busWrite8(core, 0x02000000 + i, streams[variant].bytes[i]);
            if (hw_bios_decompress(streams[variant].swi, streams[variant].bytes, streams[variant].size, decoded, sizeof(decoded), &written)) return 1;
            swi(core, streams[variant].swi, 0x02000000, 0x02001000, 0, 0);
            for (i = 0; i < written; ++i) if (decoded[i] != core->busRead8(core, 0x02001000 + i)) {
                fprintf(stderr, "BIOS stream %u byte %u differs\n", variant, i); return 1;
            }
            ++cases;
        }
    }
    printf("mGBA BIOS memory/arithmetic: PASS (%u cases: Sqrt, Div, copies, Huffman, RL, delta)\n", cases);
    return 0;
}

static int wave_bank_oracle(struct mCore *core)
{
    static Hw hw;
    unsigned bank, i;
    hw_init(&hw, NULL);
    hw_write16(&hw, HW_IO_BASE + 0x84, 0x80);
    core->busWrite16(core, HW_IO_BASE + 0x84, 0x80);
    for (bank = 0; bank < 2; ++bank) {
        hw_write16(&hw, HW_IO_BASE + 0x70, (uint16_t)(bank << 6));
        core->busWrite16(core, HW_IO_BASE + 0x70, (uint16_t)(bank << 6));
        for (i = 0; i < 16; ++i) {
            uint8_t value = (uint8_t)(bank * 100 + i * 3);
            hw_write8(&hw, HW_IO_BASE + 0x90 + i, value);
            core->busWrite8(core, HW_IO_BASE + 0x90 + i, value);
        }
    }
    for (bank = 0; bank < 2; ++bank) {
        hw_write16(&hw, HW_IO_BASE + 0x70, (uint16_t)(bank << 6));
        core->busWrite16(core, HW_IO_BASE + 0x70, (uint16_t)(bank << 6));
        for (i = 0; i < 16; ++i) if (hw_read8(&hw, HW_IO_BASE + 0x90 + i) != core->busRead8(core, HW_IO_BASE + 0x90 + i)) {
            fprintf(stderr, "Wave bank %u byte %u differs\n", bank, i); return 1;
        }
    }
    puts("mGBA wave RAM: PASS (both CPU-visible banks)");
    return 0;
}

static int64_t rtc_oracle_seconds = INT64_C(1709251199);
static int64_t rtc_oracle_now(void *user) { (void)user; return rtc_oracle_seconds; }
static void rtc_oracle_sample(struct mRTCSource *source) { (void)source; }
static time_t rtc_oracle_unix(struct mRTCSource *source) { (void)source; return (time_t)rtc_oracle_seconds; }
static struct mRTCSource rtc_fixed_source = {rtc_oracle_sample, rtc_oracle_unix, NULL, NULL};

static int rtc_sdk_oracle(struct mCore *core)
{
    struct GBA *gba = core->board;
    static Hw hw;
    HwHost host = {0};
    HwRtcRecord record = {0};
    unsigned i;
    setenv("TZ", "UTC", 1); tzset();
    gba->rtcSource = &rtc_fixed_source;
    GBAHardwareInitRTC(&gba->memory.hw);
    host.unix_time = rtc_oracle_now;
    hw_init(&hw, &host); hw_bind(&hw); Rtc_Initialize();
    if (rom_call(core, 0x08248970, 0, 0, 0) || rom_call(core, 0x08248a78, 0, 0, 0)) return 1;
    if (rom_call(core, 0x08248c70, 0x02003000, 0, 0) || !Rtc_ReadDateTime(&record)) return 1;
    for (i = 0; i < 7; ++i) if (((uint8_t *)&record)[i] != core->busRead8(core, 0x02003000 + i)) {
        fprintf(stderr, "RTC SDK byte %u: original %u / port %u\n", i, core->busRead8(core, 0x02003000 + i), ((uint8_t *)&record)[i]); return 1;
    }
    if (rom_call(core, 0x08248afc, 0x02003000, 0, 0) || !Rtc_ReadStatus(&record) || record.status != core->busRead8(core, 0x02003007)) return 1;
    for (i = 0; i < 24; ++i) {
        rtc_oracle_seconds = INT64_C(1709164800) + i * 3600;
        if (rom_call(core, 0x08248c70, 0x02003000, 0, 0) || !Rtc_ReadDateTime(&record) ||
            record.hour != core->busRead8(core, 0x02003004) || hw.rtc_data[4] != gba->memory.hw.rtc.time[4]) return 1;
    }
    record.status = 7;
    core->busWrite8(core, 0x02003007, 7);
    if (rom_call(core, 0x08248bc8, 0x02003000, 0, 0) || !Rtc_WriteStatus(&record) ||
        rom_call(core, 0x08248afc, 0x02003000, 0, 0) || !Rtc_ReadStatus(&record) ||
        record.status != core->busRead8(core, 0x02003007)) return 1;
    if (rom_call(core, 0x08248988, 0, 0, 0)) return 1;
    Rtc_Protect();
    if (rom_call(core, 0x08248c70, 0x02003000, 0, 0) || ((struct ARMCore *)core->cpu)->gprs[0] != 0 || Rtc_ReadDateTime(&record)) return 1;
    Rtc_Initialize();
    if (rom_call(core, 0x08248970, 0, 0, 0) || rom_call(core, 0x082489a0, 0, 0, 0) ||
        (uint8_t)((struct ARMCore *)core->cpu)->gprs[0] != Rtc_CheckAndReset()) return 1;
    core->busWrite16(core, 0x080000c4, 1); core->busWrite16(core, 0x080000c4, 5);
    core->busWrite16(core, 0x080000c6, 7);
    if (rom_call(core, 0x08249040, 0x60, 0, 0)) return 1;
    core->busWrite16(core, 0x080000c4, 1);
    hw_write16(&hw, 0x080000c4, 1); hw_write16(&hw, 0x080000c4, 5);
    hw_write16(&hw, 0x080000c6, 7); Rtc_WriteCommandByte(0x60); hw_write16(&hw, 0x080000c4, 1);
    if (rom_call(core, 0x08248afc, 0x02003000, 0, 0) || !Rtc_ReadStatus(&record)) return 1;
    if (record.status != 0 || core->busRead8(core, 0x02003007) != 0) return 1;
    if (rom_call(core, 0x082489a0, 0, 0, 0) ||
        (uint8_t)((struct ARMCore *)core->cpu)->gprs[0] != 0x11 || Rtc_CheckAndReset() != 0x11) return 1;
    hw_bind(NULL);
    puts("Original RTC SDK: PASS (24 UTC hours, date/status reads, status write, protection, reset/probe recovery)");
    return 0;
}

static int bios_layout_oracle(struct mCore *core)
{
    struct ObjWire { struct ObjAffineSrcData transform; uint16_t reserved; } source[4];
    static const unsigned strides[] = {2,8,32};
    static const uint32_t offsets[] = {0,3,0x80000003};
    uint8_t actual[520];
    unsigned i, j, stride, source_bits, dest_bits, offset, cases = 0;
    _Static_assert(sizeof(struct ObjWire) == 8, "BIOS object affine wire stride");
    for (i = 0; i < 4; ++i) {
        source[i].transform.xScale = (int16_t)(256 + i * 64);
        source[i].transform.yScale = (int16_t)(512 - i * 32);
        source[i].transform.rotation = (uint16_t)(i << 14);
        source[i].reserved = 0x1234;
    }
    for (i = 0; i < sizeof(source); ++i) core->busWrite8(core, 0x02000000 + i, ((uint8_t *)source)[i]);
    for (stride = 0; stride < 3; ++stride) {
        for (i = 0; i < sizeof(actual); ++i) { actual[i] = 0xa5; core->busWrite8(core, 0x02001000 + i, 0xa5); }
        ObjAffineSet(&source[0].transform, actual + 6, 4, (int32_t)strides[stride]);
        swi(core, 15, 0x02000000, 0x02001006, 4, strides[stride]);
        for (i = 0; i < sizeof(actual); ++i) if (actual[i] != core->busRead8(core, 0x02001000 + i)) {
            fprintf(stderr, "Object affine stride %u byte %u differs\n", strides[stride], i); return 1;
        }
        ++cases;
    }
    for (source_bits = 1; source_bits <= 8; source_bits *= 2)
    for (dest_bits = source_bits; dest_bits <= 32; dest_bits *= 2)
    for (offset = 0; offset < 3; ++offset) {
        uint8_t input[] = {0,1,2,3,0xa5,0x80,0xff,0x11};
        uint8_t info[8] = {8,0,(uint8_t)source_bits,(uint8_t)dest_bits,0,0,0,0};
        uintptr_t registers[] = {(uintptr_t)input, (uintptr_t)actual, (uintptr_t)info, 0};
        for (j = 0; j < 4; ++j) info[4 + j] = (uint8_t)(offsets[offset] >> (j * 8));
        for (i = 0; i < 8; ++i) {
            core->busWrite8(core, 0x02000000 + i, input[i]);
            core->busWrite8(core, 0x02000400 + i, info[i]);
        }
        for (i = 0; i < sizeof(actual); ++i) { actual[i] = 0xa5; core->busWrite8(core, 0x02001000 + i, 0xa5); }
        if (hw_bios_call(16, registers)) return 1;
        core->busWrite16(core, 0x0203e000, 0xdf10); core->busWrite16(core, 0x0203e002, 0x4770);
        if (rom_call(core, 0x0203e000, 0x02000000, 0x02001000, 0x02000400)) return 1;
        for (i = 0; i < sizeof(actual); ++i) if (actual[i] != core->busRead8(core, 0x02001000 + i)) {
            fprintf(stderr, "BitUnPack %u to %u offset %08x byte %u differs\n", source_bits, dest_bits, offsets[offset], i); return 1;
        }
        ++cases;
    }
    printf("mGBA BIOS layouts: PASS (%u object-affine/BitUnPack cases, full buffers)\n", cases);
    return 0;
}

static uint8_t dma_oracle_ram[0x20000];
static uint8_t *dma_oracle_map(void *user, uint32_t address, size_t size)
{
    (void)user;
    if (address < 0x02000000 || address - 0x02000000 > sizeof(dma_oracle_ram) ||
        size > sizeof(dma_oracle_ram) - (address - 0x02000000)) return NULL;
    return dma_oracle_ram + (address - 0x02000000);
}

static int dma_oracle(struct mCore *core)
{
    static const unsigned counts[] = {3,17,33};
    static Hw hw;
    HwHost host = {0};
    unsigned channel, width, source_mode, dest_mode, repeat, n, i, cases = 0;
    host.map = dma_oracle_map;
    hw_init(&hw, &host);
    for (channel = 0; channel < 4; ++channel) core->busWrite16(core, HW_IO_BASE + 0xba + channel * 12, 0);
    for (channel = 0; channel < 4; ++channel) for (width = 2; width <= 4; width += 2)
    for (source_mode = 0; source_mode < 3; ++source_mode) for (dest_mode = 0; dest_mode < 4; ++dest_mode)
    for (repeat = 0; repeat < 2; ++repeat) for (n = 0; n < 3; ++n) {
        uint32_t reg = HW_IO_BASE + 0xb0 + channel * 12;
        uint32_t control = 0xc000 | (width == 4 ? 0x400 : 0) | source_mode << 7 | dest_mode << 5 | repeat << 9;
        unsigned guard;
        for (i = 0; i < 0x400; ++i) {
            dma_oracle_ram[i] = (uint8_t)(i * 37);
            dma_oracle_ram[0x10000 + i] = 0xa5;
            core->busWrite8(core, 0x02000000 + i, dma_oracle_ram[i]);
            core->busWrite8(core, 0x02010000 + i, 0xa5);
        }
        core->busWrite16(core, HW_IO_BASE + 0x202, 0xffff);
        hw_write16(&hw, HW_IO_BASE + 0x202, 0xffff);
        core->busWrite32(core, reg, 0x02000200);
        core->busWrite32(core, reg + 4, 0x02010200);
        hw_write32(&hw, reg, 0x02000200);
        hw_write32(&hw, reg + 4, 0x02010200);
        core->busWrite32(core, reg + 8, control << 16 | counts[n]);
        hw_write32(&hw, reg + 8, control << 16 | counts[n]);
        for (guard = 0; guard < 10000 && (core->busRead16(core, reg + 10) & 0x8000); ++guard) core->step(core);
        if (guard == 10000 || hw_read16(&hw, reg + 10) & 0x8000) {
            fprintf(stderr, "DMA %u did not finish\n", channel); return 1;
        }
        for (i = 0; i < 0x400; ++i) if (dma_oracle_ram[0x10000 + i] != core->busRead8(core, 0x02010000 + i)) {
            fprintf(stderr, "DMA channel %u width %u source %u dest %u repeat %u count %u byte %u differs\n",
                    channel, width, source_mode, dest_mode, repeat, counts[n], i); return 1;
        }
        if ((hw_read16(&hw, HW_IO_BASE + 0x202) & (0x100 << channel)) !=
            (core->busRead16(core, HW_IO_BASE + 0x202) & (0x100 << channel))) return 1;
        ++cases;
    }
    printf("mGBA DMA: PASS (%u immediate transfer cases, destination bytes and completion IRQ)\n", cases);
    return 0;
}

static uint8_t solar_oracle_threshold;
static void solar_oracle_sample(struct GBALuminanceSource *source) { (void)source; }
static uint8_t solar_oracle_read(struct GBALuminanceSource *source) { (void)source; return solar_oracle_threshold; }
static struct GBALuminanceSource solar_fixed_source = {solar_oracle_sample, solar_oracle_read};

static int solar_pin_matches(struct mCore *core, Hw *hw, uint16_t pins)
{
    unsigned original, portable;
    core->busWrite16(core, 0x080000c4, pins);
    hw_write16(hw, 0x080000c4, pins);
    original = core->busRead16(core, 0x080000c4) & 8;
    portable = hw_read16(hw, 0x080000c4) & 8;
    if (original == portable) return 1;
    fprintf(stderr, "Solar pins %u: mGBA %u / port %u\n", pins, original, portable);
    return 0;
}

static int solar_oracle(struct mCore *core)
{
    static const uint8_t thresholds[] = {0,1,20,80,180,232,255};
    static const struct { uint8_t threshold; uint8_t pins[3]; } sequences[] = {
        {1, {2, 5, 1}}, /* Leave RTC select with the first solar rising edge. */
        {2, {3, 4, 1}}, /* Leave RTC select without another solar rising edge. */
    };
    struct GBA *gba = core->board;
    static Hw hw;
    unsigned setting, pulse, edge, cases = 0;
    hw_init(&hw, NULL);
    GBAHardwareInitLight(&gba->memory.hw);
    gba->luminanceSource = &solar_fixed_source;
    core->busWrite16(core, 0x080000c8, 1); hw_write16(&hw, 0x080000c8, 1);
    core->busWrite16(core, 0x080000c6, 7); hw_write16(&hw, 0x080000c6, 7);
    for (setting = 0; setting < sizeof(thresholds); ++setting) {
        solar_oracle_threshold = thresholds[setting];
        hw_set_solar(&hw, thresholds[setting]);
        for (edge = 2; edge <= 3; ++edge) {
            if (!solar_pin_matches(core, &hw, (uint16_t)edge)) {
                fprintf(stderr, "Solar threshold %u during reset\n", thresholds[setting]);
                return 1;
            }
            ++cases;
        }
        core->busWrite16(core, 0x080000c4, 2); hw_write16(&hw, 0x080000c4, 2);
        for (pulse = 0; pulse < 260; ++pulse) for (edge = 0; edge < 2; ++edge) {
            if (!solar_pin_matches(core, &hw, (uint16_t)edge)) {
                fprintf(stderr, "Solar threshold %u pulse %u\n", thresholds[setting], pulse);
                return 1;
            }
            ++cases;
        }
    }
    for (setting = 0; setting < sizeof(sequences) / sizeof(*sequences); ++setting) {
        solar_oracle_threshold = sequences[setting].threshold;
        hw_set_solar(&hw, solar_oracle_threshold);
        for (edge = 0; edge < sizeof(sequences[setting].pins); ++edge) {
            if (!solar_pin_matches(core, &hw, sequences[setting].pins[edge])) {
                fprintf(stderr, "Solar select sequence %u write %u\n", setting, edge);
                return 1;
            }
            ++cases;
        }
    }
    /* The twelve-bit pulse counter returns to zero on the 4096th edge. */
    solar_oracle_threshold = 1;
    hw_set_solar(&hw, solar_oracle_threshold);
    core->busWrite16(core, 0x080000c4, 2); hw_write16(&hw, 0x080000c4, 2);
    for (pulse = 0; pulse <= 4096; ++pulse) for (edge = 0; edge < 2; ++edge) {
        if (!solar_pin_matches(core, &hw, (uint16_t)edge)) {
            fprintf(stderr, "Solar counter pulse %u\n", pulse);
            return 1;
        }
        ++cases;
    }
    printf("mGBA solar GPIO: PASS (%u comparisons including RTC chip select and counter wrap)\n", cases);
    return 0;
}

static int display_compare_oracle(struct mCore *core)
{
    static Hw hw;
    unsigned line = core->busRead16(core, HW_IO_BASE + 6);
    uint16_t mismatch = (uint16_t)(((line + 1) % 228) << 8 | 0x20);
    uint16_t match = (uint16_t)(line << 8 | 0x20);
    unsigned original_flag = core->busRead16(core, HW_IO_BASE + 4) & 4;
    hw_init(&hw, NULL); hw_scanline_start(&hw, line);
    {
        uint16_t values[] = {mismatch, match, (uint16_t)(match | 7), (uint16_t)(mismatch | 7), match};
        unsigned i;
        core->busWrite16(core, HW_IO_BASE + 0x202, 0xffff); hw_write16(&hw, HW_IO_BASE + 0x202, 0xffff);
        for (i = 0; i < sizeof(values) / sizeof(*values); ++i) {
            core->busWrite16(core, HW_IO_BASE + 4, values[i]); hw_write16(&hw, HW_IO_BASE + 4, values[i]);
            if ((core->busRead16(core, HW_IO_BASE + 4) & 4) != original_flag ||
                (core->busRead16(core, HW_IO_BASE + 4) & 4) != (hw_read16(&hw, HW_IO_BASE + 4) & 4) ||
                (core->busRead16(core, HW_IO_BASE + 0x202) & 4) != (hw_read16(&hw, HW_IO_BASE + 0x202) & 4)) {
                fprintf(stderr, "VCOUNT compare write %u differs\n", i); return 1;
            }
        }
    }
    puts("mGBA display compare: PASS (deferred match flags, no write-triggered IRQ)");
    return 0;
}

int main(int argc, char **argv)
{
    struct mCore *core;
    struct ARMCore *cpu;
    FILE *rom_file;
    uint8_t *rom, decoded[65536];
    long rom_size;
    unsigned tests = 0, assets = 0;
    int x, y;
    if (argc != 2) { fprintf(stderr, "usage: hw-mgba ROM\n"); return 2; }
    mLogSetDefaultLogger(&logger);
    core = mCoreFind(argv[1]);
    if (!core || !core->init(core)) return 2;
    mCoreInitConfig(core, NULL);
    if (!mCoreLoadFile(core, argv[1])) return 2;
    core->reset(core); cpu = core->cpu;
    for (x = -32768; x <= 32767; x += 17) {
        swi(core, 9, (uint32_t)x, 0, 0, 0);
        if ((int16_t)cpu->gprs[0] != ArcTan((int16_t)x)) {
            fprintf(stderr, "ArcTan(%d): mGBA %d / port %d\n", x, (int16_t)cpu->gprs[0], ArcTan((int16_t)x)); return 1;
        }
        ++tests;
    }
    for (x = -32768; x <= 32767; x += 997) for (y = -32768; y <= 32767; y += 991) {
        swi(core, 10, (uint32_t)x, (uint32_t)y, 0, 0);
        if ((uint16_t)cpu->gprs[0] != ArcTan2((int16_t)x, (int16_t)y)) {
            fprintf(stderr, "ArcTan2(%d,%d): mGBA %u / port %u\n", x, y, (uint16_t)cpu->gprs[0], ArcTan2((int16_t)x, (int16_t)y)); return 1;
        }
        ++tests;
    }
    /* The BIOS splits the octants with >= in some quadrants and > in others, so the
     * diagonals and small vectors (game direction math) need their own cases. */
    for (x = -300; x <= 300; ++x) for (y = -300; y <= 300; y += (x == y || x == -y) ? 1 : 7) {
        swi(core, 10, (uint32_t)x, (uint32_t)y, 0, 0);
        if ((uint16_t)cpu->gprs[0] != ArcTan2((int16_t)x, (int16_t)y)) {
            fprintf(stderr, "ArcTan2(%d,%d): mGBA %u / port %u\n", x, y, (uint16_t)cpu->gprs[0], ArcTan2((int16_t)x, (int16_t)y)); return 1;
        }
        ++tests;
    }
    for (x = -32768; x <= 32767; x += 13) {
        int pairs[4][2] = {{x, x}, {x, -x}, {-x, x}, {x, x == -32768 ? 32767 : -x}};
        int k;
        for (k = 0; k < 4; ++k) {
            int16_t px = (int16_t)pairs[k][0], py = (int16_t)pairs[k][1];
            swi(core, 10, (uint32_t)(int32_t)px, (uint32_t)(int32_t)py, 0, 0);
            if ((uint16_t)cpu->gprs[0] != ArcTan2(px, py)) {
                fprintf(stderr, "ArcTan2(%d,%d): mGBA %u / port %u\n", px, py, (uint16_t)cpu->gprs[0], ArcTan2(px, py)); return 1;
            }
            ++tests;
        }
    }
    for (x = 0; x < 256; ++x) {
        struct BgAffineSrcData src = {10000, -20000, -50, 70, 311, -529, (uint16_t)(x << 8)};
        struct BgAffineDstData dest;
        const uint8_t *bytes = (const uint8_t *)&src;
        unsigned j;
        for (j = 0; j < sizeof(src); ++j) core->busWrite8(core, 0x02000000 + j, bytes[j]);
        swi(core, 14, 0x02000000, 0x02000100, 1, 0);
        BgAffineSet(&src, &dest, 1);
        /* mGBA's HLE affine coefficients round differently from BIOS integer
         * shifts for negative products. Allow one coefficient unit, and the
         * propagated reference-coordinate error. Cardinal cases are exact in
         * the portable suite. */
        bytes = (const uint8_t *)&dest;
        for (j = 0; j < 4; ++j) {
            int a = (int16_t)core->busRead16(core, 0x02000100 + j * 2);
            int b = (int16_t)(bytes[j * 2] | bytes[j * 2 + 1] << 8);
            if (abs(a - b) > 1) { fprintf(stderr, "Affine coefficient angle %d differs: %d / %d\n", x, a, b); return 1; }
        }
        for (j = 0; j < 2; ++j) {
            int32_t a = (int32_t)core->busRead32(core, 0x02000108 + j * 4);
            int32_t b = j ? dest.dy : dest.dx;
            if (abs(a - b) > 120) { fprintf(stderr, "Affine reference angle %d differs: %d / %d\n", x, a, b); return 1; }
        }
        ++tests;
    }
    if (wave_bank_oracle(core)) return 1;
    if (arm_arith_oracle(core)) return 1;
    if (soft_float_oracle(core)) return 1;
    if (bios_memory_oracle(core)) return 1;
    if (bios_layout_oracle(core)) return 1;
    if (mixer_oracle(core)) return 1;
    if (mixer_state_oracle(core)) return 1;
    if (mixer_reverb_oracle(core)) return 1;
    if (eeprom_oracle(core)) return 1;
    if (rtc_sdk_oracle(core)) return 1;
    if (dma_oracle(core)) return 1;
    if (solar_oracle(core)) return 1;
    if (display_compare_oracle(core)) return 1;
    rom_file = fopen(argv[1], "rb");
    if (!rom_file || fseek(rom_file, 0, SEEK_END)) return 2;
    rom_size = ftell(rom_file); rewind(rom_file);
    if (rom_size <= 0) return 2;
    rom = malloc((size_t)rom_size);
    if (!rom || fread(rom, 1, (size_t)rom_size, rom_file) != (size_t)rom_size) return 2;
    fclose(rom_file);
    for (size_t off = 0; off + 8 < (size_t)rom_size && assets < 128; off += 4) {
        size_t size, written;
        if (rom[off] != 0x10) continue;
        size = (size_t)rom[off + 1] | (size_t)rom[off + 2] << 8 | (size_t)rom[off + 3] << 16;
        if (size < 32 || size > sizeof(decoded) || (size & 3)) continue;
        if (hw_bios_decompress(0x11, rom + off, (size_t)rom_size - off, decoded, sizeof(decoded), &written)) continue;
        swi(core, 0x11, 0x08000000 + (uint32_t)off, 0x02000000, 0, 0);
        for (size_t j = 0; j < size; ++j) if (decoded[j] != core->busRead8(core, 0x02000000 + (uint32_t)j)) {
            fprintf(stderr, "LZ77 at %08X byte %zu differs\n", 0x08000000 + (unsigned)off, j); return 1;
        }
        ++assets;
    }
    free(rom); core->deinit(core);
    if (!assets) { fprintf(stderr, "No compressed assets tested\n"); return 1; }
    printf("mGBA oracle: PASS (%u arithmetic/affine cases, %u runtime ROM LZ77 candidates)\n", tests, assets);
    return 0;
}
