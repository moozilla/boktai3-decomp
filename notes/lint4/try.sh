#!/bin/sh
# usage: notes/lint4/try.sh FUNC VARIANT.c...   (run from the repo root)
# Prints one line per variant: MATCH, or scope's first summary/difference line.
func=$1; shift
for f in "$@"; do
  out=$(nice -n 19 python3 tools/scope/scope.py "$f" "$func" 2>&1)
  if echo "$out" | grep -q '^MATCH'; then r=MATCH
  else r=$(echo "$out" | grep -m1 -iE 'insns differ|differ|error' | cut -c1-110); fi
  printf '%-44s %s\n' "$(basename "$f")" "$r"
done
