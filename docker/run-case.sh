#!/bin/bash
# FANNG-MPC test cases, one command each (run from the repository root, Docker only):
#   docker/run-case.sh C1   one container, set 1 (3 parties, Shamir): the test programs of Scripts/test.sh
#   docker/run-case.sh C2   one container, set 18 (2 parties): matrix triples from the mock converter
#   docker/run-case.sh C3   two containers, set 18: test_array
#   docker/run-case.sh C4   two containers, set 18: matrix triples from the mock converter
#   docker/run-case.sh C5   two containers, set 18: matrix triples from the real converter (docker/converter.Dockerfile)
#   docker/run-case.sh C6   one container + MySQL: Scripts/test_DB.sh
# C1 runs only the programs you name: docker/run-case.sh C1 "test_array test_sfix"
# Add --corrupt to C2, C4 or C5 to make the first triple of each type wrong. The case must then fail at the triple check:
# it exits with 3 if the check found wrong values, and with 1 for any other reason.
# The log of a case, and of each program of C1 that fails, stays in ${TMPDIR:-/tmp}/fanng-<case>*.
# Images: FANNG_IMAGE (default fanng-mpc:testmode) and, for C2, C4 and C5, FANNG_CHECK_IMAGE
# (default fanng-mpc:check, built with EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0");
# for C5 also CONVERTER_IMAGE (default fanng-converter:v0.1.0, from docker/converter.Dockerfile).
set -euo pipefail
cd "$(dirname "$0")/.."
CASE=${1:?usage: docker/run-case.sh C1|C2|C3|C4|C5|C6 [--corrupt | "programs of C1"]}
MOCK_ARGS=${2:-}
export FANNG_IMAGE=${FANNG_IMAGE:-fanng-mpc:testmode}
CHECK_IMAGE=${FANNG_CHECK_IMAGE:-fanng-mpc:check}
PROGRAM=test_converter_triples
dc() { docker compose -p "${FANNG_COMPOSE_PROJECT:-fanng-case}" "$@"; }
sql() { dc --profile db exec -T db sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot -N mpclib-database-test'; }
CONV_DB=${FANNG_COMPOSE_PROJECT:-fanng-case}-converter-db
down() { dc --profile db --profile two-party down -v --remove-orphans >/dev/null 2>&1 || true; docker rm -f -v "$CONV_DB" >/dev/null 2>&1 || true; }
load_mock() {
  dc --profile db up -d --wait db
  echo 'DELETE FROM share;' | sql
  docker run --rm --entrypoint python2 "$CHECK_IMAGE" Scripts/mock-converter.py --set Auto-Test-Data/18 $MOCK_ARGS | sql
  echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"
}
# C5: mock dealers and the real converter on its own MySQL (empty root password, no network).
run_converter() {
  local out; out=$(mktemp -d); chmod 777 "$out"
  docker run -d --name "$CONV_DB" --network none --sysctl net.ipv6.conf.all.disable_ipv6=0 \
    -e MYSQL_ALLOW_EMPTY_PASSWORD=yes mysql:8.4@sha256:32e5836cf9530d670b55a27114f647c7d6bca27efacb87b47f83b41e7362c378 >/dev/null
  until docker exec "$CONV_DB" mysql -uroot -h127.0.0.1 -e 'SELECT 1' >/dev/null 2>&1; do sleep 2; done
  docker run --rm --network "container:$CONV_DB" -v "$PWD/Scripts:/fanng/Scripts:ro" \
    -v "$PWD/Auto-Test-Data/18:/fanng/set:ro" -v "$out:/out" "${CONVERTER_IMAGE:-fanng-converter:v0.1.0}" \
    timeout 600 python3 /fanng/Scripts/mock-dealers.py --set /fanng/set --out /out/triples.sql $MOCK_ARGS
  dc --profile db up -d --wait db
  echo 'DELETE FROM share;' | sql
  sql < "$out/triples.sql"
  echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"
  rm -r "$out"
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
  local n; n=$(echo 'SELECT COUNT(*) FROM share;' | sql)
  [ "$n" = 0 ] || { echo "FAIL: $n rows left in the share table"; return 1; }
}
trap down EXIT
down

case "$CASE" in
  C1) # Every program of Scripts/test.sh, or those named in the second argument, one fresh container each, 10 minutes at most.
      # Skipped until the Rust assembler is faster on very large programs (issue #25):
      skip=" test_float test_sigmoid test_folding_lib test_math "
      only=" $MOCK_ARGS "
      fails=0
      # Each loop of Scripts/test.sh with its own options (the library loop needs -O3 -l).
      c1list=$(mktemp); trap 'rm -f "$c1list"; down' EXIT
      awk '/for test in/ {l=$0; sub(/.*for test in /,"",l); sub(/;.*/,"",l); next}
           l && /run_test \$test/ {o=$0; sub(/.*run_test \$test */,"",o); print o "|" l; l=""}
           /^[ \t]*run_test test_/ {print $3 "|" $2}' Scripts/test.sh > "$c1list"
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
      for t in unit asm; do
        case "$only" in "  ") ;; *) continue ;; esac
        c1log=${LOG%.log}-$t.log
        if docker run --rm -e FANNG_SET=1 "$FANNG_IMAGE" Scripts/test.sh $t > "$c1log" 2>&1; then echo "PASS $t"; else echo "FAIL $t"; tail -30 "$c1log"; fails=$((fails + 1)); fi
      done
      [ "$fails" = 0 ] ;;
  C2) load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/$PROGRAM && Scripts/run-online.sh Programs/$PROGRAM && grep -q CONVERTER-TRIPLES-OK Scripts/logs/0" 2>&1 | tee "$LOG" || failed_run
      share_table_empty
      # the program takes 16 triples of the first type and 8 of the second
      MOCK_ARGS="--count 16" load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/test_matrix_triple_lib && Scripts/run-online.sh Programs/test_matrix_triple_lib \
         && grep -aq 'TESTS:' Scripts/logs/0 && ! grep -a FAILURE Scripts/logs/0" 2>&1 | tee -a "$LOG" ;;
  C3) dc --profile two-party up --abort-on-container-exit --exit-code-from p0 p0 p1 2>&1 | tee "$LOG" ;;
  C4) load_mock; two_party_check ;;
  C5) run_converter; two_party_check ;;
  C6) dc --profile db run --rm fanng ./Scripts/test_DB.sh 2>&1 | tee "$LOG" ;;
  *) echo "unknown case $CASE"; exit 2 ;;
esac
echo "CASE $CASE PASSED"
