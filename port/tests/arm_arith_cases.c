/* C operators as game code writes them, built through port/core/armops.py the way
 * port/build_game.py builds game units (clang -disable-llvm-passes, the pass, -O2).
 * port/tests/hw_mgba.c compares each with the instruction or ROM routine agbcc
 * emitted for it: Thumb LSL/LSR/ASR by register, __divsi3, __modsi3, __udivsi3,
 * __umodsi3. */
#include <stdint.h>

int32_t arm_case_lsl(int32_t value, int32_t count) { return value << count; }
uint32_t arm_case_lsr(uint32_t value, int32_t count) { return value >> count; }
int32_t arm_case_asr(int32_t value, int32_t count) { return value >> count; }
/* The decaying-velocity form: a constant shifted by a computed count. */
int32_t arm_case_const_asr(uint8_t counter) { return 20 >> (counter >> 1); }
int32_t arm_case_sdiv(int32_t a, int32_t b) { return a / b; }
int32_t arm_case_srem(int32_t a, int32_t b) { return a % b; }
uint32_t arm_case_udiv(uint32_t a, uint32_t b) { return a / b; }
uint32_t arm_case_urem(uint32_t a, uint32_t b) { return a % b; }
