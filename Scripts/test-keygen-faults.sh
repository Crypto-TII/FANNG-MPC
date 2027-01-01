#!/bin/bash
# Negative tests for the checks of the key generation: player 0 of two cheats, and player 1 must stop with the
# error of the check. Build with fault injection (see src/Tools/Fault.h) and put the network data of two players
# in Data/ (test set 18 has it). From the repository root:
#   EXTRA_FLAGS=-DFANNG_FAULT_INJECTION make keygen
#   Scripts/test-keygen-faults.sh [fault ...]     default: the two that stop in the first minute
# keygen_known_challenge stops only at the last check, after a whole key generation
# The runs work in a temporary folder, so the keys in Data/ stay as they are.
bits=16
root=$(pwd)
logs=$(mktemp -d)
failed=0
for fault in ${@:-ot_inconsistent_rows mascot_wrong_c}; do
  case $fault in
    ot_inconsistent_rows | mascot_wrong_c | keygen_known_challenge) error="Some value is wrong somewhere" ;;
    *) echo "unknown fault: $fault"; exit 2 ;;
  esac
  run=$logs/$fault
  mkdir -p "$run/Data" && cp Data/NetworkData.txt "$run/Data/" && ln -s "$root/Cert-Store" "$run/Cert-Store"
  (cd "$run" && FANNG_FAULT=$fault timeout -s KILL 3600 "$root/PlayerKeyGen.x" 0 $bits > ../$fault.0 2>&1) &
  p0=$!
  (cd "$run" && timeout -s KILL 3600 "$root/PlayerKeyGen.x" 1 $bits > ../$fault.1 2>&1) &
  p1=$!
  wait $p1
  sleep 5; kill $p0 2> /dev/null; wait  # player 0 may wait for the stopped one for ever
  if ! grep -aq "FAULT $fault injected" "$logs/$fault.0"; then
    echo "FAIL $fault: player 0 never cheated"; failed=1
  elif grep -aq "what():  $error" "$logs/$fault.1"; then
    echo "PASS $fault: player 1 stopped with \"$error\""
  else
    echo "FAIL $fault: player 1 did not stop with \"$error\""; failed=1
  fi
done
echo "logs in $logs"
exit $failed
