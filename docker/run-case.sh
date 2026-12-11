#!/bin/bash
# FANNG-MPC test cases, one command each (run from the repository root, Docker only):
#   docker/run-case.sh C1   one container, set 1 (3 parties, Shamir): the test programs of Scripts/test.sh
#   docker/run-case.sh C2   one container, set 18 (2 parties): matrix triples from the mock converter
#   docker/run-case.sh C3   two containers, set 18: test_array
#   docker/run-case.sh C4   two containers, set 18: matrix triples from the mock converter
#   docker/run-case.sh C5   two containers, set 18: matrix triples from the real converter (docker/converter.Dockerfile)
#   docker/run-case.sh C6   one container + MySQL: Scripts/test_DB.sh
# Add --corrupt to C2 or C4 to write one wrong triple: the case must then fail.
# Images: FANNG_IMAGE (default fanng-mpc:testmode) and, for C2, C4 and C5, FANNG_CHECK_IMAGE
# (default fanng-mpc:check, built with EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0").
set -euo pipefail
cd "$(dirname "$0")/.."
CASE=${1:?usage: docker/run-case.sh C1|C2|C3|C4|C5|C6 [--corrupt]}
MOCK_ARGS=${2:-}
export FANNG_IMAGE=${FANNG_IMAGE:-fanng-mpc:testmode}
CHECK_IMAGE=${FANNG_CHECK_IMAGE:-fanng-mpc:check}
PROGRAM=test_converter_triples
dc() { docker compose -p "${FANNG_COMPOSE_PROJECT:-fanng-case}" "$@"; }
sql() { dc --profile db exec -T db sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot -N mpclib-database-test'; }
down() { dc --profile db --profile two-party down -v --remove-orphans >/dev/null 2>&1 || true; }
load_mock() {
  dc --profile db up -d --wait db
  echo 'DELETE FROM share;' | sql
  docker run --rm --entrypoint python2 "$CHECK_IMAGE" Scripts/mock-converter.py --set Auto-Test-Data/18 $MOCK_ARGS | sql
  echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"
}
share_table_empty() {
  local n; n=$(echo 'SELECT COUNT(*) FROM share;' | sql)
  [ "$n" = 0 ] || { echo "FAIL: $n rows left in the share table"; return 1; }
}
trap down EXIT
down

case "$CASE" in
  C1) docker run --rm -e FANNG_SET=1 "$FANNG_IMAGE" Scripts/test.sh ;;
  C2) load_mock
      FANNG_IMAGE=$CHECK_IMAGE dc --profile db run --rm -e FANNG_SET=18 fanng bash -c \
        "./compile-new.sh Programs/$PROGRAM && Scripts/run-online.sh Programs/$PROGRAM && grep -q CONVERTER-TRIPLES-OK Scripts/logs/0"
      share_table_empty ;;
  C3) dc --profile two-party up --abort-on-container-exit --exit-code-from p0 p0 p1 ;;
  C4) load_mock
      FANNG_IMAGE=$CHECK_IMAGE FANNG_STORAGE=mysql FANNG_PROGRAM=$PROGRAM FANNG_NO_RESULT_CHECK=1 \
        dc --profile two-party up --abort-on-container-exit --exit-code-from p0 p0 p1 2>&1 | tee "${TMPDIR:-/tmp}/fanng-c4.log"
      grep -q CONVERTER-TRIPLES-OK "${TMPDIR:-/tmp}/fanng-c4.log"
      share_table_empty ;;
  C5) echo "C5 needs the converter image; see MD-Files (converter guide)"; exit 2 ;;
  C6) dc --profile db run --rm fanng ./Scripts/test_DB.sh ;;
  *) echo "unknown case $CASE"; exit 2 ;;
esac
echo "CASE $CASE PASSED"
