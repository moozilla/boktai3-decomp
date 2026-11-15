#ifndef GUARD_GLOBAL_H
#define GUARD_GLOBAL_H

#include "gba/types.h"
#include "gba/defines.h"
#include "gba/macro.h"

/* Not-yet-decompiled functions inside a C unit: the generated asm for NAME is
 * assembled in place (build/asm/nonmatching/NAME.s). */
#define INCLUDE_ASM(DIR, NAME) asm(".include \"build/asm/nonmatching/" #NAME ".s\"")
asm(".include \"asm/macros.inc\"");

/* Fixed RAM addresses as integer constants, for code that agbcc must see as a
 * literal (a constant address is loaded by reload, which changes register
 * choice; see docs/REGALLOC.md). Each names its symbol in a trailing comment;
 * tools/check_ram_literals.py verifies the address against the link map on
 * every build, so these cannot drift from the symbols. */
/* An empty statement macro: the shape a debug check compiled out of a release
 * build takes. Its empty loop still splits the code around it, which some
 * functions need to match. Like a bare empty do/while(0), it counts as a
 * barrier (docs/WORKER.md). The original name is unknown (confidence=low). */
#define DEBUG_NOP()                                                                                \
    do {                                                                                           \
    } while (0)
#define RANDOM_TABLE_ADDR 0x0203B400 /* gRandomTable */

/* libagbsyscall (the same values as gba/syscall.h, which global.h doesn't include) */
#define CPU_SET_SRC_FIXED 0x01000000
#define CPU_SET_16BIT     0x00000000
#define CPU_SET_32BIT     0x04000000
void CpuSet(const void *src, void *dest, u32 control);
void CpuFastSet(const void *src, void *dest, u32 control);

/* Zero the 8 bytes at dest with the SDK's CpuFill32 (32-bit CpuSet from a fixed
 * zero source). As an inline function it evaluates dest before the zero is
 * stored, which sets the stack order and registers of 128 call sites; the bare
 * macro doesn't. The original name is unknown (confidence=low). */
static inline void ZeroFill8(void *dest)
{
    CpuFill32(0, dest, 8);
}

#endif
