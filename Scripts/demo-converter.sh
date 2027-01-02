#!/bin/bash
# Matrix triples from the dealers to the players, in one container (docker/standalone.Dockerfile): test dealers make
# them, the FANNG-MPC-Converter turns them into shares for two players, the players load the shares from MySQL, check
# every triple and use one in a convolution with ReLU.
#   docker compose run --rm demo-converter
#   docker compose run --rm demo-converter --corrupt
# --corrupt makes the first triple of each type wrong. The exit code is then 3 if the triple check stopped the run,
# and 1 for any other reason.
set -euo pipefail
cd "$(dirname "$0")/.."
CORRUPT=${1:-}
case "$CORRUPT" in "" | --corrupt) ;; *) echo "usage: Scripts/demo-converter.sh [--corrupt]" >&2; exit 2 ;; esac
echo "This container holds the secrets of both players and of all dealers. It is only for a demo and tests: never use it with real data." >&2

umask 077
work=$(mktemp -d)
fail() { echo "FAIL: $1" >&2; tail -n 20 "$work/log" >&2 || true; exit 1; }
# Without FANNG's own OpenSSL: MySQL and the converter use the libraries and the openssl of Ubuntu
ubuntu() { env -u LD_LIBRARY_PATH PATH=/usr/sbin:/usr/bin:/sbin:/bin "$@"; }
sql() { MYSQL_PWD=$MYSQL_ROOT_PASSWORD ubuntu mysql -uroot -N mpclib-database-test; }

echo "1/4 Start MySQL, with a new random password, for this container only"
MYSQL_ROOT_PASSWORD=$(python3 -c 'import secrets; print(secrets.token_hex(16))')
export MYSQL_ROOT_PASSWORD MYSQL_HOST=127.0.0.1 MYSQL_UNIX_PORT=$work/mysql.sock
FANNG_SET=18 FANNG_STORAGE=mysql docker/entrypoint.sh true
ubuntu timeout 120 mysqld --no-defaults --initialize-insecure --datadir="$work/mysql" > "$work/log" 2>&1 || fail "MySQL set-up"
# The password is set before the server takes the first connection
echo "ALTER USER 'root'@'localhost' IDENTIFIED BY '$MYSQL_ROOT_PASSWORD';" > "$work/init.sql"
ubuntu mysqld --no-defaults --datadir="$work/mysql" --init-file="$work/init.sql" --socket="$MYSQL_UNIX_PORT" \
  --bind-address=127.0.0.1 --mysqlx=OFF --skip-log-bin --secure-file-priv=NULL > "$work/log" 2>&1 &
for ((i = 0; ; i++)); do
  if MYSQL_PWD=$MYSQL_ROOT_PASSWORD ubuntu mysql -uroot -e 'SELECT 1' > /dev/null 2>&1; then break; fi
  [ $i -lt 60 ] && kill -0 $! 2> /dev/null || fail "MySQL does not start"
  sleep 1
done
timeout --foreground 120 docker/db-init.sh > "$work/log" 2>&1 || fail "MySQL tables"

echo "2/4 Three test dealers make 21 matrix triples, the converter turns them into shares for two players"
(cd /opt/converter/MPCTo2PCConverter/proj && ubuntu timeout --foreground 600 python3 /opt/fanng/Scripts/mock-dealers.py \
  --set /opt/fanng/Auto-Test-Data/18 --out "$work/triples.sql" --count 7 $CORRUPT) > "$work/log" 2>&1 || fail "converter"
grep -a CONVERTER-RUN-OK "$work/log"
sql < "$work/triples.sql"
echo "share rows written: $(echo 'SELECT COUNT(*) FROM share;' | sql)"

play() { # <program>: compiles it and runs both players; what player 0 prints is in Scripts/logs/0
  timeout --foreground 600 ./compile-new.sh "Programs/$1" > "$work/log" 2>&1 || fail "compile Programs/$1"
  rm -f Scripts/logs/*  # the players append to these logs
  timeout --foreground 1800 Scripts/run-online.sh "Programs/$1" > "$work/log" 2>&1
}

echo "3/4 The players load 18 triples and check each one: C is the convolution of A and B (about 4 minutes)"
rc=0; play test_converter_triples || rc=$?
grep -ao 'triple type .* wrong values' Scripts/logs/0 || true
if [ -n "$CORRUPT" ]; then
  [ $rc != 0 ] || fail "two triples are wrong, but the run ended well"
  grep -aq 'triple type 777777: [1-9][0-9]* wrong values' Scripts/logs/0 || fail "the run stopped, but not at the triple check"
  echo "The triple check stopped the run, as it must with --corrupt"
  exit 3
fi
[ $rc = 0 ] && grep -aq CONVERTER-TRIPLES-OK Scripts/logs/0 || fail "triple check"

# ReLU needs daBits, and the players make them in batches of 65536
echo "4/4 A convolution with one more triple, then ReLU, every value compared with the same layer in clear (about 8 minutes)"
play test_converter_convolution && grep -aq CONVERTER-LAYER-OK Scripts/logs/0 || fail "convolution and ReLU"
grep -ao '[0-9]* wrong values' Scripts/logs/0
# The players delete what they use: one triple is left of the second type (104 values, two players) and one of the third (120 values)
[ "$(echo 'SELECT CHANNEL, COUNT(*) FROM share GROUP BY CHANNEL ORDER BY CHANNEL;' | sql)" = $'777778\t208\n777779\t240' ] || fail "used triples are still in the share table"
echo "All triples and all results are right"
