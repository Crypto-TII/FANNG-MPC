#!/bin/bash

cp -R Auto-Test-Data/Cert-Store/* Cert-Store/

if [[ "$1" =~ 'test_wasm' ]]
then
    TEST_SCRIPT="test_wasm"
    TEST_SCRIPT_32="test_wasm_32"
    TEST_SCRIPT_n10="test_wasm-n-10"
    shift
else
    TEST_SCRIPT="test"
    TEST_SCRIPT_32="test 32"
    TEST_SCRIPT_n10="test n-10"
fi


for i in $(seq 0 27); do
  \rm -f Scripts/logs/$i
done

# Optional range of test sets: ./run_tests.sh [test_wasm] [FIRST [LAST]] (default: all, 1 to 27).
FIRST=${1:-1}
LAST=${2:-27}

failed=
for i in $(seq $FIRST $LAST); do
  case $i in
    20|21|26|27) script=$TEST_SCRIPT_32 ;;
    25) script=$TEST_SCRIPT_n10 ;;
    *) script=$TEST_SCRIPT ;;
  esac
  cp -R Auto-Test-Data/$i/* Data/ || { failed+=" $i"; continue; }
  # This put the public test keys back. If a stopped test has ended them, they stay refused: make new ones
  for f in Data/MaterialKey-*.burned; do
    [ ! -e "$f" ] || python2 Scripts/install-mac-key.py "${f//[!0-9]/}" --new
  done
  echo Running testscript on set $i
  set -- $script # "test 32" is Scripts/test.sh 32
  ./Scripts/$1.sh $2 || failed+=" $i"
done
[ -z "$failed" ] || { echo "FAILED test sets:$failed"; exit 1; }
echo "All test sets passed"
