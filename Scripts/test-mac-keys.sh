#!/bin/bash
# Checks what -mode all does with the keys in Data/ after a run that did not end cleanly.
#   Sets with MACs (18) or only OT (4): the next start refuses the keys, until every player has new ones.
#   Other sets (1): nothing is refused.
# Needs a test set in Data/ (FANNG_SET); any build will do. It switches to the fake offline phase, which takes seconds:
# with REAL_OFFLINE=1 every run on set 18 takes minutes.
set -u
cd "$(dirname "$0")/.."
fails=0
players=$(sed -n 2p Data/NetworkData.txt); last=$((players - 1))
prog=Programs/test_kept_secret
if grep -q '[1-9]' Data/MKey-0.key; then macs=1; else macs=0; fi
if [ $macs = 1 ] || [ ! -e Data/SharingData2.txt ]; then guarded=1; else guarded=0; fi
key=MKey-0.key; [ $macs = 1 ] || key=choicebits-P0 # a key that failed runs end
ok() { echo "ok: $1"; }
bad() { echo "FAIL: $1"; fails=$((fails + 1)); tail -n 4 Scripts/logs/t-*; }

# run <options>: all players. Player 0 also gets the options in FIRST and runs FIRST_PROG. rc is not 0 when one of them fails
run() {
    local pids=() rc=0 i
    rm -f Scripts/logs/t-*
    for ((i = 0; i < players; i++)); do timeout -k 5 "${LIMIT:-900}" ./Player.x $([ $i = 0 ] && echo "${FIRST:-}") "$@" $i $([ $i = 0 ] && echo "${FIRST_PROG:-$prog}" || echo $prog) > Scripts/logs/t-$i 2>&1 & pids+=($!); done
    for p in "${pids[@]}"; do wait "$p" || rc=1; done
    return $rc
}
kept() { grep -aq "kept secret $1\$" Scripts/logs/t-0; }
# refused <what> <player>...: the next start stops. These players refuse their keys and name the command; the others say who stopped
refused() {
    local what=$1 i why; shift
    if run; then bad "$what (it ran)"; return; fi
    for ((i = 0; i < players; i++)); do
        why="cannot start: see its own message"
        [[ " $* " != *" $i "* ]] || why="in Data/ did not end cleanly.*install-mac-key.py $i --new"
        grep -aq "$why" Scripts/logs/t-$i || { bad "$what (player $i does not say: $why)"; return; }
    done
    ok "$what"
}
# differs <what> <setting>: all players see that a setting is not the same everywhere, before the keys are in use
differs() {
    if run; then bad "$1 (it ran)"; elif [ -n "$(grep -aL "has other settings: '$2" Scripts/logs/t-*)" ]; then bad "$1: not every player saw it"
    elif ls Data/MaterialKey-*.in-use > /dev/null 2>&1; then bad "$1: the keys are marked"; else ok "$1 stop the run, and the keys stay good"; fi
}
new_keys() { for i in "$@"; do python2 Scripts/install-mac-key.py $i --new > Scripts/logs/new-keys || { cat Scripts/logs/new-keys; exit 1; }; done; }
all=$(seq 0 $last)

if ls Data/MaterialKey-*.in-use Data/MaterialKey-*.burned > /dev/null 2>&1; then echo "Data/ remembers keys of a failed run: use a fresh container"; exit 1; fi
mkdir -p Scripts/logs
if [ -z "${REAL_OFFLINE:-}" ]; then
    cp Data/NetworkData.txt Scripts/logs/network; trap 'cp Scripts/logs/network Data/NetworkData.txt' EXIT
    awk '{ l[NR] = $0 } END { l[NR - 1] = l[NR] = 1; for (i = 1; i <= NR; i++) print l[i] }' Scripts/logs/network > Data/NetworkData.txt
fi
./compile.sh $prog > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }

LIMIT=60 run -min 0,100001,0 || true
grep -aq "for the squares can never be reached" Scripts/logs/t-0 && ! ls Data/MaterialKey-*.in-use > /dev/null 2>&1 && ok "a -min above the limit is refused" || bad "a -min above the limit"
run && kept 0 && ok "a first run" || bad "a first run"
[ ! -e Data/$key ] || cp Data/$key Scripts/logs/first.key
run -memory old && kept 42 && { [ $guarded = 0 ] || cmp -s Data/$key Scripts/logs/first.key; } && ok "a second run with the same keys" || bad "a second run with the same keys"
if ls Data/MaterialKey-*.in-use > /dev/null 2>&1; then bad "a clean run left a mark"; fi
if [ $guarded = 1 ]; then
    other=Programs/test_kept_secret_other; mkdir -p $other
    (cat $prog/*.mpc; echo "print_ln('one more line')") > $other/test_kept_secret_other.mpc
    ./compile.sh $other > Scripts/logs/compile 2>&1 || { tail Scripts/logs/compile; exit 1; }
    FIRST_PROG=$other differs "other programs" program
    rm -r $other
    FIRST="-memory old" differs "other -memory options" memory
fi

# Player 0 changes its MAC share, or its share, of the secret: the last bytes of the shares. With MACs a line follows them
python2 -c 'f = open("Data/Memory-P0", "r+b"); f.seek(-200, 2); t = f.read(); n = t.rfind("MAC keys "); at = (n - len(t) if n >= 0 else 0) - 8
f.seek(at, 2); b = ord(f.read(1)); f.seek(at, 2); f.write(chr(b ^ 1))'
if run -memory old; then bad "a changed share was accepted"
elif grep -aq "Mac Fail\|Hash Fail$([ $macs = 1 ] || echo '\|Some value is wrong')" Scripts/logs/t-*; then ok "a changed share stops the run"; else bad "a changed share: other error"; fi
if [ $guarded = 1 ]; then
    refused "after a failed check no player starts with the old keys" $all
    new_keys 0
    refused "one player without new keys stops all" $(seq 1 $last)
    new_keys $(seq 1 $last)
fi
run && kept 0 && ok "a run after it" || bad "a run after it"

# Player 1 is killed as soon as all are connected. The others lose the connection and stop
rm -f Scripts/logs/t-* # the log of the last run has the line below too
LIMIT=300 run & runs=$!
until grep -aqs "All connections now done" Scripts/logs/t-1; do sleep 0.05; kill -0 $runs 2> /dev/null || break; done
pkill -9 -f "PlayerBinary.x 1 $prog"
wait $runs && bad "a player was killed, but the run ended well"
for lock in Data/MaterialKey-*.lock; do [ ! -e "$lock" ] || flock "$lock" true; done # a killed player gives its lock back last
if [ $guarded = 1 ]; then
    refused "after a killed run no player starts with the old keys" $all
    mkdir -p Scripts/logs/marks; cp Data/MaterialKey-*.in-use Scripts/logs/marks/
    rm -f Data/MaterialKey-*.in-use # for tests only, as in MD-Files/offline-online.md
    run && kept 0 && ok "a clean run after the marks are deleted" || bad "a clean run after the marks are deleted"
    mv Scripts/logs/marks/* Data/ # the checks below need them
    rmdir Scripts/logs/marks # the next test deletes only files here
    if [ $macs = 0 ] || [ "$(wc -w < Data/MKey-0.key)" != 1 ]; then new_keys $all; else for i in $all; do echo $((1000000 + RANDOM)) | python2 Scripts/install-mac-key.py $i --replace > Scripts/logs/new-keys || { cat Scripts/logs/new-keys; exit 1; }; done; fi
    exec 9> Data/MaterialKey-0.lock; flock 9 # as a run that is going on
    if run; then bad "two runs at the same time"; elif grep -aq "another run of this player" Scripts/logs/t-0; then ok "a second run at the same time is refused"; else bad "two runs at the same time: other error"; fi
    exec 9>&-
fi
run && kept 0 && ok "a run after it$([ $guarded = 0 ] || echo ", with new keys")" || bad "a run after it"
if [ $guarded = 1 ]; then
    cp Data/$key Scripts/logs/now.key; cp Scripts/logs/first.key Data/$key
    if run; then bad "old keys that are put back were accepted"; elif grep -aq "were used by an earlier run that did not end cleanly" Scripts/logs/t-0; then ok "old keys that are put back are refused"; else bad "old keys that are put back: other error"; fi
    cp Scripts/logs/now.key Data/$key
elif ls Data/MaterialKey-* > /dev/null 2>&1; then bad "files about keys on a set without MACs and OT"
fi
rm -f Scripts/logs/*.key
[ $fails = 0 ] && echo "MAC keys: all passed"
exit $((fails > 0))
