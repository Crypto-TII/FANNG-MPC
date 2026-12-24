#!/bin/bash
# Makes offline material in one run, then runs a program that only uses that material.
#   Scripts/offline-online.sh <triples,squares,bits> <input masks> Programs/<name>
# Compile the program first. The set in Data/ decides the players and the kind of sharing; the build needs every
# test switch of src/config.h at 0. OFFLINE_FLAGS and ONLINE_FLAGS add options for Player.x, for example -mock-material.
# The output of player i is in Scripts/logs/offline-<i> and, as for run-online.sh, Scripts/logs/<i>.
set -u
cd "$(dirname "$0")/.."
max=$1; masks=$2; prog=$3
players=$(sed -n 2p Data/NetworkData.txt)
mkdir -p Scripts/logs

# all <log prefix> <options>: runs every player, fails when one of them fails
all() {
    local prefix=$1 pids=() rc=0 i; shift
    for ((i = 0; i < players; i++)); do
        ./Player.x "$@" "$i" "$prog" > "Scripts/logs/$prefix$i" 2>&1 & pids+=($!)
    done
    for p in "${pids[@]}"; do wait "$p" || rc=1; done
    return $rc
}

rm -f Scripts/logs/offline-* Scripts/logs/[0-9]*
all offline- -mode offline -max "$max" -maxI "$masks" ${OFFLINE_FLAGS:-} || { echo "offline run failed"; tail -n 5 Scripts/logs/offline-*; exit 1; }
batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' Scripts/logs/offline-0)
echo "offline run done, batch $batch"
all "" -mode online -batch "$batch" ${ONLINE_FLAGS:-} || { echo "online run failed"; tail -n 5 Scripts/logs/[0-9]*; exit 1; }
sed -n '/^Batch .* can be used again/,/^Total Time/p' Scripts/logs/0
