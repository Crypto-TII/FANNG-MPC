#!/bin/bash
# The keys of PlayerKeyGen.x must work in a normal run: two players make keys for a 128-bit prime, then run programs
# with them on test set 18. This replaces the keys in Data/, so use a fresh container (FANNG_SET=18), and a runtime
# with every test switch off (the strict image of .github/workflows), so that the run really uses the keys.
# BITS=16 makes keys for the smallest prime instead, in about half an hour, and checks only the files.
# From the repository root, after "make keygen":   Scripts/test-keygen.sh [program ...]     default: test_array test_sfix
logs=$(mktemp -d); bits=${BITS:-128}
cp Data/SharingData.txt "$logs/SharingData.before" && rm -f Data/*.key Data/choicebits-P* || exit 1
SECONDS=0
pids=()
for i in 0 1; do ./PlayerKeyGen.x $i $bits > "$logs/keygen.$i" 2>&1 & pids+=($!); done
for p in "${pids[@]}"; do wait $p || { echo "FAIL: PlayerKeyGen.x stopped, see $logs"; kill "${pids[@]}" 2> /dev/null; exit 1; }; done
echo "keys made in $SECONDS seconds"
[ $bits != 128 ] || diff "$logs/SharingData.before" Data/SharingData.txt || { echo "FAIL: not the sharing data of set 18"; exit 1; }
for i in 0 1; do [ -s Data/FHE-Key-$i.key ] && [ -s Data/MKey-$i.key ] || { echo "FAIL: player $i has no keys"; exit 1; }; done
[ "$(stat -c %a Data/*.key | sort -u)" = 600 ] || { echo "FAIL: others can read the key files"; exit 1; }
python2 - <<'PY' || exit 1
words = open('Data/SharingData.txt').read().split()
prime, macs, keys = int(words[0]), int(words[-2]), len(open('Data/MKey-0.key').read().split())
if macs != keys or macs * prime.bit_length() <= 80: # macs_stat_sec in src/config.h
    raise SystemExit('FAIL: %d MACs and %d MAC keys for a prime of %d bits' % (macs, keys, prime.bit_length()))
print('%d MAC key(s) for a prime of %d bits' % (keys, prime.bit_length()))
PY
[ $bits = 128 ] || exit 0
export PYTHONPATH=$PWD:$PYTHONPATH
for program in ${@:-test_array test_sfix}; do
  ./compile.sh Programs/$program > "$logs/compile.$program" 2>&1 || { echo "FAIL $program: does not compile, see $logs"; exit 1; }
  Scripts/run-checked.sh Programs/$program > "$logs/run.$program" 2>&1 || { echo "FAIL $program: see $logs"; exit 1; }
  python2 Scripts/test-result.py $program > "$logs/result.$program" 2>&1 || { echo "FAIL $program: wrong results, see $logs"; exit 1; }
  echo "PASS $program with the new keys"
done
