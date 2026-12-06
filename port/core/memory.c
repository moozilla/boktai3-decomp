#include "platform.h"
#if !defined(__wasm__)
#include <sys/mman.h>
#include <unistd.h>
#endif

struct Region { uint32_t address, size; };
static const struct Region regions[] = {
    {PORT_EWRAM_BASE, PORT_EWRAM_SIZE}, {PORT_IWRAM_BASE, PORT_IWRAM_SIZE},
    {PORT_IO_BASE, PORT_IO_SIZE}, {PORT_PALETTE_BASE, PORT_PALETTE_SIZE},
    {PORT_VRAM_BASE, PORT_VRAM_SIZE}, {PORT_OAM_BASE, PORT_OAM_SIZE},
    {PORT_ROM_BASE, PORT_ROM_CAPACITY}
};
static int initialized;
static size_t rom_length;
#if !defined(__wasm__)
static size_t mapped_sizes[sizeof(regions) / sizeof(regions[0])];
#endif

void *port_memory_pointer(uint32_t address, size_t length)
{
    unsigned i;
    if (!initialized) return NULL;
    for (i = 0; i < sizeof(regions) / sizeof(regions[0]); ++i) {
        if (address >= regions[i].address &&
            address - regions[i].address <= regions[i].size &&
            length <= regions[i].size - (address - regions[i].address))
            return (void *)(uintptr_t)address;
    }
    return NULL;
}

int port_memory_init(void)
{
    if (initialized) return 0;
#if defined(__wasm__)
    if ((uint64_t)__builtin_wasm_memory_size(0) * 65536 < PORT_MEMORY_END)
        return -1;
#else
    unsigned i;
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    for (i = 0; i < sizeof(regions) / sizeof(regions[0]); ++i) {
        size_t length = (regions[i].size + page - 1) & ~(page - 1);
        void *wanted = (void *)(uintptr_t)regions[i].address;
        /* A hint + exact-address check avoids MAP_FIXED clobbering the host. */
        void *p = mmap(wanted, length, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANON, -1, 0);
        if (p == MAP_FAILED || p != wanted) {
            if (p != MAP_FAILED) munmap(p, length);
            while (i) { --i; munmap((void *)(uintptr_t)regions[i].address, mapped_sizes[i]); }
            return -1;
        }
        mapped_sizes[i] = length;
    }
#endif
    initialized = 1;
    rom_length = 0;
    port_memory_reset();
    return 0;
}

void port_memory_destroy(void)
{
#if !defined(__wasm__)
    unsigned i;
    if (initialized)
        for (i = 0; i < sizeof(regions) / sizeof(regions[0]); ++i)
            munmap((void *)(uintptr_t)regions[i].address, mapped_sizes[i]);
#endif
    initialized = 0;
    rom_length = 0;
}

void port_memory_reset(void)
{
    unsigned i;
    if (!initialized) return;
    for (i = 0; i + 1 < sizeof(regions) / sizeof(regions[0]); ++i) {
        uint8_t *p = (uint8_t *)(uintptr_t)regions[i].address;
        size_t n;
        for (n = 0; n < regions[i].size; ++n) p[n] = 0;
    }
    *(uint16_t *)(uintptr_t)(PORT_IO_BASE + 0x130) = 0x03ff;
}

int port_load_rom(const void *bytes, size_t length)
{
    size_t i;
    uint8_t *dest;
    const uint8_t *src = bytes;
    if (!bytes || length < 0xc0 || length > PORT_ROM_CAPACITY || !initialized) return -1;
    dest = (uint8_t *)(uintptr_t)PORT_ROM_BASE;
    /* memmove semantics allow a browser to stage bytes in the ROM region. */
    if ((uintptr_t)dest > (uintptr_t)src && (uintptr_t)dest - (uintptr_t)src < length)
        for (i = length; i; --i) dest[i - 1] = src[i - 1];
    else
        for (i = 0; i < length; ++i) dest[i] = src[i];
    /* Past the cartridge the GamePak bus returns its own address lines: the
     * halfword at A reads (A >> 1) & FFFF (mGBA, GBATEK "GamePak open bus").
     * The original reads there through wild pointers; Script_ExecuteBlock then
     * spins forever on the byte DD, as the hardware does. */
    for (i = length & ~(size_t)1; i < PORT_ROM_CAPACITY; i += 2) {
        uint32_t bus = (uint32_t)((PORT_ROM_BASE + i) >> 1);
        if (i >= length) dest[i] = (uint8_t)bus;
        dest[i + 1] = (uint8_t)(bus >> 8);
    }
    rom_length = length;
    return 0;
}

size_t port_rom_size(void) { return rom_length; }

/* GBA BIOS open bus. Outside the BIOS a load from 00000000-00003FFF returns the
 * last opcode the CPU fetched from the BIOS, at byte (address & 3) of that word:
 * E25EF004 while an interrupt handler runs (the BIOS dispatcher jumped out of
 * its `ldr pc` with `subs pc, lr, #4` prefetched), E55EC002 once the interrupt
 * has returned through it, E3A02004 after a system call. mGBA models the same
 * latch (src/gba/memory.c biosPrefetch, its HLE BIOS's .word E55EC002 and
 * E3A02004 after the IRQ and SWI exits); the values were measured through NULL
 * on the ROM (notes/port-differences-2_2026-12-06.md, -3_). The original reads
 * through null and short wild pointers in rare paths (a route id past the
 * room's table, a NULL gSTWIStatus), so the port keeps the whole 16 KiB region
 * filled with the current latch word, rewritten when the latch changes. Stores
 * there are dropped by the GBA; on the port one survives until the next
 * change. The port's wasm stack starts at address 0 (--stack-first) and never
 * grows down into this region. */
static uint32_t bios_latch;
static unsigned long bios_latch_changes;
#if defined(__wasm__)
static uint32_t *volatile bios_region; /* address 0, hidden from the optimizer */
#endif

void port_bios_open_bus(uint32_t word)
{
#if defined(__wasm__)
    uint32_t *region = bios_region;
    unsigned i;
    if (word == bios_latch || !initialized) return;
    bios_latch = word;
    ++bios_latch_changes;
    for (i = 0; i < PORT_BIOS_SIZE / 4; ++i) region[i] = word;
#else
    bios_latch = word;
    ++bios_latch_changes;
#endif
}

uint32_t port_bios_latch(void) { return bios_latch; }
unsigned long port_bios_latch_changes(void) { return bios_latch_changes; }
