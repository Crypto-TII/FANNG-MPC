#!/bin/bash
# FANNG-MPC test cases, one command each (run from the repository root, Docker only):
#   docker/run-case.sh C1   one container, set 1 (3 parties, Shamir): the test programs of Scripts/test.sh, then unit and asm
#   docker/run-case.sh C2   one container, set 18 (2 parties): matrix triples from the mock converter
#   docker/run-case.sh C3   two containers, set 18: test_array
#   docker/run-case.sh C4   two containers, set 18: matrix triples from the mock converter
#   docker/run-case.sh C5   two containers, set 18: matrix triples from the real converter (docker/converter.Dockerfile)
#   docker/run-case.sh C6   one container + MySQL: Scripts/test_DB.sh
#   docker/run-case.sh C7   two containers, set 18: online runs on mock material, stored in MySQL and in files
#   docker/run-case.sh C8   two containers, set 18: an offline run, then online runs in new containers, MySQL and files;
#                           then one container: what the normal mode does with the keys after a failed run
#   docker/run-case.sh C9   two containers, set 18: an offline run, then an online run with triples from the real converter
#                           (or the mock one: FANNG_MOCK_CONVERTER=1), all under a fresh dealer key
#   docker/run-case.sh C10  one container with everything (docker/standalone.Dockerfile), set 18: triples from the real converter,
#                           the triple check, then a convolution with ReLU (Scripts/demo-converter.sh)
#   docker/run-case.sh C11  one container, set 18, in part also 19 and 20: a player that changes its keys between two runs learns no secret of the first
#                           one; the demo of ePrint 2026/2533 and more (Scripts/test-one-mac-key.sh), the last part with MySQL
# C1 runs only the programs you name: docker/run-case.sh C1 "test_array test_sfix unit asm"
# Add --corrupt to C2, C4, C5, C9 or C10 to make the first triple of each type wrong, to C7 or C8 to change stored material:
# the case must then fail: it exits with 3 if the right check stopped the run, and with 1 for any other reason.
# The log of a case, and of each program of C1 that fails, stays in ${TMPDIR:-/tmp}/fanng-<case>*.
# Images: FANNG_IMAGE (default fanng-mpc:testmode) and, for C2, C4 and C5, FANNG_CHECK_IMAGE
# (default fanng-mpc:check, built with EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0");
# for C7 to C9 FANNG_STRICT_IMAGE (default fanng-mpc:strict, every test switch at 0: see MD-Files/security-settings.md);
# for C5 and C9 also CONVERTER_IMAGE (default fanng-converter:v0.1.0, from docker/converter.Dockerfile);
# for C11 only FANNG_FAULT_IMAGE (default fanng-mpc:fault, as the strict image but with -DFANNG_FAULT_INJECTION);
# for C10 only FANNG_STANDALONE_IMAGE (default fanng-mpc:standalone, from docker compose build demo-converter).
set -euo pipefail
cd "$(dirname "$0")/.."
CASE=${1:?usage: docker/run-case.sh C1|C2|C3|C4|C5|C6|C7|C8|C9|C10|C11 [--corrupt | "programs of C1"]}
MOCK_ARGS=${2:-}
export FANNG_IMAGE=${FANNG_IMAGE:-fanng-mpc:testmode}
CHECK_IMAGE=${FANNG_CHECK_IMAGE:-fanng-mpc:check}
STRICT=${FANNG_STRICT_IMAGE:-fanng-mpc:strict}
PROGRAM=test_converter_triples
dc() { docker compose -p "${FANNG_COMPOSE_PROJECT:-fanng-case}" "$@"; }
sql() { dc --profile db exec -T db sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot -N mpclib-database-test'; }
CONV_DB=${FANNG_COMPOSE_PROJECT:-fanng-case}-converter-db
down() { dc --profile db --profile two-party down -v --remove-orphans >/dev/null 2>&1 || true; docker rm -f -v "$CONV_DB" >/dev/null 2>&1 || true
  docker volume rm "$CONV_DB-data0" "$CONV_DB-data1" >/dev/null 2>&1 || true
  if [ -n "${CONV_OUT:-}" ]; then rm -rf "$CONV_OUT"; fi; }
load_mock() {
  dc --profile db up -d --wait db
  echo 'DELETE FROM share;' | sql
  docker run --rm --entrypoint python2 "$CHECK_IMAGE" Scripts/mock-converter.py --set Auto-Test-Data/18 $MOCK_ARGS | sql
  echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"
}
# C5: mock dealers and the real converter on its own MySQL (empty root password, no network).
run_converter() {
  # Key shares are written here: only this user can enter CONV_OUT, the user of the container writes in the folder inside
  CONV_OUT=$(mktemp -d); local out=$CONV_OUT/out; mkdir "$out"; chmod 777 "$out"
  docker run -d --name "$CONV_DB" --network none --sysctl net.ipv6.conf.all.disable_ipv6=0 \
    -e MYSQL_ALLOW_EMPTY_PASSWORD=yes mysql:8.4@sha256:32e5836cf9530d670b55a27114f647c7d6bca27efacb87b47f83b41e7362c378 >/dev/null
  until docker exec "$CONV_DB" mysql -uroot -h127.0.0.1 -e 'SELECT 1' >/dev/null 2>&1; do sleep 2; done
  docker run --rm --network "container:$CONV_DB" -v "$PWD/Scripts:/fanng/Scripts:ro" \
    -v "$PWD/Auto-Test-Data/18:/fanng/set:ro" -v "$out:/out" "${CONVERTER_IMAGE:-fanng-converter:v0.1.0}" \
    timeout 600 python3 /fanng/Scripts/mock-dealers.py --set /fanng/set --out /out/triples.sql ${KEYS:+--new-key /out} $MOCK_ARGS
  dc --profile db up -d --wait db
  echo 'DELETE FROM share;' | sql
  sql < "$out/triples.sql"
  echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"
  docker rm -f -v "$CONV_DB" >/dev/null
  if [ -n "${KEYS:-}" ]; then cp "$out"/MKey-*.key "$KEYS"; fi
  rm -rf "$CONV_OUT"
}
LOG=${TMPDIR:-/tmp}/fanng-$CASE.log
rm -f "$LOG"
# A failed run. With --corrupt: exit with 3 if the triple check found wrong values.
failed_run() {
  if [ "$MOCK_ARGS" = --corrupt ] && grep -Eq 'triple type [0-9]+: [1-9][0-9]* wrong values' "$LOG"; then
    echo "CASE $CASE --corrupt: the triple check found the wrong triples, as it must"; exit 3
  fi
  echo "CASE $CASE FAILED"; exit 1
}
two_party_check() {
  FANNG_IMAGE=$CHECK_IMAGE FANNG_STORAGE=mysql FANNG_PROGRAM=$PROGRAM FANNG_NO_RESULT_CHECK=1 \
    dc --profile two-party up --abort-on-container-exit --exit-code-from p0 p0 p1 2>&1 | tee "$LOG" || failed_run
  grep -q CONVERTER-TRIPLES-OK "$LOG" || failed_run
  share_table_empty
}
share_table_empty() {
  local n; n=$(echo "SELECT COUNT(*) FROM share ${1:-};" | sql)
  [ "$n" = 0 ] || { echo "FAIL: $n rows left in the share table"; return 1; }
}

# --- Offline and online runs (C7 to C9). Data/ of player i is on a volume: its keys and choice bits stay between the runs
# players <log> <command>: both players run the command, each in a new container. In the command, $I is the player
players() {
  local log=$1 pids=() rc=0 i; shift
  for i in 0 1; do
    FANNG_IMAGE=$STRICT FANNG_STORAGE=${STORE-mysql} dc --profile two-party run --rm -T --use-aliases -e "I=$i" \
      -v "$CONV_DB-data$i:/opt/fanng/Data" "p$i" bash -c "$*" < /dev/null > "$log.$i" 2>&1 & pids+=($!)
  done
  for i in "${pids[@]}"; do wait "$i" || rc=1; done
  return $rc
}
must_fail() { # <text> <log> <command>: the run fails and a player gives the reason, with EACH both players
  local text=$1 log=$2; shift 2
  if players "$log" "$@"; then echo "FAIL: it ran, but should stop with: $text"; return 1; fi
  grep -aq "$text" "$log".[01] || { echo "FAIL: it stopped, but not with: $text"; tail -n 5 "$log".[01]; return 1; }
  if [ -n "${EACH:-}" ] && [ -n "$(grep -aL "$text" "$log".[01])" ]; then echo "FAIL: not both players said: $text"; tail -n 5 "$log".[01]; return 1; fi
  echo "stopped as it must: $text"
}
dealer_triples() { # new triples in the share table, new key shares in $KEYS
  rm -f "$KEYS"/*
  if [ -n "${FANNG_MOCK_CONVERTER:-}" ]; then
    dc --profile db up -d --wait db
    echo 'DELETE FROM share;' | sql
    docker run --rm --user "$(id -u):$(id -g)" -v "$KEYS:/keys" --entrypoint python2 "$STRICT" \
      Scripts/mock-converter.py --set Auto-Test-Data/18 --count 7 --new-key /keys $MOCK_ARGS | sql
  else
    MOCK_ARGS="--count 7 $MOCK_ARGS" run_converter
  fi
}
install_keys() { # after a run that failed, the choice bits must be new too: the next offline run fills the empty files
  local i
  for i in 0 1; do
    FANNG_IMAGE=$STRICT dc --profile two-party run --rm -T -v "$CONV_DB-data$i:/opt/fanng/Data" "p$i" \
      bash -c "python2 Scripts/install-mac-key.py $i --replace && : > Data/choicebits-P$i" < "$KEYS/MKey-$i.key"
  done
}
player() { echo "./compile-new.sh Programs/$PROGRAM > Data/compile.log 2>&1 && ./Player.x $* \$I Programs/$PROGRAM"; }
offline() {
  players "$LOG" "$(player -mode offline $1)" || { echo "FAIL: offline run"; tail -n 5 "$LOG".[01]; return 1; }
  batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' "$LOG.0")
  echo "offline run done"
}
online() { players "$LOG" "$(player -mode online -batch $batch $*)" || { echo "FAIL: online run"; tail -n 5 "$LOG".[01]; return 1; }; }

# C7 and C8. The amounts are more than Programs/test_stored_layer takes
LAYER="-max 1000,100,10000 -maxI 10 -dabits 2000 -abits 1000 -aands 1000 -circuits 0:2,3:2,7:20,66001:20"
in_player0() { # a command in a container with the data of player 0, and of player 1 in /data1
  FANNG_IMAGE=$STRICT FANNG_STORAGE=$STORE dc --profile two-party run --rm -T -v "$CONV_DB-data0:/opt/fanng/Data" -v "$CONV_DB-data1:/data1" \
    p0 bash -c "$1" < /dev/null
}
mock_batch() { # both players get a copy of Data/, with the keys of the other one: these are test keys
  # The first use of a volume at Data/ gives it to the user of the container
  FANNG_IMAGE=$STRICT dc --profile two-party run --rm -T -v "$CONV_DB-data1:/opt/fanng/Data" p1 true < /dev/null
  in_player0 "make -s -C Test Mock-Material.x > /dev/null && ./Test/Mock-Material.x $* && cp -a Data/. /data1/" > "$LOG" || { tail -n 5 "$LOG"; return 1; }
  batch=$(sed -n 's/^Batch \([0-9a-f]*\) is ready.*/\1/p' "$LOG" | head -1)
}
layer_online() { # <what> <options>
  local what=$1; shift
  online "$@"
  grep -aq STORED-LAYER-OK "$LOG.0"
  echo "$what: all values right, $(grep -a 'Total Time' "$LOG.0")"
}
mock_online() { # C7
  mock_batch "$LAYER"
  layer_online "mock material" -mock-material
  local used; used=$(sed -n 's/^Offline run for this program: //p' "$LOG.0")
  mock_batch "$used"
  layer_online "exactly what the first run used ($used)" -mock-material
  must_fail "has no more" "$LOG" "$(player -mode online -mock-material -batch $batch)"
}
offline_then_online() { # C8
  local i
  offline "$LAYER"
  layer_online "offline material in new containers"
  must_fail "has no more" "$LOG" "$(player -mode online -batch $batch)"
  EACH=1 must_fail "did not end cleanly" "$LOG" "$(player -mode online -batch $batch)"
  for i in 0 1; do # new keys
    python3 -c 'import secrets; print(secrets.randbits(120))' > "$KEYS/MKey-$i.key"
  done
  install_keys; offline "$LAYER"
  # Player 1 is killed as soon as it uses the batch
  if players "$LOG" "$(player -mode online -batch $batch) & if [ \$I = 1 ]; then until [ -e Data/MaterialKey-1.in-use ]; do sleep 0.01; done; pkill -9 -x PlayerBinary.x; fi; wait \$!"; then
    echo "FAIL: a player was killed, but the run ended well"; return 1
  fi
  EACH=1 must_fail "did not end cleanly" "$LOG" "$(player -mode online -batch $batch)"
}
stored_material() { # <function>: with both kinds of storage
  PROGRAM=test_stored_layer
  if [ -n "$MOCK_ARGS" ]; then # --corrupt, in files
    STORE=
    if [ "$CASE" = C7 ]; then
      mock_batch "$LAYER -corrupt circuits"
      must_fail "Circuit evaluation problem" "$LOG" "$(player -mode online -mock-material -batch $batch)"
    else
      offline "$LAYER"
      in_player0 "python2 -c 'import glob; f = open(glob.glob(\"Data/Material-P0-$batch/101-0-0-0-*\")[0], \"r+b\"); f.seek(3); b = ord(f.read(1)); f.seek(3); f.write(chr(b ^ 1))'"
      must_fail "a stored block was changed" "$LOG" "$(player -mode online -batch $batch)"
    fi
    exit 3 # a case with --corrupt fails
  fi
  for STORE in mysql ""; do
    echo "--- storage: ${STORE:-files}"
    down
    if [ -n "$STORE" ]; then dc --profile db up -d --wait db; fi
    "$1"
  done
}
share_rows() { echo "SELECT COUNT(*) FROM share WHERE CHANNEL = 777777;" | sql; } # the type that both programs use
converter_online() {
  local rows corrupt=$MOCK_ARGS small="-max 5000,1000,80000 -maxI 100 -dabits 20000 -circuits 66001:100,7:20"
  PROGRAM=test_converter_convolution # takes 1 of the 7 triples
  if [ -z "$corrupt" ]; then
    dealer_triples; offline "$small" # without the dealers' key: the shares do not fit
    must_fail "shares made with another MAC key" "$LOG" "$(player -mode online -batch $batch)"
  fi
  dealer_triples; install_keys; offline "$small"
  rows=$(share_rows)
  if [ -n "$corrupt" ]; then
    must_fail "^[1-9][0-9]* wrong values" "$LOG" "$(player -mode online -batch $batch)"
    # The program stopped after it had loaded the triple: it must be gone all the same
    [ "$(share_rows)" = $((rows / 7 * 6)) ] || { echo "FAIL: the triple of the failed run is still there"; return 1; }
    echo "the triple of the failed run is gone"
    exit 3 # a case with --corrupt fails
  fi
  online
  grep -aq CONVERTER-LAYER-OK "$LOG.0"
  echo "convolution and ReLU are right, $(grep -a 'Total Time' "$LOG.0")"
  [ "$(share_rows)" = $((rows / 7 * 6)) ] || { echo "FAIL: the used triple is still in the share table"; return 1; }
  PROGRAM=test_converter_triples_threads # two threads load 3 triples each at the same time
  offline "-max 1,1,1"; online
  # A wrong triple crashes the program. Its two OK lines can be mixed, so count what each thread took: 3 of both types
  [ "$(grep -ac "^  thread [01]: 3 matrix triples of type" "$LOG.0")" = 4 ] || { echo "FAIL: triples on two threads"; tail -n 5 "$LOG".[01]; return 1; }
  echo "two threads got different triples, all right"
  share_table_empty "WHERE CHANNEL = 777777"
  PROGRAM=test_converter_convolution # one thread: two that stop at once can garble the message
  must_fail "but 0 available" "$LOG" "$(player -mode online -batch $batch)" # used triples are gone
}
trap down EXIT
down

case "$CASE" in
  C1) # Every program of Scripts/test.sh, or those named in the second argument, one fresh container each, 10 minutes at most.
      # Skipped: it has 16 million instructions and takes more than 10 minutes (23 in our test, issue #25).
      skip=" test_math "
      only=" $MOCK_ARGS "
      fails=0
      # Each loop of Scripts/test.sh with its own options (the library loop needs -O3 -l).
      c1list=$(mktemp); trap 'rm -f "$c1list"; down' EXIT
      awk '/for test in/ {l=$0; sub(/.*for test in /,"",l); sub(/;.*/,"",l); next}
           l && /run_test \$test/ {o=$0; sub(/.*run_test \$test */,"",o); print o "|" l; l=""}
           /^[ \t]*run_test test_/ {print $3 "|" $2}' Scripts/test.sh > "$c1list"
      echo "|unit asm guide" >> "$c1list"  # the unit tests, the assembler check and the language guide: Scripts/test.sh unit, asm and guide
      for p in $only; do grep -Eq "[| ]$p( |\$)" "$c1list" || { echo "Scripts/test.sh does not run $p"; exit 1; }; done
      while IFS='|' read -r opts list; do for p in $list; do
        case "$only" in "  " | *" $p "*) ;; *) continue ;; esac
        case "$skip" in *" $p "*) echo "SKIP $p (#25)"; continue ;; esac
        n=${FANNG_COMPOSE_PROJECT:-fanng-case}-c1-$p; c1log=${LOG%.log}-$p.log
        if timeout -k 30 600 docker run --name "$n" -e FANNG_SET=1 "$FANNG_IMAGE" Scripts/test.sh "$p" $opts > "$c1log" 2>&1; then echo "PASS $p"; rm "$c1log"
        else
          echo "FAIL $p, all of it in $c1log:"; tail -30 "$c1log"; fails=$((fails + 1))
          docker cp "$n:/opt/fanng/Scripts/logs/." "${c1log%.log}-players" > /dev/null 2>&1 || true  # the output of each player
        fi
        docker rm -f "$n" > /dev/null 2>&1 || true
      done; done < "$c1list"
      [ "$fails" = 0 ] ;;
  C2) load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/$PROGRAM && Scripts/run-online.sh Programs/$PROGRAM && grep -q CONVERTER-TRIPLES-OK Scripts/logs/0" 2>&1 | tee "$LOG" || failed_run
      share_table_empty
      # the program takes 16 triples of the first type and 8 of the second
      MOCK_ARGS="--count 17" load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/test_matrix_triple_lib && Scripts/run-online.sh Programs/test_matrix_triple_lib \
         && grep -aq 'TESTS:' Scripts/logs/0 && ! grep -a FAILURE Scripts/logs/0" 2>&1 | tee -a "$LOG"
      # shuffles with permutation matrices: exactly the triples that the program takes
      MOCK_ARGS="--types 777770:52,777771:8" load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/test_converter_shuffles && Scripts/run-online.sh Programs/test_converter_shuffles \
         && grep -aq CONVERTER-SHUFFLES-OK Scripts/logs/0" 2>&1 | tee -a "$LOG"
      share_table_empty ;;
  C3) dc --profile two-party up --abort-on-container-exit --exit-code-from p0 p0 p1 2>&1 | tee "$LOG" ;;
  C4) load_mock; two_party_check ;;
  C5) run_converter; two_party_check ;;
  C6) dc --profile db run --rm fanng ./Scripts/test_DB.sh 2>&1 | tee "$LOG" ;;
  C7) stored_material mock_online ;;
  C8) KEYS=$(mktemp -d); trap 'rm -rf "$KEYS"; down' EXIT; stored_material offline_then_online
      echo "--- the keys in the normal mode"; docker run --rm -e FANNG_SET=18 "$STRICT" Scripts/test-mac-keys.sh ;;
  C9) KEYS=$(mktemp -d); trap 'rm -rf "$KEYS"; down' EXIT; converter_online ;;
  C10) dc run --rm -T demo-converter $MOCK_ARGS < /dev/null ;;
  C11) export FANNG_IMAGE=${FANNG_FAULT_IMAGE:-fanng-mpc:fault}
      docker run --rm -e FANNG_SET=18 "$FANNG_IMAGE" Scripts/test-one-mac-key.sh 2>&1 | tee "$LOG"
      for s in 19 20; do docker run --rm -e FANNG_SET=$s "$FANNG_IMAGE" Scripts/test-one-mac-key.sh memory shares broadcast 2>&1 | tee -a "$LOG"; done # three players, and several MAC keys
      dc --profile db run --rm -T -e FANNG_SET=18 -e FANNG_STORAGE=mysql fanng Scripts/test-one-mac-key.sh bounded < /dev/null 2>&1 | tee -a "$LOG" ;;
  *) echo "unknown case $CASE"; exit 2 ;;
esac
echo "CASE $CASE PASSED"
