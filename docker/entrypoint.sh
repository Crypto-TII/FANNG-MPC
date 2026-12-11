#!/usr/bin/env bash
# Checks the CPU and the test-mode switches, optionally loads a test set, then runs the command.
# FANNG_SET=<n> copies Auto-Test-Data/<n> into Data/ and the test certificates into Cert-Store/.
set -euo pipefail

# Built with -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx: a missing flag means SIGILL anywhere.
for f in aes pclmulqdq sse4_1 avx bmi2 adx; do
  grep -qw "$f" /proc/cpuinfo || { echo "fanng: CPU lacks '$f'; the binaries would crash (SIGILL)." >&2; exit 1; }
done

if grep -qE '^#define[[:space:]]+(return_(share|triple|dabit)_zero|reuse_circuit_zero)[[:space:]]+1' src/config.h; then
  echo "fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data." >&2
fi

if [ -n "${FANNG_SET:-}" ]; then
  [ -d "Auto-Test-Data/$FANNG_SET" ] || { echo "fanng: no test set '$FANNG_SET'" >&2; exit 1; }
  cp -R "Auto-Test-Data/$FANNG_SET"/* Data/
  cp -R Auto-Test-Data/Cert-Store/* Cert-Store/   # test-only certificates; their CA key is in git
fi

# FANNG_STORAGE=mysql: every player stores in the compose "db" service (MySQL_* settings as in MD-Files/storage-config-file.md).
if [ "${FANNG_STORAGE:-}" = mysql ]; then
  : "${MYSQL_ROOT_PASSWORD:?FANNG_STORAGE=mysql needs MYSQL_ROOT_PASSWORD}"
  for ((i = 0; i < $(sed -n 2p Data/NetworkData.txt); i++)); do
    printf 'Storage_type=MySQLDatabase\nMySQL_url=tcp://%s:3306\nMySQL_user=root\nMySQL_password=%s\nMySQL_database=mpclib-database-test\nMySQL_insert_batch_size=100\n' \
      "${MYSQL_HOST:-db}" "$MYSQL_ROOT_PASSWORD" > "Data/StorageConfig-P$i.txt"
  done
fi

exec "$@"
