/* Wild-access scan runtime (port/build_game.py --wild-scan; port/core/align.py
 * inserts a call before every load and store of game code through a pointer
 * that is not a local). Records, per access site, the accesses whose address is
 * in the BIOS, outside every mapped GBA region, or misaligned: the places where
 * the original reads or writes what only the hardware defines (open bus,
 * mirrors, dropped stores). tools/portcov/diagnostics/wild_scan.mjs reads the
 * table after a replay. Never linked into the ordinary build. */
#include <stdint.h>
#include "platform.h"

#define WILD_MAX_SITES 200000u
enum {
    WILD_BIOS = 1 << 0,         /* 00000000-00003FFF: BIOS open bus, stores dropped */
    WILD_LOW = 1 << 1,          /* 00004000-01FFFFFF outside the live wasm stack and data */
    WILD_EWRAM_MIRROR = 1 << 2, /* 02040000-02FFFFFF */
    WILD_IWRAM_MIRROR = 1 << 3, /* 03008000-03FFFFFF */
    WILD_IO = 1 << 4,           /* 04000400-04FFFFFF */
    WILD_VIDEO_MIRROR = 1 << 5, /* palette, VRAM and OAM past their size */
    WILD_ROM_OPEN_BUS = 1 << 6, /* past the cartridge in 08000000-09FFFFFF */
    WILD_ROM_MIRROR = 1 << 7,   /* 0A000000-0DFFFFFF (wait-state mirrors) */
    WILD_SRAM = 1 << 8,         /* 0E000000-0FFFFFFF (no SRAM on this cartridge) */
    WILD_HIGH = 1 << 9,         /* 10000000-FFFFFFFF */
    WILD_MISALIGNED = 1 << 10,
};

struct WildSite { uint32_t count, first_frame, first_address, last_address, classes; };
static struct WildSite sites[WILD_MAX_SITES];
static uint32_t hits;
extern unsigned char __heap_base;
uint32_t port_frame_count(void);

struct WildSite *port_wild_sites(void) { return sites; }
uint32_t port_wild_hits(void) { return hits; }

static uint32_t classify(uint32_t a, uintptr_t sp)
{
    if (a < 0x4000u) return WILD_BIOS;
    if (a < 0x02000000u) return a >= sp && a < (uint32_t)(uintptr_t)&__heap_base ? 0 : WILD_LOW;
    if (a < 0x03000000u) return a < 0x02040000u ? 0 : WILD_EWRAM_MIRROR;
    if (a < 0x04000000u) return a < 0x03008000u ? 0 : WILD_IWRAM_MIRROR;
    if (a < 0x05000000u) return a < 0x04000400u ? 0 : WILD_IO;
    if (a < 0x06000000u) return a < 0x05000400u ? 0 : WILD_VIDEO_MIRROR;
    if (a < 0x07000000u) return a < 0x06018000u ? 0 : WILD_VIDEO_MIRROR;
    if (a < 0x08000000u) return a < 0x07000400u ? 0 : WILD_VIDEO_MIRROR;
    if (a < 0x0A000000u) return a - 0x08000000u < port_rom_size() ? 0 : WILD_ROM_OPEN_BUS;
    if (a < 0x0E000000u) return WILD_ROM_MIRROR;
    if (a < 0x10000000u) return WILD_SRAM;
    return WILD_HIGH;
}

/* site: index into build/port/game-wild/wild_sites.json; bits 28-29: log2 of the width. */
void port_wild_access(const void *p, uint32_t site)
{
    volatile unsigned char frame; /* its address is this call's stack pointer */
    uint32_t a = (uint32_t)(uintptr_t)p, width = 1u << (site >> 28 & 3), index = site & 0x0FFFFFFFu;
    uint32_t classes = classify(a, (uintptr_t)&frame);
    struct WildSite *s;
    if (a & (width - 1)) classes |= WILD_MISALIGNED;
    if (!classes || index >= WILD_MAX_SITES) return;
    s = &sites[index];
    if (!s->count++) {
        s->first_frame = port_frame_count();
        s->first_address = a;
    }
    s->last_address = a;
    s->classes |= classes;
    hits++;
}
