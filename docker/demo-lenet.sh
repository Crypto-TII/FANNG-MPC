#!/bin/bash
# LeNet on a picture of a digit with every party in its own container. What each step does: Scripts/demo-lenet.sh.
#   docker/demo-lenet.sh [--full] [--corrupt] <picture>
# Containers: three dealers, the converter (with a MySQL of its own), the players' MySQL, two players, and one that
# compares the result with plain Python. One image has the programs of all of them: docker compose build demo-lenet
# All containers run on this machine, and it can read the secrets of all parties: this is a demo too.
set -euo pipefail
CORRUPT=
LENET=small
while [[ ${1:-} = --* ]]; do
  case "$1" in --corrupt) CORRUPT=$1 ;; --full) LENET=full ;; *) break ;; esac
  shift
done
[ $# = 1 ] && [ -f "$1" ] || { echo "usage: docker/demo-lenet.sh [--full] [--corrupt] <picture>" >&2; exit 2; }
picture=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
cd "$(dirname "$0")/.."
export FANNG_IMAGE=${FANNG_LENET_IMAGE:-fanng-mpc:lenet} FANNG_STORAGE=mysql
MYSQL_ROOT_PASSWORD=$(od -An -N16 -tx1 /dev/urandom | tr -d ' \n'); export MYSQL_ROOT_PASSWORD
name=${FANNG_COMPOSE_PROJECT:-fanng-lenet}
dc() { docker compose -p "$name" --profile db --profile two-party "$@"; }
sql() { dc exec -T db sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot -N mpclib-database-test'; }
out=$(mktemp -d)  # only this user can enter it; the user of the containers writes in the folders inside
down() {
  docker rm -f -v "$name-dealer-0" "$name-dealer-1" "$name-dealer-2" "$name-converter" > /dev/null 2>&1 || true
  dc down -v --remove-orphans > /dev/null 2>&1 || true
  docker network rm "$name-dealers" > /dev/null 2>&1 || true
  rm -rf "$out"
}
fail() { echo "FAIL: $1" >&2; shift; tail -n 20 "$@" >&2 || true; exit 1; }
all() { # <container>...: waits for the processes in pids. When one fails, the others can wait for it for ever: stop them
  local rc=0 left=1 p
  while [ $left = 1 ]; do
    left=0; sleep 1
    for p in "${pids[@]}"; do
      if kill -0 "$p" 2> /dev/null; then left=1
      elif ! wait "$p" && [ $rc = 0 ]; then rc=1; sleep 5; docker rm -f "$@" > /dev/null 2>&1 || true; fi
    done
  done
  return $rc
}
step() { echo "$1"; SECONDS=0; }
took() { echo "    done in $SECONDS seconds"; }
trap down EXIT
mkdir "$out/shares" "$out/converted"
mkdir "$out"/shares/dealer-{0,1,2}
chmod 777 "$out/converted" "$out"/shares/dealer-*
run="docker run --rm --platform linux/amd64 -e LENET=$LENET --entrypoint docker/entrypoint.sh"

$run --network none "$FANNG_IMAGE" bash -c 'env -u LD_LIBRARY_PATH python3 Scripts/lenet-demo.py describe'

step "1/4 Three dealers, one container each, make the matrix triples for LeNet with FANNG-MPC"
docker network create --internal "$name-dealers" > /dev/null
pids=()
for i in 0 1 2; do
  $run --name "$name-dealer-$i" --network "$name-dealers" --network-alias "d$i" -e FANNG_SET=19 -e 'FANNG_HOSTS=d0 d1 d2' \
    -v "$out/shares/dealer-$i:/out" "$FANNG_IMAGE" Scripts/demo-lenet.sh step dealer $i /out > "$out/dealer-$i.log" 2>&1 < /dev/null & pids+=($!)
done
all "$name"-dealer-{0,1,2} || fail "dealers" "$out"/dealer-[012].log
grep -a 'Produced a total of .* triples' "$out/dealer-0.log"
took

step "2/4 The converter, in its own container, turns the shares of the dealers into shares for two players"
$run --name "$name-converter" --network none --sysctl net.ipv6.conf.all.disable_ipv6=0 --tmpfs /tmp \
  -v "$out/shares:/shares:ro" -v "$out/converted:/converted" \
  "$FANNG_IMAGE" Scripts/demo-lenet.sh step converter /shares /converted $CORRUPT > "$out/converter.log" 2>&1 < /dev/null || fail "converter" "$out/converter.log"
grep -a CONVERTER-RUN-OK "$out/converter.log"
dc up -d --wait db > "$out/db.log" 2>&1 || fail "the players' MySQL" "$out/db.log"
sql < "$out/converted/triples.sql"
took

step "3/4 Two players, one container each, run LeNet on the picture"
pids=()
for i in 0 1; do
  mounts=(-v "$out/converted/MKey-$i.key:/in/key:ro")
  if [ $i = 0 ]; then mounts+=(-v "$picture:/in/picture:ro"); fi
  dc run --rm -T --use-aliases -e LENET=$LENET --name "$name-player-$i" --entrypoint docker/entrypoint.sh "${mounts[@]}" \
    p$i Scripts/demo-lenet.sh step player $i /in/key /in/picture > "$out/player-$i.log" 2>&1 < /dev/null & pids+=($!)
done
if ! all "$name"-player-{0,1}; then
  # The MAC check when the triples are loaded has a message of its own (check_same_rows in src/Processor/Processor.cpp)
  if [ -n "$CORRUPT" ] && grep -aq 'Mac Fail\|shares made with another MAC key' "$out"/player-[01].log && ! grep -aq 'SCORE 0 *-\?[0-9]' "$out/player-0.log"; then
    echo "The MAC check stopped the players before a score was opened, as it must with --corrupt"; exit 3
  fi
  fail "players" "$out"/player-[01].log
fi
[ -z "$CORRUPT" ] || fail "the triples are wrong, but the run ended well" "$out/player-0.log"
[ "$(echo 'SELECT COUNT(*) FROM share;' | sql)" = 0 ] || fail "used triples are still in the share table" "$out/player-0.log"
took

step "4/4 The same network in plain Python, on the same picture"
chmod a+r "$out/player-0.log"
$run --network none -v "$picture:/in/picture:ro" -v "$out/player-0.log:/in/log:ro" "$FANNG_IMAGE" \
  Scripts/demo-lenet.sh step check /in/picture /in/log
