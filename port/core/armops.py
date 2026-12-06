"""ARM7 integer semantics for game IR (port/build_game.py, stage 2).

agbcc compiles every C shift by a variable count to a Thumb register shift (LSL, LSR,
ASR Rd, Rs), and every C division or remainder to a call to the ROM's own libgcc
routine (__divsi3 08249274, __modsi3 08249350, __udivsi3 08249420, __umodsi3
08249498). Neither behaves like the host instruction clang picks:

* A register shift uses the low byte of Rs. A count of 32 to 255 gives 0 for LSL and
  LSR and the sign fill for ASR; a negative count is its low byte (-1 is 255). LLVM's
  shl/lshr/ashr by the bit width or more is poison, and wasm masks the count to five
  bits (20 >> 32 is 20: ActorController_UpdateDecayingVelocity,
  notes/port-differences-4_2026-12-06.md).
* The libgcc routines return 0 for a zero divisor (Ldiv0: bl __div0, movs r0, #0), for
  the quotient and the remainder, signed and unsigned; INT_MIN / -1 is INT_MIN and
  INT_MIN % -1 is 0. wasm traps on all of these.

Each such instruction with a non-constant count or divisor is rewritten into the ARM
result with selects (no calls, no branches). InstCombine drops the guard where it can
prove the count or divisor range. 64-bit shifts (only libgcc_dp.c's two bounded
fraction shifts) get the same treatment with 64 for 32: the ROM's __lshrdi3 differs
only for negative counts, which neither site can produce.

Float to unsigned conversions (`arm_float`): agbcc calls the ROM's
Libgcc_ConvertDoubleToUint32 (0824930C, libgcc2's __fixunsdfsi) for `(unsigned)` of a
double: x >= 2^31 ? __fixdfsi(x - 2^31) + 2^31 : __fixdfsi(x), with __fixdfsi saturating
(and 0 for NaN). A negative value therefore wraps (-1.5 gives 0xFFFFFFFF), where LLVM's
fptoui is poison and wasm's trunc_sat_u gives 0. Each fptoui becomes that expansion
with llvm.fptosi.sat; a float or a narrower result goes through the same signed
conversion (gcc fixes to int when the unsigned type is narrower than int).

port/tests/arm_arith_cases.c runs through this pass and is compared with the ARM
instructions and the ROM's routines by the mGBA oracle (port/tests/hw_mgba.c).
"""
import re

NAME = r'%[-\w.$"]+'
SHIFT = re.compile(r'^(\s+)(' + NAME + r') = (shl|lshr|ashr)((?: nuw| nsw| exact)*) (i32|i64) ([^,]+), (' + NAME + r')(,.*)?$')
DIVIDE = re.compile(r'^(\s+)(' + NAME + r') = (sdiv|udiv|srem|urem)((?: exact)*) (i32) ([^,]+), (' + NAME + r')(,.*)?$')
# What the ROM's libgcc routine returns for a zero divisor (measured, hw_mgba.c).
ZERO_DIVISOR = {'sdiv': '0', 'udiv': '0', 'srem': '0', 'urem': '0'}


def shift(indent, dest, op, ty, value, count, rest, n):
    bits = 32 if ty == 'i32' else 64
    p = f'%arm.sh.{n}'
    # Thumb register shifts use Rs[7:0]; the 64-bit libgcc helpers take the count as an int.
    out = [f'{indent}{p}.c = and {ty} {count}, 255' if bits == 32 else f'{indent}{p}.c = and {ty} {count}, 4294967295',
           f'{indent}{p}.in = icmp ult {ty} {p}.c, {bits}']
    if op == 'ashr':
        out.append(f'{indent}{p}.k = select i1 {p}.in, {ty} {p}.c, {ty} {bits - 1}')
        out.append(f'{indent}{dest} = ashr {ty} {value}, {p}.k{rest}')
    else:
        out.append(f'{indent}{p}.v = {op} {ty} {value}, {p}.c{rest}')
        out.append(f'{indent}{dest} = select i1 {p}.in, {ty} {p}.v, {ty} 0')
    return out


def divide(indent, dest, op, ty, value, divisor, rest, n):
    p = f'%arm.dv.{n}'
    out = [f'{indent}{p}.z = icmp eq {ty} {divisor}, 0']
    if op in ('sdiv', 'srem'):
        # INT_MIN / -1 traps too; any x / -1 is -x (wrapping) and x % -1 is 0.
        out += [f'{indent}{p}.m = icmp eq {ty} {divisor}, -1',
                f'{indent}{p}.e = or i1 {p}.z, {p}.m',
                f'{indent}{p}.d = select i1 {p}.e, {ty} 1, {ty} {divisor}',
                f'{indent}{p}.q = {op} {ty} {value}, {p}.d{rest}']
        minus = '0'
        if op == 'sdiv':
            minus = f'{p}.n'
            out.append(f'{indent}{minus} = sub {ty} 0, {value}')
        out.append(f'{indent}{p}.r = select i1 {p}.m, {ty} {minus}, {ty} {p}.q')
    else:
        out += [f'{indent}{p}.d = select i1 {p}.z, {ty} 1, {ty} {divisor}',
                f'{indent}{p}.r = {op} {ty} {value}, {p}.d{rest}']
    out.append(f'{indent}{dest} = select i1 {p}.z, {ty} {ZERO_DIVISOR[op]}, {ty} {p}.r')
    return out


FPTOUI = re.compile(r'^(\s+)(' + NAME + r') = fptoui (double|float) ([^ ,]+) to (i8|i16|i32)(,.*)?$')
TWO_31 = {'double': '0x41E0000000000000', 'float': '0x41E0000000000000'}


def fix_unsigned(indent, dest, fty, value, ity, rest, n):
    p = f'%arm.fx.{n}'
    sat = f'@llvm.fptosi.sat.i32.{"f64" if fty == "double" else "f32"}'
    out = [f'{indent}{p}.lo = call i32 {sat}({fty} {value})']
    if ity == 'i32':
        out += [f'{indent}{p}.big = fcmp oge {fty} {value}, {TWO_31[fty]}',
                f'{indent}{p}.off = fsub {fty} {value}, {TWO_31[fty]}',
                f'{indent}{p}.hs = call i32 {sat}({fty} {p}.off)',
                f'{indent}{p}.hi = add i32 {p}.hs, -2147483648',
                f'{indent}{dest} = select i1 {p}.big, i32 {p}.hi, i32 {p}.lo{rest}']
    else:
        out.append(f'{indent}{dest} = trunc i32 {p}.lo to {ity}{rest}')
    return out


def arm_float(text):
    """Return (text, float-to-unsigned conversions rewritten)."""
    out, count, used = [], 0, set()
    for line in text.split('\n'):
        m = FPTOUI.match(line)
        if m:
            indent, dest, fty, value, ity, rest = m.groups()
            count += 1
            used.add('f64' if fty == 'double' else 'f32')
            out += fix_unsigned(indent, dest, fty, value, ity, rest or '', count)
            continue
        out.append(line)
    for suffix in sorted(used):
        name = f'@llvm.fptosi.sat.i32.{suffix}'
        if not re.search(r'^declare .*' + re.escape(name) + r'\(', text, re.M):
            out.append(f'declare i32 {name}({"double" if suffix == "f64" else "float"})')
    return '\n'.join(out), count


def arm_arith(text):
    """Return (text, shifts rewritten, divisions rewritten)."""
    out, shifts, divisions = [], 0, 0
    for line in text.split('\n'):
        m = SHIFT.match(line)
        if m:
            indent, dest, op, _flags, ty, value, count, rest = m.groups()
            shifts += 1
            out += shift(indent, dest, op, ty, value, count, rest or '', shifts)
            continue
        m = DIVIDE.match(line)
        if m:
            indent, dest, op, _flags, ty, value, divisor, rest = m.groups()
            divisions += 1
            out += divide(indent, dest, op, ty, value, divisor, rest or '', divisions)
            continue
        out.append(line)
    return '\n'.join(out), shifts, divisions
