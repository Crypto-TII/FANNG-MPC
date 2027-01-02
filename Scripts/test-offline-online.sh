#!/bin/bash
# Checks -mode offline and -mode online: the right runs work, the wrong ones are refused.
# Needs a build with every test switch of src/config.h at 0 and a test set in Data/ (FANNG_SET).
set -u
cd "$(dirname "$0")/.."
export PYTHONPATH=.
fails=0
players=$(sed -n 2p Data/NetworkData.txt)
ok() { echo "ok: $1"; }
bad() { echo "FAIL: $1"; fails=$((fails + 1)); }

# run <options>: all players with the same options. Player 0 also gets the options in FIRST; the first of two equal options counts
run() {
    local pids=() rc=0 i
    rm -f Scripts/logs/t-*
    for ((i = 0; i < players; i++)); do
        timeout -k 5 "${LIMIT:-100}" ./Player.x $([ $i = 0 ] && echo "${FIRST:-}") "$@" $i $prog > Scripts/logs/t-$i 2>&1 <<< $((6 + i)) & pids+=($!)
    done
    for p in "${pids[@]}"; do wait "$p" || rc=1; done
    return $rc
}
# refused <text> <what> <options>: the run fails and some player gives the reason, with EACH every player
refused() {
    local text=$1 what=$2; shift 2
    if run "$@"; then bad "$what (it ran)"; elif [ -n "${EACH:-}" ] && [ -n "$(grep -aL -- "$text" Scripts/logs/t-*)" ]; then bad "$what (not every player refused)"; tail -n 3 Scripts/logs/t-*
    elif grep -aq -- "$text" Scripts/logs/t-*; then ok "$what"; else bad "$what (other error)"; tail -n 3 Scripts/logs/t-*; fi
}
make_batch() {
    run -mode offline -max "$1" -maxI "$2" ${3:-} || { bad "offline run"; tail -n 3 Scripts/logs/t-*; exit 1; }
    batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' Scripts/logs/t-0)
}
# Sets with MACs (18, for example) have a number in MKey-<i>.key
if grep -q '[1-9]' Data/MKey-0.key; then macs=1; else macs=0; fi
# Sets with OT have choice bits; only the others have SharingData2.txt
if [ -e Data/SharingData2.txt ]; then ot=0; else ot=1; fi
new_macs() { # any new share of player i gives a new key; test set 20 has three keys
    for ((i = 0; i < players; i++)); do python2 -c 'import sys; f = sys.argv[1]; k = open(f).read().split(); open(f, "w").write(" ".join(str(int(x) + 1) for x in k) + "\n")' Data/MKey-$i.key; done
}
new_keys() { # and new choice bits, the key of the OT based sharing
    rm -f Data/MacBinding-* # new_macs gives a key share that never had one
    [ $macs = 0 ] || new_macs
    [ $ot = 0 ] || for ((i = 0; i < players; i++)); do python2 -c 'import random; r = random.SystemRandom(); print("\n".join(str(r.getrandbits(1)) for _ in range(128)))' > Data/choicebits-P$i; done
}
# After a run that did not end cleanly: the batch is dead, and with MACs or OT also the keys and every other batch
refused_for_ever() {
    local EACH=1
    if [ $((macs + ot)) != 0 ]; then
        refused "in Data/ did not end cleanly" "$1: the same keys" -mode online -batch "$batch"
        refused "in Data/ did not end cleanly" "$1: a new batch with these keys" -mode offline -max 1,1,1
        new_keys
        printf 'cut off' >> Data/MaterialKey-0.burned # as a power cut can leave it: the next keys in the list must still count
        refused "did not end cleanly, so it cannot be used" "$1: the batch after new keys" -mode online -batch "$batch"
    else
        refused "did not end cleanly" "$1" -mode online -batch "$batch"
    fi
}
if ls Data/MaterialKey-*.in-use Data/MaterialKey-*.burned > /dev/null 2>&1; then echo "Data/ remembers keys of a failed run, and this test would delete that: use a fresh container"; exit 1; fi
mkdir -p Scripts/logs/keys; cp Data/MKey-*.key Data/NetworkData.txt $(ls Data/choicebits-P* 2> /dev/null) Scripts/logs/keys/
trap 'cp Scripts/logs/keys/* Data/; rm -rf Scripts/logs/keys Data/MaterialKey-*.in-use Data/MaterialKey-*.burned Data/MaterialKey-*.bound Data/MacBinding-*' EXIT # they are test keys
online() { run -mode online -batch "$batch" "$@"; }

prog=Programs/test_sfix # takes about 14,000 triples and 42,000 bits
./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }

make_batch 40000,3000,150000 1000
online && python2 Scripts/test-result.py test_sfix > /dev/null && ok "online run with the right results" || bad "online run"
if grep -aqE 'in thread (0|1|2|3|10000|20000)\b' Scripts/logs/t-*; then bad "an online run started a thread that makes material"; else ok "an online run starts online threads only"; fi
in_batch() { sed -n '/^Batch .*per thread:$/,$p' Scripts/logs/t-0 | grep -a "^  thread [01]: .* $1\$"; }
left() { in_batch "$1" | head -1; }
# The options that a run prints must be enough for the same run
enough=$(sed -n 's/^Offline run for this program: //p' Scripts/logs/t-0)
full=$batch
run $enough && batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' Scripts/logs/t-0) && online && ok "the printed options make enough: $enough" || { bad "the printed options: $enough"; tail -n 3 Scripts/logs/t-*; }
batch=$full; online || bad "a run on the first batch again"
first=$(left bits); online && [ "$(left bits)" != "$first" ] && ok "a second run goes on where the first ended" || { bad "second run on the same batch"; tail -n 3 Scripts/logs/t-*; }

FIRST="-max 1,1,1" refused "has other settings" "players that want different amounts" -mode offline -max 1000,1000,1000
FIRST="-memory old" refused "has other settings: 'memory" "players with other -memory options" -mode online -batch "$batch"
if ls Data/MaterialKey-*.in-use > /dev/null 2>&1; then bad "other -memory options: the keys are marked"; fi
refused "no stored batch" "an unknown batch" -mode online -batch 00ff
if [ $((macs + ot)) != 0 ]; then
    exec 9> Data/MaterialKey-0.lock; flock 9 # as a run that is going on
    refused "another run of this player" "a second run at the same time" -mode online -batch "$batch"
    exec 9>&-
fi
FIRST=-mock-material refused "is not mock material" "-mock-material with a real batch" -mode online -batch "$batch"
cp Data/MaterialKey-0.key Scripts/logs/
sed -i 's/.$/0/' Data/MaterialKey-0.key; [ "$(cat Data/MaterialKey-0.key)" = "$(cat Scripts/logs/MaterialKey-0.key)" ] && sed -i 's/.$/1/' Data/MaterialKey-0.key
refused "was not made by this player with the MAC keys" "a batch with another MaterialKey" -mode online -batch "$batch"
mv Scripts/logs/MaterialKey-0.key Data/
if [ $macs = 1 ]; then
    new_macs
    refused "was not made by this player with the MAC keys" "a batch made under other MAC keys" -mode online -batch "$batch"
    cp Scripts/logs/keys/MKey-* Data/
fi

# A build without randomness is refused. Only the file with the check is compiled again
flags=$(cat src/.build-flags) det=Scripts/logs/deterministic
if $flags -DDETERMINISTIC -c src/Offline/Material_Run.cpp -o $det.o && $flags -o $det.x src/Player.o $det.o src/libMPC.a ${flags#* }; then
    for options in "-mode offline -max 1,1,1" "-mode online -batch $batch"; do
        timeout -k 5 15 $det.x $options 0 $prog > $det.log 2>&1 # alone: the other players are not needed
        grep -aq "cannot start: .*without -DDETERMINISTIC" $det.log && ok "a -DDETERMINISTIC build is refused: ${options%% -[mb]a*}" || { bad "a -DDETERMINISTIC build"; tail -n 3 $det.log; }
    done
else bad "the -DDETERMINISTIC build"; fi
rm -f $det.*

# A run that is stopped half way: the batch must not be used again
mkdir -p Scripts/logs/stop
for ((i = 0; i < players; i++)); do ./Player.x -mode online -batch "$batch" $i $prog > Scripts/logs/stop/$i 2>&1 & done
for ((t = 0; t < 1000; t++)); do grep -aq "Starting online\|Signal online" Scripts/logs/stop/0 && break; sleep 0.02; done
pkill -9 -f "mode online -batch $batch"; wait 2> /dev/null
while pgrep -f "mode online -batch $batch" > /dev/null; do sleep 0.2; done # the ports must be free
for lock in Data/MaterialKey-*.lock; do [ ! -e "$lock" ] || flock "$lock" true; done # a killed player gives its lock back last
refused_for_ever "a batch whose run was stopped"
rm -r Scripts/logs/stop

make_batch 1,0,0 0
refused "has no more" "a batch without the material that is needed" -mode online -batch "$batch"
mkdir -p Scripts/logs/burned; cp Data/MKey-*.key $(ls Data/choicebits-P* 2> /dev/null) Scripts/logs/burned/
refused_for_ever "a batch that ran out"

# A changed byte in the first stored block of player 0: the player must refuse it, and the batch is dead
make_batch 40000,3000,60000 1000
# Keys of a run that failed stay refused, also after a clean run with other keys
if [ $((macs + ot)) != 0 ]; then
    mkdir -p Scripts/logs/now; cp Data/MKey-*.key $(ls Data/choicebits-P* 2> /dev/null) Scripts/logs/now/
    if [ $macs = 1 ]; then cp Scripts/logs/burned/MKey-* Data/; else cp Scripts/logs/burned/choicebits-P* Data/; fi
    refused "were used by an earlier run that did not end cleanly" "old keys that are put back" -mode offline -max 1,1,1
    cp Scripts/logs/now/* Data/
fi
rm -rf Scripts/logs/burned Scripts/logs/now
if [ -d Data/Material-P0-$batch ]; then dir=Data; else dir=$(dirname "$(find . -maxdepth 3 -type d -name "Material-P0-$batch" | head -1)"); fi
block=$(ls "$dir/Material-P0-$batch"/101-0-0-0-* 2> /dev/null)
if [ -n "$block" ]; then # only for file storage. Scripts/test-mock-material.sh checks that the MAC check finds a wrong share
    python2 -c 'import sys; f = open(sys.argv[1], "r+b"); f.seek(3); b = ord(f.read(1)); f.seek(3); f.write(chr(b ^ 1))' "$block"
    refused "a stored block was changed" "a changed block" -mode online -batch "$batch"
    refused_for_ever "a batch with a changed block"
else
    echo "skipped: a changed block (no file storage)"
fi

prog=Programs/test_private_input
./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
make_batch 1000,1000,1000 1000
online && grep -aq "product 42" Scripts/logs/t-0 && ok "private input from stored masks" || { bad "private input"; tail -n 5 Scripts/logs/t-0; }
grep -aqx "Offline run for this program: -mode offline -max 1,0,0 -maxI 1" Scripts/logs/t-0 && ok "one product and one input per player are counted once" || { bad "the report for one product"; grep -a "Offline run" Scripts/logs/t-0; }
prog=Programs/test_triple_lib
./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
refused "cannot be used with -mode online" "a program that makes and loads triples itself" -mode online -batch "$batch"
new_keys
prog=Programs/test_sfix

awk '{ l[NR] = $0 } END { l[NR - 1] = 1; for (i = 1; i <= NR; i++) print l[i] }' Scripts/logs/keys/NetworkData.txt > Data/NetworkData.txt
refused "add -mock-material" "a fake offline phase" -mode offline -max 1000,1000,1000 -maxI 1000
make_batch 20000,3000,60000 1000 -mock-material
refused "is mock material" "a mock batch without -mock-material" -mode online -batch "$batch"
online -mock-material && python2 Scripts/test-result.py test_sfix > /dev/null && ok "a mock batch with -mock-material" || bad "mock batch"
cp Scripts/logs/keys/NetworkData.txt Data/

# The material for sbit and sregint differs between sets with and without OT
prog=Programs/test_sregint
./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
if [ $ot = 0 ]; then
    make_batch 1000,1000,1000 1000 "-mod2 20000 -dabits 10000"
    online && python2 Scripts/test-result.py test_sregint > /dev/null && ok "sregint from stored mod-2 triples and daBits" || bad "sregint online"
    make_batch 1000,1000,1000 1000 "-mod2 20000"
    refused "has no more daBits" "sregint without stored daBits" -mode online -batch "$batch"
else
    refused "is for sets without OT" "-mod2 on a set with OT" -mode offline -mod2 10
    refused "there is no circuit 99" "a circuit that does not exist" -mode offline -circuits 99:1
    make_batch 1000,1000,20000 1000 "-dabits 10000 -abits 60000 -aands 60000 -circuits 0:40,1:160,2:40,3:40,4:40,5:160,6:160,7:100"
    online && python2 Scripts/test-result.py test_sregint > /dev/null && ok "sregint from stored circuits, AND triples and daBits" || { bad "sregint online"; tail -n 3 Scripts/logs/t-*; }
    prog=Programs/test_stored_bits # two threads
    ./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
    make_batch 1000,1000,20000 1000 "-abits 5000 -aands 5000 -circuits 66001:20"
    for what in "bits (OT)" "AND triples (OT)" "garbled circuits of number 66001"; do in_batch "$what"; done > Scripts/logs/before
    online && [ "$(grep -ac "stored bits: right" Scripts/logs/t-0)" = 2 ] && ok "random bits, ANDs and circuit 66001 on two threads" || { bad "stored bits on two threads"; tail -n 5 Scripts/logs/t-*; }
    for what in "bits (OT)" "AND triples (OT)" "garbled circuits of number 66001"; do in_batch "$what"; done > Scripts/logs/after
    [ "$(wc -l < Scripts/logs/before)" = 6 ] && [ -z "$(grep -Fxf Scripts/logs/before Scripts/logs/after)" ] && ok "both threads took each kind from the batch" || { bad "the batch did not get smaller"; cat Scripts/logs/before Scripts/logs/after; }
    want="-mode offline -max 0,0,0 -maxI 0 -abits 129 -aands 65 -circuits 66001:2" # by hand: 2 sregint and 1 sbit; 64 + 1 ANDs
    grep -aqx "Offline run for this program: $want" Scripts/logs/t-0 && ok "the report of what was used" || { bad "the report of what was used"; grep -a "Offline run" Scripts/logs/t-0; }
    prog=Programs/test_loaded_circuit # LOADGC and EGC
    ./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
    make_batch 1,1,1 0 "-circuits 66001:2"
    online && grep -aq "loaded circuits: right" Scripts/logs/t-0 && grep -aqx "Offline run for this program: .* -circuits 66001:2" Scripts/logs/t-0 && ok "LOADGC takes circuits from the batch" || { bad "LOADGC and EGC"; tail -n 5 Scripts/logs/t-*; }
    prog=Programs/test_sregint
    refused "each number once" "a negative number of circuits" -mode offline -circuits 7:-1
    cp Data/choicebits-P0 Scripts/logs/; sed -i '1{s/0/x/;s/1/0/;s/x/1/}' Data/choicebits-P0
    refused "was not made by this player with the MAC keys" "a batch made under other choice bits" -mode online -batch "$batch"
    mv Scripts/logs/choicebits-P0 Data/
    for ((i = 0; i < players; i++)); do : > Data/choicebits-P$i; done
    refused "is missing or empty: a batch needs the choice bits" "an online run without choice bits" -mode online -batch "$batch"
    make_batch 1000,1000,20000 1000 "-dabits 1000 -abits 10000 -aands 20000"
    [ "$(grep -c '^[01]$' Data/choicebits-P0)" = 128 ] && ok "an offline run makes choice bits when there are none" || bad "choice bits were not made"
    refused "has no more garbled circuits" "sregint without stored circuits" -mode online -batch "$batch"
fi
# Shuffles that the players make
prog=Programs/test_permutation_stored
new_keys # the check before this stopped a run with the old ones
./compile.sh -O3 $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
shuffles=$(sed -n 's/^STORED SHUFFLES: //p' Scripts/logs/compile)
right() { grep -aq "ALL CHECKS DONE" Scripts/logs/t-0 && ! grep -aq FAILURE Scripts/logs/t-0; }
refused "shuffles are for 2 to 65536 elements" "a shuffle of one element" -mode offline -shuffles 1:1
FIRST="-shuffles 4:2" refused "has other settings" "players that want different numbers of shuffles" -mode offline -shuffles 4:1
if [ "$(sed -n 2p Data/SharingData.txt)" = 0 ]; then triples=10000; else triples=80000; fi # fewer and smaller shuffles with FHE
LIMIT=2700 make_batch $triples,1,1 0 "$shuffles"
LIMIT=900 online && right && ok "shuffles of an offline run: $shuffles" || { bad "test_permutation_stored"; tail -n 5 Scripts/logs/t-*; }
grep -aq "^Offline run for this program: .*$shuffles\$" Scripts/logs/t-0 && ok "the report of the shuffles that were used" || { bad "the report of the shuffles"; grep -a "Offline run" Scripts/logs/t-0; }
grep -aq "input masks" Scripts/logs/t-0 && bad "stored shuffles took input masks" || ok "stored shuffles take no input masks"
refused "has no more shuffles" "a second run with the same shuffles" -mode online -batch "$batch"
new_keys
LIMIT=900 refused "stored shuffles come from a batch" "a stored shuffle in the normal mode"
# DPF items that the players make
if [ "$(sed -n 2p Data/SharingData.txt)" = 0 ] && [ $players = 2 ]; then
    prog=Programs/test_dpf # two threads
    new_keys # the check before this stopped a run with the old ones
    ./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
    right() { grep -aqE 'DPF: 0 wrong of [1-9]' Scripts/logs/t-0 && ! grep -aq FAILURE Scripts/logs/t-0; }
    dpfs="-dpfs 1:150,2:10,3:350,4:2720,5:20,7:30,8:130,10:10"
    refused "the players can make items of 1 to 10 bits" "DPF items of 11 bits" -mode offline -dpfs 11:1
    FIRST="-dpf-masks 2" refused "has other settings" "players that want different numbers of DPF masks" -mode offline -dpf-masks 1
    LIMIT=2700 make_batch 20000,1,1 0 "$dpfs -dpf-masks 720" # the players need about 70,000 triples for these items
    online && right && ok "lookups, writes and comparisons with DPF items of the players" || { bad "test_dpf"; tail -n 5 Scripts/logs/t-*; }
    enough=$(sed -n 's/^Offline run for this program: //p' Scripts/logs/t-0)
    LIMIT=2700 run $enough && batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' Scripts/logs/t-0) && online && right && ok "the printed options make enough: $enough" || { bad "the printed options: $enough"; tail -n 5 Scripts/logs/t-*; }
    make_batch 20000,1,1 0 "-dpfs 1:1 -dpf-masks 700"
    refused "has no more DPF items" "too few DPF items" -mode online -batch "$batch"
else
    new_keys # as above
    refused "are for two players with full threshold" "DPF items on this set" -mode offline -dpfs 4:1
fi
[ $fails = 0 ] && echo "offline and online: all passed"
exit $((fails > 0))
