
# get_answers_for "<answers>" <player>: the answers with P<player>- in front of every .txt file name
get_answers_for() {
    local out=() a dir
    for a in $1; do
      if [[ $a == *.txt* ]]; then
        dir=; [[ $a != */* ]] || dir=${a%/*}/
        a="${dir}P$2-${a##*/}"
      fi
      out+=("$a")
    done
    echo "${out[*]}"
}

# run_one <player> <bin> <params...>: with PLAYER_ANSWERS set, its answers are the player's input
run_one() {
    local i=$1 bin=$2
    shift 2
    if [ -n "$PLAYER_ANSWERS" ]; then
      get_answers_for "$PLAYER_ANSWERS" $i | ./$bin $i "$@"
    else
      ./$bin $i "$@"
    fi
}

run_player() {
    bin=$1
    shift
    if ! test -e Scripts/logs; then
        mkdir Scripts/logs
    fi
    params="-f 1 $*"
    rem=$(($players - 2))
    local pids=() rc=0
    for i in $(seq 0 $rem); do
      echo "trying with player $i"
      >&2 echo Running ../$bin $i $params
      (set -o pipefail; run_one $i $bin $params 2>&1 | tee -a Scripts/logs/$i) &
      pids+=($!)
    done
    last_player=$(($players - 1))
    >&2 echo Running ../$bin $last_player $params
    run_one $last_player $bin $params >> Scripts/logs/$last_player 2>&1 || rc=1
    # the others may wait for the failed player for ever: stop them
    [ $rc = 0 ] || pkill -9 -u "$(id -u)" -x 'Player(Binary)?\.x' || true
    # every player's exit code counts, not only the last one's
    for p in "${pids[@]}"; do wait $p || rc=1; done
    return $rc
}
# Stop players left over from an earlier run: only this user's Player.x / PlayerBinary.x, never other users' processes.
pkill -9 -u "$(id -u)" -x 'Player(Binary)?\.x' || echo "no previous processes running"
sleep 0.5

# The test scripts set NEW_KEYS=1. On sets with MACs or OT a test that was stopped has ended its keys; the next test must
# not fail for that, so it gets new ones. Without NEW_KEYS the players refuse to start and say what to do.
if [ -n "$NEW_KEYS" ]; then
    for mark in Data/MaterialKey-*.in-use; do
      [ -e "$mark" ] || continue
      python2 $HERE/install-mac-key.py "${mark//[!0-9]/}" --new
    done
fi

declare -i players=$(sed -n 2p Data/NetworkData.txt)

#. Scripts/setup.sh
