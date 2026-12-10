#!/bin/bash
# What a stubbed function leaves different in RAM: replay a committed recipe on the stub build
# unstubbed and with FUNC stubbed (mode 1), dump EWRAM/IWRAM at the polls AT, diff word by word
# (each run named with the task it falls in).
#   tools/pilot/probes/stubdiff.sh RECIPE FUNC POLL[,POLL...] [OUT]
R=$1; F=$2; AT=$3; D=${4:-build/stubdiff}/$R
A=$(grep ",$F," symbols/functions.csv | cut -d, -f1)
export RECIPE=$R AT PROBE_WASM=build/port/game-stub/game.wasm
DUMP_DIR=$D/base nice -n 15 node --import ./tools/portcov/stub_preload.mjs tools/pilot/probes/probe.mjs tools/pilot/probes/ram-dump.mjs > /dev/null 2>&1
PORT_STUB=$A:1 DUMP_DIR=$D/$F nice -n 15 node --import ./tools/portcov/stub_preload.mjs tools/pilot/probes/probe.mjs tools/pilot/probes/ram-dump.mjs > /dev/null 2>&1
for t in ${AT//,/ }; do
  echo "== $F @$t"
  python3 tools/pilot/probes/ram-diff.py "$D/base/$t.bin" "$D/$F/$t.bin" "${MAX:-10}"
done
