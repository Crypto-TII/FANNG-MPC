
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
      (set -o pipefail; ./$bin $i $params 2>&1 | tee -a Scripts/logs/$i) &
      pids+=($!)
    done
    last_player=$(($players - 1))
    >&2 echo Running ../$bin $last_player $params
    ./$bin $last_player $params >> Scripts/logs/$last_player 2>&1 || rc=1
    # the others may wait for the failed player for ever: stop them
    [ $rc = 0 ] || pkill -9 -u "$(id -u)" -x 'Player(Binary)?\.x' || true
    # every player's exit code counts, not only the last one's
    for p in "${pids[@]}"; do wait $p || rc=1; done
    return $rc
}
# Stop players left over from an earlier run: only this user's Player.x / PlayerBinary.x, never other users' processes.
pkill -9 -u "$(id -u)" -x 'Player(Binary)?\.x' || echo "no previous processes running"
sleep 0.5

declare -i players=$(sed -n 2p Data/NetworkData.txt)

#. Scripts/setup.sh
