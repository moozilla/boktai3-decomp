#!/bin/bash
# Stub-test functions on one recipe, one pair at a time (two pairs started together can race
# on the bank batteries). Results: build/play16/stub/TAG-FUNC.json and a summary line each in
# build/play16/stub/TAG.log.
#   tools/pilot/probes/stubs.sh auto/pilot-RECIPE TAG FUNC...
R=$1; T=$2; shift 2
D=${STUB_OUT:-build/play16/stub}
mkdir -p "$D"
for F in "$@"; do
  nice -n 19 python3 tools/portcov/stubtest.py pair "$R" "$F" > "$D/$T-$F.json" 2> "$D/$T-$F.err"
  echo "$F $(python3 tools/pilot/probes/stubsummary.py "$D/$T-$F.json")" >> "$D/$T.log"
done
