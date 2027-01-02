#!/bin/bash
# Checks Test/Mock-Material: programs give the right results on its material, and every kind of wrong share stops the run.
# Needs a build with every test switch of src/config.h at 0 and a test set in Data/ (FANNG_SET).
set -u
cd "$(dirname "$0")/.."
export PYTHONPATH=.
fails=0
players=$(sed -n 2p Data/NetworkData.txt)
ok() { echo "ok: $1"; }
bad() { echo "FAIL: $1"; fails=$((fails + 1)); tail -n 4 Scripts/logs/t-*; }
if ls Data/MaterialKey-*.in-use Data/MaterialKey-*.burned > /dev/null 2>&1; then echo "Data/ remembers keys of a failed run, and this test would delete that: use a fresh container"; exit 1; fi
make -s -C Test Mock-Material.x > /dev/null || exit 1
mkdir -p Scripts/logs/keys; cp Data/MKey-*.key $(ls Data/choicebits-P* 2> /dev/null) Scripts/logs/keys/
trap 'cp Scripts/logs/keys/* Data/; rm -rf Scripts/logs/keys' EXIT

# try <program> <options of Mock-Material>: deals the material and runs the program on it
try() {
    local prog=Programs/$1 pids=() rc=0 i batch; shift
    rm -f Scripts/logs/t-* Data/MaterialKey-*.in-use Data/MaterialKey-*.burned # the keys are test keys: a failed check may show them
    ./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
    ./Test/Mock-Material.x "$@" > Scripts/logs/mock 2>&1 || { tail -n 3 Scripts/logs/mock; exit 1; }
    batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' Scripts/logs/mock | head -1)
    for ((i = 0; i < players; i++)); do
        timeout -k 5 "${LIMIT:-100}" ./Player.x -mode online -batch "$batch" -mock-material $i $prog > Scripts/logs/t-$i 2>&1 <<< $((6 + i)) & pids+=($!)
    done
    for p in "${pids[@]}"; do wait "$p" || rc=$?; done
    return $rc
}
# stops <type> <program> <options>: a wrong share of this type stops the run, and a check of the shares finds it, not a crash or a limit
stops() {
    local type=$1 rc=0 why; shift
    try "$@" -corrupt $type || rc=$?
    # When two threads stop at the same moment, the log has only the name of the error
    why=$(grep -aho 'Mac Fail\|the two players hold different DPF items\|Hash Fail\|Problem in OT generation\|Circuit evaluation problem\|instance of .mac_fail\|instance of .hash_fail\|instance of .OT_error\|instance of .circuit_eval_error' Scripts/logs/t-* | sort -u | head -1)
    if [ $rc = 0 ]; then bad "wrong $type were accepted"
    elif [ -z "$why" ]; then bad "wrong $type: stopped for another reason"
    else ok "wrong $type stop the run: $why"; fi
}

sfix="test_sfix -max 24000,100,42000"
opened="test_opened_material -max 1,1,1 -dabits 1"
input="test_private_input -max 100,100,100 -maxI 100"
try $sfix && python2 Scripts/test-result.py test_sfix > /dev/null && ok "test_sfix" || bad "test_sfix"
try $input && grep -aq "product 42" Scripts/logs/t-0 && ok "test_private_input" || bad "test_private_input"
try $opened && grep -aq "product 15" Scripts/logs/t-0 && grep -aq "square 9" Scripts/logs/t-0 && grep -aq "bit 0, halves of the daBit differ: 0" Scripts/logs/t-0 && ok "test_opened_material" || bad "test_opened_material"
for type in triples triples-a triples-b squares bits dabits dabits-2; do stops $type $opened; done
stops masks $input
if [ -e Data/SharingData2.txt ]; then # without OT
    sregint="test_sregint -max 1000,1000,1000 -maxI 100 -mod2 20000 -dabits 10000"
    types="mod2 mod2-a mod2-b"
else
    sregint="test_sregint -max 1000,1000,20000 -maxI 100 -dabits 10000 -abits 60000 -aands 60000 -circuits 0:40,1:160,2:40,3:40,4:40,5:160,6:160,7:100"
    types=""
    stored="test_stored_bits -threads 2 -abits 129 -aands 65 -circuits 66001:2" # the exact amounts
    try $stored && [ "$(grep -ac "stored bits: right" Scripts/logs/t-0)" = 2 ] && ok "test_stored_bits" || bad "test_stored_bits"
    for type in abits aands aands-a aands-b circuits; do stops $type $stored; done
fi
try $sregint && python2 Scripts/test-result.py test_sregint > /dev/null && ok "test_sregint" || bad "test_sregint"
for type in $types; do stops $type $sregint; done
./compile.sh -O3 Programs/test_permutation_stored > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
shuffles="test_permutation_stored -max 80000,1,1 $(sed -n 's/^STORED SHUFFLES: //p' Scripts/logs/compile)"
LIMIT=900 try $shuffles && grep -aq "ALL CHECKS DONE" Scripts/logs/t-0 && ! grep -aq FAILURE Scripts/logs/t-0 && ok "test_permutation_stored" || bad "test_permutation_stored"
stops shuffles $shuffles
if [ "$(sed -n 2p Data/SharingData.txt)" = 0 ] && [ "$players" = 2 ]; then # full threshold: DPF items in key form
    dpf="test_dpf -threads 2 -max 20000,1,1 -dpfs 1:200,2:100,3:1000,4:5000,5:100,6:100,7:100,8:2000,10:100 -dpf-masks 1500"
    large="test_dpf_large -max 20000,1,1 -dpfs 12:2,13:3,20:2 -dpf-masks 7"
    right() { grep -aqE 'DPF: 0 wrong of [1-9]' Scripts/logs/t-0 && ! grep -aq FAILURE Scripts/logs/t-0; }
    try $dpf && right && ok "test_dpf" || bad "test_dpf"
    grep -aq "DPF: the opened numbers are masked" Scripts/logs/t-0 && ok "the opened numbers are masked" || bad "the opened numbers are not masked"
    LIMIT=300 try $large && right && ok "test_dpf_large" || bad "test_dpf_large"
    for type in dpfs dpfs-0 dpfs-place dpfs-seed dpf-masks; do stops $type $dpf; done
else
    ./compile.sh Programs/test_dpf 2>&1 | grep -q "dpf_lib is for two players with full threshold" && ok "dpf_lib refuses this set" || bad "dpf_lib on this set"
fi
rm -f Data/MaterialKey-*.in-use Data/MaterialKey-*.burned
[ $fails = 0 ] && echo "mock material: all passed"
