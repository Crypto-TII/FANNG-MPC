#!/bin/bash
# Compiles Programs/tutorial, runs it with all the players of Data/ on this machine
# and compares every secret result with the expected one.
#   With Docker:           docker compose run --rm --build demo
#   After an installation: source installation/export-variables.txt && Scripts/demo.sh
cd "$(dirname "$0")/.." || exit 1
mkdir -p Scripts/logs
log=$(mktemp)
trap 'rm -f "$log"' EXIT

echo "1/3 Compile Programs/tutorial"
./compile.sh Programs/tutorial > "$log" 2>&1 || { tail -20 "$log"; exit 1; }

echo "2/3 Run it with $(sed -n 2p Data/NetworkData.txt) players on this machine"
rm -f Scripts/logs/*  # the players append to these logs
Scripts/run-online.sh Programs/tutorial > "$log" 2>&1 || { tail -20 "$log"; exit 1; }

echo "3/3 Results, computed on secret values and then opened"
grep -aho 'expected .*, got .*' Scripts/logs/0 | tr -d '\r' | awk '
  { e = $2; sub(",", "", e); ok = (e == $4); bad += !ok; print "  " (ok ? "ok   " : "WRONG") "  " $0 }
  END { print NR - bad " of " NR " right"; exit bad > 0 || NR == 0 }'
