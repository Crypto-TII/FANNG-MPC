# Sourced by demo-converter.sh and demo-lenet.sh, which run in docker/standalone.Dockerfile: MySQL for this container only.
umask 077
work=$(mktemp -d)
fail() { # <what> [log...]
  echo "FAIL: $1" >&2; shift
  [ $# -gt 0 ] || set -- "$work/log"
  tail -n 20 "$@" >&2 || true; exit 1
}
# Without FANNG's own OpenSSL: MySQL and the converter use the libraries and the openssl of Ubuntu
ubuntu() { env -u LD_LIBRARY_PATH PATH=/usr/sbin:/usr/bin:/sbin:/bin "$@"; }
sql() { MYSQL_PWD=$MYSQL_ROOT_PASSWORD ubuntu mysql -uroot -N mpclib-database-test; }

new_mysql_password() {
  MYSQL_ROOT_PASSWORD=$(python3 -c 'import secrets; print(secrets.token_hex(16))')
  export MYSQL_ROOT_PASSWORD MYSQL_HOST=127.0.0.1 MYSQL_UNIX_PORT=$work/mysql.sock
}

start_mysql() {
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
}
