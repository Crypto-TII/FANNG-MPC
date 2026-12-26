#!/bin/bash
# Runs once, when the MySQL container starts with an empty volume (/docker-entrypoint-initdb.d).
# Creates the databases that database/setup-mpclib-database.sh creates and loads both schemas into each.
# Each schema's first line is a CREATE SCHEMA for another name (a syntax error in schema-gc.sql), so it is skipped.
set -euo pipefail
for db in mpclib-database-test mpclib-database-{0..4} mpclib-database-dev-{0..4}; do
  mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -e "CREATE DATABASE IF NOT EXISTS \`$db\`;"
  for schema in /fanng-schemas/schema-gc.sql /fanng-schemas/schema-io.sql; do
    sed '/^CREATE SCHEMA/d' "$schema" | mysql -uroot -p"$MYSQL_ROOT_PASSWORD" "$db"
  done
done
