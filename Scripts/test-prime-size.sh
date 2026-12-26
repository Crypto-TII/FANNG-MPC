#!/bin/bash
# The compiler must refuse a prime that is one bit too small to hide a value, and accept the next size (#37).
# A k-bit value hidden with kappa extra random bits is below 2^(k+kappa) + 2^k, so the prime needs k+kappa+2 bits.
# Only compiles (Python 2), in a temporary folder. Usage: Scripts/test-prime-size.sh
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d) || exit 1
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/Data" "$WORK/Programs/case"
fails=0

compiles() { # number of bits of the prime, program text
  # the compiler looks only at the size, so the smallest odd number of that many bits will do
  python2 -c "print((1 << ($1 - 1)) + 1)" > "$WORK/Data/SharingData.txt"
  printf 'from Compiler import AdvInteger, matrix_lib\n%s\n' "$2" > "$WORK/Programs/case/case.mpc"
  (cd "$WORK" && PYTHONPATH=$ROOT python2 "$ROOT/compile-mamba.py" -n -r -u -s Programs/case) > "$WORK/log" 2>&1
}

check() { # bits that the prime needs, name, program text
  if compiles $(($1 - 1)) "$3" || ! grep -q "Inadequate bit length" "$WORK/log"; then
    echo "FAIL $2: a prime of $(($1 - 1)) bits is not refused"; tail -n 3 "$WORK/log"; fails=$((fails + 1)); return
  fi
  if ! compiles "$1" "$3"; then
    echo "FAIL $2: a prime of $1 bits is refused"; tail -n 3 "$WORK/log"; fails=$((fails + 1)); return
  fi
  echo "PASS $2: refuses $(($1 - 1)) bits, accepts $1"
}

V='x = sint(5)'$'\n'
check 106 "TruncPr" "${V}AdvInteger.TruncPr(x, 64, 20, 40).reveal()"
check 106 "TruncPr_parallel" "x = sint(5, size=4)"$'\n'"AdvInteger.TruncPr_parallel(x, 64, 20, 40).reveal()"
check 106 "PRandM_int" "AdvInteger.PRandM_int(sint(), sint(), 64, 20, 40)"
check 106 "LTZ" "${V}AdvInteger.LTZ(sint(), x, 64, 40)"
check 106 "EQZ" "${V}AdvInteger.EQZ(x, 64, 40).reveal()"
check 106 "Mod2" "${V}AdvInteger.Mod2(sint(), x, 64, 40, True)"
check 106 "BitDec" "${V}AdvInteger.BitDec(x, 64, 64, 40)"
check 106 "TruncRoundNearest" "${V}AdvInteger.TruncRoundNearest(x, 64, 20, 40).reveal()"
check 62 "B2U" "AdvInteger.PreOR = lambda x: x # only the mask is checked here"$'\n'"${V}AdvInteger.B2U(x, 20, 40)"
check 124 "sfix product" "(sfix(1.5) * sfix(2.5)).reveal()"
check 124 "truncate_sfix_matrix" "m = sfix.Matrix(2, 2)"$'\n'"matrix_lib.truncate_sfix_matrix(m, sfix(1.0))"

[ "$fails" = 0 ] && echo "ALL PASS" || { echo "$fails FAILED"; exit 1; }
