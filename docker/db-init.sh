#!/bin/bash
# Runs once, when the MySQL container starts with an empty volume (/docker-entrypoint-initdb.d).
# Creates the databases that database/setup-mpclib-database.sh creates and loads both schemas into each.
set -euo pipefail
for db in mpclib-database-test mpclib-database-{0..4} mpclib-database-dev-{0..4}; do
  mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -e "CREATE DATABASE IF NOT EXISTS \`$db\`;"
  for schema in /fanng-schemas/schema-gc.sql /fanng-schemas/schema-io.sql; do
    mysql -uroot -p"$MYSQL_ROOT_PASSWORD" "$db" < "$schema"
  done
done
