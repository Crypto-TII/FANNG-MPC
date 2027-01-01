#!/bin/bash
# LeNet on a picture of a digit, the whole flow in one container (docker/standalone.Dockerfile):
#   docker compose run --rm demo-lenet [--full] [--corrupt] <picture>     a PNG or JPG, for example Auto-Test-Data/lenet/seven.png
# The default is a small LeNet: the same five layers with a picture of 14x14 and fewer outputs. --full runs LeNet for
# MNIST (32x32), which takes much longer. Sizes: TRIPLE_TYPES.LENET in Compiler/offline_triple_lib.py
# 1. Three dealers run FANNG-MPC and make one matrix triple for each of the five layers, out of their own offline phase.
# 2. The FANNG-MPC-Converter turns the dealers' shares into shares for two players.
# 3. The two players load the triples from MySQL and run LeNet. Player 0 gives the picture, player 1 the weights.
#    Only player 0 learns the ten scores.
# 4. The same network in plain Python must give the same scores, up to the error of the fixed-point numbers.
# --corrupt: one dealer changes its share of each triple. The exit code is then 3 if the MAC check stopped the players,
# and 1 for any other reason.
#
# docker/demo-lenet.sh does the same with each party in its own container. It calls the steps below one by one:
#   Scripts/demo-lenet.sh step <dealer|converter|player|check> <arguments>
set -euo pipefail
cd "$(dirname "$0")/.."
. Scripts/mysql-in-container.sh
DEALERS=Programs/matrix_triples_generation
PLAYERS=Programs/demo_lenet
export LENET=${LENET:-small}  # the programs and lenet-demo.py read it
WEIGHTS=Auto-Test-Data/lenet/weights-

compile() { # <program>: unless it is there
  [ -e "$1/${1##*/}-0.bc" ] || ./compile-new.sh "$1" > "$work/compile.log" 2>&1 || fail "compile $1" "$work/compile.log"
}

# --- The steps. A party runs in a folder with its own Data/

dealer() { # <number> <folder>: writes its shares of the triples and of the MAC key there
  local t answers= enough=60000 factories=2 first=777785
  if [ "$LENET" = full ]; then enough=448659 factories=4 first=777780; fi
  python2 Scripts/install-mac-key.py "$1" --new > /dev/null
  compile $DEALERS
  mkdir -p Data/lenet
  for ((t = first; t < first + 5; t++)); do answers+="o lenet/$t.txt "; done
  # Only triples are needed, and no OT
  ./Player.x -dOT -f $factories -max $enough,1,1 -maxI 1 "$1" $DEALERS <<< "$answers"
  cp Data/lenet/*.txt "Data/MKey-$1.key" "$2"
}

converter() { # <folder with dealer-<i>/> <folder for triples.sql and the players' MAC keys> [--corrupt]. MySQL must run
  (cd /opt/converter/MPCTo2PCConverter/proj && ubuntu python3 /opt/fanng/Scripts/mock-dealers.py \
    --set /opt/fanng/Auto-Test-Data/18 --shares "$1" --network "$LENET" --out "$2/triples.sql" --new-key "$2" ${3:-})
}

player() { # <number> <file with its MAC key> <picture, only player 0 needs it>
  python2 Scripts/install-mac-key.py "$1" --replace < "$2" > /dev/null
  # Every player opens both files, and the file of the other player is empty
  : > Data/picture.txt; : > Data/weights.txt
  if [ "$1" = 0 ]; then ubuntu python3 Scripts/lenet-demo.py picture "$3" Data/picture.txt
  else ubuntu python3 Scripts/lenet-demo.py weights "$WEIGHTS$LENET.i16" Data/weights.txt; fi
  compile $PLAYERS
  ./Player.x "$1" $PLAYERS <<< "i picture.txt i weights.txt"
}

check() { # <picture> <log of player 0>
  ubuntu python3 Scripts/lenet-demo.py picture "$1" "$work/picture.txt"
  ubuntu python3 Scripts/lenet-demo.py weights "$WEIGHTS$LENET.i16" "$work/weights.txt"
  ubuntu python3 Scripts/lenet-demo.py check "$work/picture.txt" "$work/weights.txt" "$2"
}

if [ "${1:-}" = step ]; then
  umask 022  # the folders for other parties are protected on the host
  if [ "$2" = converter ]; then new_mysql_password; start_mysql; fi
  shift; "$@"; exit
fi

# --- Everything in this container

CORRUPT=
LENET=small
while [[ ${1:-} = --* ]]; do
  case "$1" in --corrupt) CORRUPT=$1 ;; --full) LENET=full ;; *) break ;; esac
  shift
done
[ $# = 1 ] || { echo "usage: demo-lenet [--full] [--corrupt] <picture>" >&2; exit 2; }
picture=$1
[ -r "$picture" ] || picture=/pictures/$1  # docker-compose.yml mounts the folder of the repository there
[ -r "$picture" ] || { echo "$1 is not in the repository folder, or not readable for all users. For a picture in another folder, set LENET_PICTURES to that folder and give the name only" >&2; exit 2; }
ubuntu python3 Scripts/lenet-demo.py picture "$picture" "$work/test.txt" || fail "this is not a picture"
echo "This container holds the picture, the weights and the secrets of both players and of all dealers. It is only for a demo and tests: never use it with real data." >&2
ubuntu python3 Scripts/lenet-demo.py describe

party() { # <name> <test set>: a folder with its own keys; the rest of FANNG-MPC is shared
  local f
  mkdir -p "$work/$1/Data" "$work/$1/Cert-Store"
  for f in "$PWD"/*; do [ -e "$work/$1/${f##*/}" ] || ln -s "$f" "$work/$1/"; done
  (cd "$work/$1" && FANNG_SET=$2 docker/entrypoint.sh true 2> /dev/null)
}
in_party() { (cd "$work/$1"; shift; "$@"); }
all() { # waits for the processes in pids: fails if one failed, and then stops the others, which can wait for it for ever
  local rc=0 left=1 p
  while [ $left = 1 ]; do
    left=0; sleep 1
    for p in "${pids[@]}"; do
      if kill -0 "$p" 2> /dev/null; then left=1
      elif ! wait "$p" && [ $rc = 0 ]; then rc=1; sleep 5; pkill -9 -x PlayerBinary.x || true; fi
    done
  done
  return $rc
}
step() { echo "$1"; SECONDS=0; }
took() { echo "    done in $SECONDS seconds"; }
new_mysql_password

step "1/4 Three dealers make the matrix triples for LeNet with FANNG-MPC"
for i in 0 1 2; do party "dealer-$i" 19; mkdir -p "$work/shares/dealer-$i"; done
in_party dealer-0 compile $DEALERS  # once: the parties share Programs/
pids=()
for i in 0 1 2; do
  in_party "dealer-$i" dealer $i "$work/shares/dealer-$i" > "$work/dealer-$i.log" 2>&1 & pids+=($!)
done
all || fail "dealers" "$work"/dealer-[012].log
grep -a 'Produced a total of .* triples' "$work/dealer-0.log"
took

step "2/4 The converter turns the shares of the three dealers into shares for two players"
start_mysql
mkdir "$work/converted"
converter "$work/shares" "$work/converted" $CORRUPT > "$work/log" 2>&1 || fail "converter"
grep -a CONVERTER-RUN-OK "$work/log"
sql < "$work/converted/triples.sql"
took

step "3/4 Two players run LeNet on the picture"
for i in 0 1; do FANNG_STORAGE=mysql party "player-$i" 18; done
in_party player-0 compile $PLAYERS
pids=()
for i in 0 1; do
  in_party "player-$i" player $i "$work/converted/MKey-$i.key" "$picture" > "$work/player-$i.log" 2>&1 & pids+=($!)
done
if ! all; then
  # The MAC check when the triples are loaded has a message of its own (check_same_rows in src/Processor/Processor.cpp)
  if [ -n "$CORRUPT" ] && grep -aq 'Mac Fail\|shares made with another MAC key' "$work"/player-[01].log && ! grep -aq 'SCORE 0 *-\?[0-9]' "$work/player-0.log"; then
    echo "The MAC check stopped the players before a score was opened, as it must with --corrupt"; exit 3
  fi
  fail "players" "$work"/player-[01].log
fi
[ -z "$CORRUPT" ] || fail "the triples are wrong, but the run ended well"
[ "$(echo 'SELECT COUNT(*) FROM share;' | sql)" = 0 ] || fail "used triples are still in the share table"
took

step "4/4 The same network in plain Python, on the same picture"
check "$picture" "$work/player-0.log"
