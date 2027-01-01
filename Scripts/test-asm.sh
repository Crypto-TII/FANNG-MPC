#!/bin/bash
# Compile-only check: the Python compiler's assembler for a few programs must match Test/asm/.
# Needs a test set in Data/ (FANNG_SET in Docker). After an intended compiler change:
#   Scripts/test-asm.sh save     rewrites the saved copies; commit them with the change.
cd "$(dirname "$0")/.." || exit 1
export PYTHONPATH=$PWD:$PYTHONPATH
fail=0
for p in test_array test_flex test_function test_loop test_threads; do
  rm -f Programs/$p/*.asm
  ./compile-mamba.py -A -n -r -u -s Programs/$p > /dev/null || { echo "FAIL $p: does not compile"; fail=1; continue; }
  for f in Programs/$p/*.asm; do
    saved=Test/asm/$p/$(basename "$f").expected
    # comment lines hold Python object ids, which change on every run
    if [ "$1" = save ]; then mkdir -p Test/asm/$p && grep -v '^#' "$f" > "$saved"
    elif ! grep -v '^#' "$f" | diff -q - "$saved" > /dev/null; then echo "FAIL $p: $f differs from $saved"; fail=1; fi
  done
  [ "$1" = save ] || for saved in Test/asm/$p/*.expected; do # every saved copy needs its file
    f=Programs/$p/$(basename "$saved" .expected)
    [ -e "$f" ] || { echo "FAIL $p: the compiler does not write $f"; fail=1; }
  done
done
[ $fail = 0 ] && [ "$1" != save ] && echo "asm: all match"
exit $fail
