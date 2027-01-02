#!/bin/bash
# Negative tests for the checks on data from peers: one player sends wrong data, and another player must stop with
# the error of the check. Build the runtime with -DFANNG_FAULT_INJECTION in FLAGS (see src/Tools/Fault.h) and load
# a test set. From the repository root:
#   Scripts/test-faults.sh [fault ...]     default: all faults that fit the loaded set, see below
# Set 1 (Shamir) and set 3 (Replicated, Reduced offline phase) take seconds for each fault, set 18 (full threshold)
# up to some minutes. All faults are covered by these three sets together.
program=Programs/test_messages
players=$(sed -n 2p Data/NetworkData.txt)
type=$(sed -n 2p Data/SharingData.txt)     # 0 is full threshold
offline=$(sed -n 3p Data/SharingData.txt)  # 1 is Maurer, 2 is Reduced

faults="old_tls equal_commitments short_committed_data short_message value_out_of_range
  bad_finish_proposal bad_input_proposal short_private_input large_private_input
  wrong_control_bit wrong_matrix_entry wrong_matrix_row wrong_matrix_column wrong_stored_shuffle"
if [ "$type" = 0 ]; then
  faults+=" bad_mac_proof wrong_mac_check bit_not_0_or_1 short_opened_bit short_opened_bits
    bad_abit_batch short_abit_queues short_aand_queues short_abit_check_share short_abit_check_sum
    short_haand_bits bad_haand_bits short_laand_bits bad_laand_bits short_laand_keys long_laand_keys
    short_garbling long_garbling short_input_labels long_input_labels
    bad_factory_number old_factory_batch bad_factory_entry long_decryption_share long_reshare_share"
else
  faults+=" short_share_of_bit short_share_of_words short_private_words
    short_mod2_shares long_mod2_shares bad_mod2_shares bad_mod2_batch short_mod2_queues
    short_dabit_values long_dabit_values short_dabit_bits bad_dabit_bits"
  if [ "$offline" = 2 ]; then
    faults+=" short_reduced_product long_reduced_product"
  else
    faults+=" short_triple_shares long_triple_shares bad_triple_shares"
  fi
fi

[ "$type$players" != 02 ] || faults+=" wrong_dpf_opening" # DPF items are for two players
[ "$type $players" != "1 3" ] || faults+=" wrong_reshare wrong_reshare_tag late_wrong_reshare
  wrong_reshare_back cancelled_reshare"

logs=$(mktemp -d)
./compile-new.sh $program > "$logs/compile" 2>&1 || { tail "$logs/compile"; exit 1; }
all_run() { for p in "${pids[@]}"; do kill -0 $p 2> /dev/null || return 1; done; }
failed=0
for fault in ${@:-$faults}; do
  cheater=0; options=
  case $fault in
    old_tls) error="SSL_error\|unsupported protocol" ;;  # several threads stop at once and print over each other
    equal_commitments) error="Invalid Commitment"; cheater=1 ;;  # sends what player 0 sent
    short_committed_data) error="Invalid Commitment" ;;
    wrong_control_bit) error="a control bit is not 0 or 1"; cheater=1 ;;  # only player 0 prints the message
    wrong_stored_shuffle) error="a control bit of a shuffle is not 0 or 1"; cheater=1; options="-mode offline -max 1,1,1 -shuffles 4:1" ;;
    wrong_matrix_*) error="a matrix that is not the one of a permutation"; cheater=1 ;;
    wrong_reshare | late_wrong_reshare) error="a player changed the shuffled data"; cheater=1 ;;
    wrong_reshare_tag | wrong_reshare_back | cancelled_reshare) error="a player changed the shuffled data"; cheater=2 ;;
    bad_mac_proof) error="ended the proof of the encrypted MAC keys early"; cheater=1 ;;  # after the first round
    wrong_mac_check) error="Mac Fail" ;;
    wrong_dpf_opening) error="Mac Fail"; options="-mode offline -max 1,1,1 -dpfs 4:4" ;;
    bit_not_0_or_1 | bad_haand_bits | bad_laand_bits) error="Problem in OT generation" ;;
    long_reshare_share) error="Invalid length"; cheater=1 ;;     # player 0 only receives these
    short_* | long_*) error="Invalid length" ;;
    value_out_of_range | bad_* | large_* | old_*) error="Some value is wrong somewhere" ;;
    *) echo "unknown fault: $fault"; exit 2 ;;
  esac
  # Two threads that stop at once can cut off each other's message ("terminate called recursively"): then once more.
  # The message itself must still come
  for try in 1 2 3; do
    # The case before stopped the players, and with MACs the next start then refuses the keys. These are test keys
    rm -f Data/MaterialKey-*.in-use Data/MaterialKey-*.burned Data/MaterialKey-*.bound Data/MacBinding-*
    for f in Data/choicebits-P*; do [ ! -e "$f" ] || : > "$f"; done
    pids=()
    for ((i = 0; i < players; i++)); do
      FANNG_FAULT=$fault FANNG_FAULT_PLAYER=$cheater timeout -s KILL 900 ./Player.x $options $i $program \
        <<< 7 > "$logs/$fault.$i" 2>&1 &
      pids+=($!)
    done
    while all_run; do sleep 1; done
    sleep 5; kill "${pids[@]}" 2> /dev/null; wait  # the other players may wait for the stopped one for ever
    others=$(ls "$logs/$fault".* | grep -v "\.$cheater$")
    if cat $others | grep -aq "$error" || ! cat $others | grep -aq "terminate called recursively"; then break; fi
  done
  if ! grep -aq "FAULT $fault injected" "$logs/$fault.$cheater"; then
    echo "FAIL $fault: player $cheater never sent it"; failed=1
  elif grep -aq "^Batch .* is ready" "$logs/$fault".*; then
    echo "FAIL $fault: the batch was stored as ready"; failed=1
  elif cat $(ls "$logs/$fault".* | grep -v "\.$cheater$") | grep -aq "$error"; then
    echo "PASS $fault: stopped with \"$error\""
  else
    echo "FAIL $fault: no other player stopped with \"$error\""; failed=1
  fi
done
echo "logs in $logs"
exit $failed
