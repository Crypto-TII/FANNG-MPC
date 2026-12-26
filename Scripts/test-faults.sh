#!/bin/bash
# Negative tests for the checks on data from peers: player 0 sends wrong data, and another player must stop with
# the error of the check. Build the runtime with -DFANNG_FAULT_INJECTION in FLAGS (see src/Tools/Fault.h) and load
# test set 18: opened bits carry one MAC per player only with full threshold. From the repository root:
#   Scripts/test-faults.sh [fault ...]     default: the three faults below
# The first two also run on set 1 (Shamir), and there much faster.
program=Programs/test_sbit
players=$(sed -n 2p Data/NetworkData.txt)
logs=$(mktemp -d)
./compile-new.sh $program > "$logs/compile" 2>&1 || { tail "$logs/compile"; exit 1; }
all_run() { for p in "${pids[@]}"; do kill -0 $p 2> /dev/null || return 1; done; }
failed=0
for fault in ${@:-short_message value_out_of_range bit_not_0_or_1}; do
  case $fault in
    short_message) error="Invalid length" ;;
    value_out_of_range) error="Some value is wrong somewhere" ;;
    bit_not_0_or_1) error="Problem in OT generation" ;;
    *) echo "unknown fault: $fault"; exit 2 ;;
  esac
  pids=()
  for ((i = 0; i < players; i++)); do
    FANNG_FAULT=$fault timeout -s KILL 900 ./Player.x $i $program > "$logs/$fault.$i" 2>&1 &
    pids+=($!)
  done
  while all_run; do sleep 1; done
  sleep 5; kill "${pids[@]}" 2> /dev/null; wait  # the other players may wait for the stopped one for ever
  if ! grep -aq "FAULT $fault injected" "$logs/$fault.0"; then
    echo "FAIL $fault: player 0 never sent it"; failed=1
  elif cat "$logs/$fault".[1-9]* | grep -aq "what():  $error"; then
    echo "PASS $fault: stopped with \"$error\""
  else
    echo "FAIL $fault: no player stopped with \"$error\""; failed=1
  fi
done
echo "logs in $logs"
exit $failed
