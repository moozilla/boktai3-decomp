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
/* Signed overflow wraps (-fwrapv), as MUL, ADD and NEG do. */
int32_t arm_case_mul(int32_t a, int32_t b) { return a * b; }
int32_t arm_case_add(int32_t a, int32_t b) { return a + b; }
int32_t arm_case_neg(int32_t a, int32_t b) { (void)a; return -b; }

/* Soft-float on the ROM (the fp-bit routines __adddf3 ... at 082499E4..), the host's IEEE
 * arithmetic in the port. */
double arm_case_dadd(double a, double b) { return a + b; }
double arm_case_dsub(double a, double b) { return a - b; }
double arm_case_dmul(double a, double b) { return a * b; }
double arm_case_ddiv(double a, double b) { return a / b; }
float arm_case_fadd(float a, float b) { return a + b; }
float arm_case_fsub(float a, float b) { return a - b; }
float arm_case_fmul(float a, float b) { return a * b; }
float arm_case_fdiv(float a, float b) { return a / b; }
int32_t arm_case_dfix(double a) { return (int32_t)a; }
double arm_case_dfloat(int32_t a) { return a; }
float arm_case_dtrunc(double a) { return (float)a; }
/* (unsigned) of a double: the ROM's Libgcc_ConvertDoubleToUint32 (0824930C); a negative
 * value wraps. (unsigned char) of a float goes through the signed conversion. */
uint32_t arm_case_dfixu(double a) { return (uint32_t)a; }
uint8_t arm_case_ffixu8(float a) { return (uint8_t)a; }
