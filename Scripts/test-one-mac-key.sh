#!/bin/bash
# A player that changes its MAC key or its choice bits between two runs must not learn a secret of the first run
# (MD-Files/keys-between-runs.md). Here player 1 does that, and the faults of src/Tools/Fault.h print what it could read.
# Needs test set 18 in Data/ (FANNG_SET=18), or 19 (three players) or 20 (several MAC keys), and a build with every test switch of src/config.h at 0 and with
# -DFANNG_FAULT_INJECTION. Each run takes some minutes, as it makes real offline material.
#   Scripts/test-one-mac-key.sh [memory] [shares] [circuits] [files] [opening] [broadcast] [bounded]     default: all but broadcast and bounded
# Sets with OT but no MACs (4) run only the part circuits.
# broadcast needs three players (19). memory: the demo of the paper. shares: the same with shares in a file. bounded needs MySQL (FANNG_STORAGE=mysql).
# On a version without the fix, memory, shares, circuits, opening and bounded fail: player 1 then reads secrets.
set -u
cd "$(dirname "$0")/.."
fails=0
logs=Scripts/logs
ok() { echo "ok: $1"; }
bad() { echo "FAIL: $1"; fails=$((fails + 1)); tail -n 4 $logs/t-*; }

# run <program> <options>: all players. Each opens a channel for direction $io with a file of its own. rc is not 0 when one of them fails
run() {
    local prog=Programs/$1 pids=() rc=0 i; shift
    rm -f $logs/t-*
    for i in $all; do timeout -k 5 "${LIMIT:-1800}" ./Player.x "$@" $i $prog <<< "${io:-i} shares-P$i" > $logs/t-$i 2>&1 & pids+=($!); done
    for i in "${pids[@]}"; do wait "$i" || rc=1; done
    return $rc
}
# cheat <fault> <program> <options>: the same, and player 1 has the fault
cheat() { local f=$1; shift; FANNG_FAULT=$f FANNG_FAULT_PLAYER=1 run "$@"; }
says() { grep -aq -- "$1" $logs/t-${2:-*}; }
# caught <pattern>: the last run failed, but not before all players were connected, and the check of the protocol stopped it
caught() {
    local i
    for i in $all; do says "All connections now done" $i || return 1; done
    says "$1"
}
mac_fail="Mac Fail"
ot_fail="Problem in OT generation\|Some value is wrong"
# refused <text> <what> <program> <options>: the players stop before the keys are in use, and one gives the reason
refused() {
    local text=$1 what=$2; shift 2
    if run "$@"; then bad "$what (it ran)"; elif ls Data/MaterialKey-*.in-use > /dev/null 2>&1; then bad "$what (the run had started)"
    elif says "$text"; then ok "$what"; else bad "$what (other error)"; fi
}
fresh() { # as in a new container: these are test keys
    local i
    rm -f Data/MaterialKey-* Data/MacBinding-* Data/Memory-P* Data/*ircuit*P[0-9]* Data/shares-P*
    cp $set/MKey-*.key Data/
    for i in $all; do : > Data/choicebits-P$i; done # empty: the first run fills them
}
other_key() { python2 -c 'k = open("Data/MKey-1.key").read().split(); k[0] = str(int(k[0]) + 1); open("Data/MKey-1.key", "w").write("\n".join(k) + "\n")'; }

memory() {
    local i guess
    fresh; run test_kept_secret || { bad "a first run"; return; }
    for i in 1 2 3; do
        run test_kept_secret -memory old && says "kept secret 42$" 0 || { bad "restart $i with the same keys"; return; }
    done
    ok "three restarts with the same keys open the right value"

    cp -a Data $logs/Data.first
    other_key
    if cheat show_mac_error test_kept_secret_hidden -memory old; then bad "a changed MAC key (it ran)"
    elif caught "$mac_fail"; then ok "a changed MAC key stops the run at the MAC check"; else bad "a changed MAC key (other error)"; fi
    if says "shown by the MAC check: 42$" 1; then bad "player 1 reads the secret of the first run from the MAC check"
    else ok "player 1 does not read the secret from the MAC check"; fi
    for guess in 42 43; do
        rm -rf Data; cp -a $logs/Data.first Data; other_key
        if FANNG_GUESS=$guess cheat guess_mac_error test_kept_secret_hidden -memory old; then echo "guess $guess: the run ends well"
        elif caught "$mac_fail"; then echo "guess $guess: the run stops"; else echo "guess $guess: other error"; tail -n 4 $logs/t-*; fi
    done > $logs/guesses
    if grep -q "well\|other error" $logs/guesses; then bad "player 1 sees if its guess of the secret is right"; cat $logs/guesses
    else ok "a right and a wrong guess of the secret end in the same way"; fi
    rm -rf Data; cp -a $logs/Data.first Data; rm -rf $logs/Data.first
}

# A file with shares of the first run must not be opened under other keys, also when all traces of these are gone
shares() {
    local i
    fresh; io=o run test_store_shares && run test_load_shares && says "stored secret 42$" 0 && ok "shares in a file of an earlier run" || { bad "shares in a file of an earlier run"; return; }
    cp -a Data $logs/Data.first

    other_key; rm -f Data/MacBinding-* Data/MaterialKey-*.bound; for i in $all; do : > Data/choicebits-P$i; done
    if cheat show_mac_error test_load_shares_hidden; then bad "shares of other MAC keys (it ran)"
    elif says "shown by the MAC check: 42$" 1; then bad "player 1 reads the stored secret from the MAC check"
    elif caught "were stored under other MAC keys" && ! says "$mac_fail"; then ok "shares of other MAC keys are refused before they are opened"
    else bad "shares of other MAC keys (other error)"; fi

    rm -rf Data; cp -a $logs/Data.first Data; rm -f Data/MacBinding-*; for i in $all; do : > Data/choicebits-P$i; done
    refused "is missing, but the keys in Data/ were used" "no second MacBinding for the same keys" test_kept_secret -memory empty

    rm -rf Data; cp -a $logs/Data.first Data; sed -i '/^MAC-keys/d' Data/shares-P0
    if run test_load_shares; then bad "shares without a mark (it ran)"
    elif caught "were stored under other MAC keys"; then ok "shares without a mark are refused"; else bad "shares without a mark (other error)"; fi

    # The line that the program writes on a channel says nothing about the file that it reads on the same channel
    rm -rf Data; cp -a $logs/Data.first Data; sed -i '/^MAC-keys/d' Data/shares-P0
    if io="o other i" run test_load_shares_both_ways; then bad "shares without a mark on a channel open both ways (it ran)"
    elif caught "were stored under other MAC keys"; then ok "shares without a mark on a channel open both ways are refused"; else bad "shares without a mark on a channel open both ways (other error)"; fi
    rm -rf Data; cp -a $logs/Data.first Data; rm -rf $logs/Data.first
}

circuits() {
    fresh; run test_store_circuit && run test_loaded_circuit && says "loaded circuits: right" 0 && ok "circuits of an earlier run" || { bad "circuits of an earlier run"; return; }
    fresh; run test_store_circuit || { bad "circuits are stored"; return; }
    cp Data/choicebits-P1 $logs/old-bits
    sed -i '1,8y/01/10/' Data/choicebits-P1 # the base OTs of the first run, if the file has them, stay
    # Player 1 also changes the copy of the bits in its stored circuits, so that they are loaded
    python2 - $logs/old-bits Data/choicebits-P1 <<< '
import glob, sys
old, new = [" ".join(open(f).read().split()[:128]) for f in sys.argv[1:]]
n = 0
for name in glob.glob("Data/Garbled-Circuits-*-P1"):
    text = open(name, "rb").read()
    if ";" + old in text:
        open(name, "wb").write(text.replace(";" + old, ";" + new)); n += 1
assert n > 0, "no stored circuits with the choice bits"' || { bad "the stored circuits"; return; }
    if FANNG_OLD_BITS=$logs/old-bits cheat show_bits test_loaded_circuit; then echo "the run with other choice bits ended well"; else echo "the run with other choice bits stopped"; caught "$ot_fail" || { bad "other choice bits (other error)"; return; }; fi
    if says "shown by the MACs of bits" 1; then bad "player 1 reads shares of player 0: $(grep -a 'shown by' $logs/t-1 | head -1)"
    elif says "loaded circuits"; then bad "the run with other choice bits went on"
    else ok "other choice bits show no share"; fi
}

files() {
    local i
    fresh; cheat bad_mac_proof test_kept_secret && bad "a proof that ends early (it ran)"
    if says "ended the proof of the encrypted MAC keys early" 0 && [ ! -e Data/MacBinding-0 ]; then ok "a proof that ends early stops the run, and nothing is kept"; else bad "a proof that ends early"; fi

    fresh; run test_kept_secret || { bad "a first run"; return; }
    cp Data/MacBinding-1 Data/choicebits-P1 $logs/
    rm Data/MacBinding-1
    refused "cannot start: Data/MacBinding-1 is missing" "one player without MacBinding" test_kept_secret -memory empty
    head -c 1000 $logs/MacBinding-1 > Data/MacBinding-1
    refused "MacBinding-1 is damaged" "a MacBinding that was cut off" test_kept_secret -memory empty
    python2 -c 'import sys; t = bytearray(open(sys.argv[1], "rb").read()); t[5000] ^= 1; open("Data/MacBinding-1", "wb").write(t)' $logs/MacBinding-1
    refused "MacBinding-1 is damaged" "a MacBinding with a changed byte" test_kept_secret -memory empty
    cp $logs/MacBinding-1 Data/
    sed -i 's/^base-OTs.*/base-OTs none/' Data/choicebits-P1
    refused "has other settings: 'base OTs" "one player without the base OTs" test_kept_secret -memory empty
    : > Data/choicebits-P1
    refused "has other settings: 'base OTs" "one player with new choice bits" test_kept_secret -memory empty
    cp $logs/choicebits-P1 Data/
    run test_kept_secret -memory old && says "kept secret 42$" 0 && ok "the files as they were work again" || bad "the files as they were"

    cp Data/MacBinding-1 $logs/; mkdir -p $logs/memory; cp Data/Memory-P* $logs/memory/
    python2 Scripts/install-mac-key.py 1 --new > /dev/null
    refused "has other settings: 'encrypted MAC keys\|is missing, but the keys" "one player with a new key" test_kept_secret -memory empty
    for i in $all; do [ $i = 1 ] || python2 Scripts/install-mac-key.py $i --new > /dev/null; done
    refused "was made under other MAC keys" "a memory file of other keys" test_kept_secret -memory old
    run test_kept_secret -memory empty && says "kept secret 0$" 0 && ok "new keys for all players" || bad "new keys for all players"
    cp $logs/memory/* Data/
    refused "was made under other MAC keys" "an old memory file with the new MacBinding" test_kept_secret -memory old
    sed -i '$d' Data/Memory-P0
    refused "was made under other MAC keys" "a memory file without a mark" test_kept_secret -memory old
    cp $logs/MacBinding-1 Data/
    refused "has other settings: 'encrypted MAC keys" "the MacBinding of an earlier key" test_kept_secret -memory empty

    fresh; run test_kept_secret & local runs=$!
    until [ -n "$(ls Data/MacBinding-* 2> /dev/null)" ]; do sleep 0.001; kill -0 $runs 2> /dev/null || break; done
    pkill -9 -f "PlayerBinary.x 1 Programs/test_kept_secret"
    wait $runs && bad "a player was killed, but the run ended well"
    if run test_kept_secret; then bad "a start after a kill while the files are written (it ran)"; else ok "no start after a kill while the files are written"; fi
    for i in $all; do python2 Scripts/install-mac-key.py $i --new > /dev/null; done
    run test_kept_secret -memory empty && ok "new keys after the kill" || bad "new keys after the kill"

    # The memory is written, and the run does not end: the keys must stay marked as in use
    fresh; cheat stop_after_memory test_kept_secret && bad "a stop after the memory is written (it ended well)"
    if ! says "FAULT stop_after_memory injected" 1; then bad "a stop after the memory is written (no stop)"
    elif [ ! -e Data/MaterialKey-1.in-use ]; then bad "a stop after the memory is written (the keys are not marked)"
    elif run test_kept_secret -memory old; then bad "a start after a stop after the memory is written (it ran)"
    elif says "kept secret 42"; then bad "a start after a stop after the memory is written (it opened the secret)"
    elif says "did not end cleanly"; then ok "no start after a stop between the memory and the end of the run"
    else bad "a start after a stop after the memory is written (other error)"; fi
}

# A player that changes one opened value must not see what the program computes from it (open_check_gap in src/config.h). Only player 0 prints, what it sees player 1 sees too
opening() {
    fresh
    if cheat add_to_opening test_early_opening; then bad "a changed opening (it ran)"
    elif ! says "FAULT add_to_opening injected" 1 || ! says "before the first opening" 0; then bad "a changed opening (not injected in the program)"
    elif says "second opening 42" 0; then bad "player 1 reads a secret after it changed an opening"
    elif caught "$mac_fail"; then ok "a changed opening stops the run before the next one"; else bad "a changed opening (other error)"; fi
}

# Player 1 gives the last player another commitment to its encrypted MAC key than the others. Each opens well: only
# the comparison of all broadcasts sees it. With two players there is nobody to compare with
broadcast() {
    [ "$players" -ge 3 ] || { echo "broadcast: needs three players"; return; }
    fresh
    if cheat two_commitments test_kept_secret; then bad "two commitments (it ran)"
    elif ! says "FAULT two_commitments injected" 1; then bad "two commitments (not injected)"
    elif ls Data/MacBinding-* > /dev/null 2>&1; then bad "two commitments (the encrypted keys were kept)"
    elif says "Hash Fail" 0 || says "Hash Fail" 2; then ok "two commitments stop the run before the encrypted keys are kept"
    else bad "two commitments (other error)"; fi
}

bounded() { # the shares in the database stand for shares of dealers, made under a key that is not the one of the second run
    local shown i
    fresh; run test_store_bounded && run test_load_bounded && says "bounded value 1$" 0 && ok "bounded values of an earlier run" || { bad "bounded values of an earlier run"; return; }
    run test_store_bounded || { bad "bounded values are stored"; return; }
    other_key; rm -f Data/MacBinding-* Data/MaterialKey-*.bound; for i in $all; do : > Data/choicebits-P$i; done
    if cheat show_mac_error test_load_bounded; then bad "bounded values under another key (it ran)"; return; fi
    shown=$(sed -n 's/^shown by the MAC check: //p' $logs/t-1 | head -1)
    if ! says "shares made with another MAC key"; then bad "bounded values under another key: other error"
    elif [ "$(wc -w < Data/MKey-0.key)" -gt 1 ]; then ok "bounded values under another key stop the run" # several values in one check: the fault shows none
    elif [ -z "$shown" ]; then bad "bounded values under another key: no failed check of one value"
    elif [ ${#shown} -lt 10 ]; then bad "player 1 reads a bounded value: $shown"; else ok "the failed check shows a uniform value only"; fi

    # That run used the test values up, and the bounded value is still there. New test values must not be put in front of it
    fresh
    if run test_store_bounded; then bad "new bounded values behind values without test values (it ran)"
    elif caught "OSRAND: the stored random values with bound 20 have no test values"; then ok "no new bounded values behind values without test values"
    else bad "new bounded values behind values without test values (other error)"; fi
}

[ "$(sed -n 2p Data/SharingData.txt)" = 0 ] || [ "$*" = circuits ] || { echo "load test set 18 (FANNG_SET=18)"; exit 2; }
set=Auto-Test-Data/${FANNG_SET:-18}
players=$(sed -n 2p Data/NetworkData.txt); all=$(seq 0 $((players - 1)))
if ls Data/MaterialKey-* Data/MacBinding-* > /dev/null 2>&1; then echo "Data/ has keys of earlier runs, and this test would delete them: use a fresh container"; exit 2; fi
mkdir -p $logs
for p in test_kept_secret test_kept_secret_hidden test_store_shares test_load_shares test_load_shares_hidden test_load_shares_both_ways test_store_circuit test_loaded_circuit test_store_bounded test_load_bounded test_early_opening; do
    ./compile.sh Programs/$p > $logs/compile 2>&1 || { tail $logs/compile; exit 2; }
done
for part in ${@:-memory shares circuits files opening}; do $part; done
[ $fails = 0 ] && echo "one MAC key: all passed"
exit $((fails > 0))
