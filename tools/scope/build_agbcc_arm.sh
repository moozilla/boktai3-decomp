#!/bin/sh
# Recompile one file of the ARM compiler prepared by tools/setup.sh.
# Do not run a build rule in the shared compiler tree or overwrite agbcc_arm.
set -eu
cd "$(dirname "$0")/../.."
src=build/tools/agbcc
out=build/scope/arm
[ -f "$src/gcc_arm/gcse.o" ] || { echo "Run tools/setup.sh first (need gcc_arm objects)." >&2; exit 1; }
mkdir -p "$out"
work=$(mktemp -d "$out/relink-XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cp -Rp "$src/gcc_arm" "$src/include" "$work/"
patch -s -d "$work/gcc_arm" -p1 < tools/scope/agbcc_arm.patch
# Reuse the configured host flags and link inputs. Only gcse.c changed.
make -s -C "$work/gcc_arm" -f Makefile -f - scope-arm <<'MAKE'
scope-arm:
	$(CC) -c -Wno-deprecated-non-prototype $(ALL_CFLAGS) $(ALL_CPPFLAGS) $(INCLUDES) gcse.c
	$(CC) $(ALL_CFLAGS) $(LDFLAGS) -o ../agbcc_arm $(OBJS) $(C_OBJS) $(LIBS)
MAKE
mv "$work/agbcc_arm" "$out/agbcc_arm"
echo "built $out/agbcc_arm"
