#!/usr/bin/env bash
# Checks the CPU and the test-mode switches, optionally loads a test set, then runs the command.
# FANNG_SET=<n> copies Auto-Test-Data/<n> into Data/ and the test certificates into Cert-Store/.
set -euo pipefail

# Built with -maes -mpclmul -msse4.1 -mavx -mbmi2 -madx: a missing flag means SIGILL anywhere.
for f in aes pclmulqdq sse4_1 avx bmi2 adx; do
  grep -qw "$f" /proc/cpuinfo || { echo "fanng: CPU lacks '$f'; the binaries would crash (SIGILL)." >&2; exit 1; }
done

# EXTRA_FLAGS of the image can set the switches of src/config.h to 0
for switch in return_share_zero return_triple_zero return_dabit_zero reuse_circuit_zero; do
  if grep -qE "^#define[[:space:]]+${switch}[[:space:]]+1" src/config.h && [[ " ${EXTRA_FLAGS:-} " != *" -D$switch=0 "* ]]; then
    echo "fanng: TEST MODE: zero triples/daBits/shares or reused garbled circuits (src/config.h). Not secure; never use with real data." >&2
    break
  fi
done

if [ -n "${FANNG_SET:-}" ]; then
  [ -d "Auto-Test-Data/$FANNG_SET" ] || { echo "fanng: no test set '$FANNG_SET'" >&2; exit 1; }
  echo "fanng: test set $FANNG_SET: its keys and certificates are public (in git). Not secure; never use with real data." >&2
  # Keys and choice bits files that Data/ already has stay, also an empty one (it asks for new choice bits)
  if ls Data/*.key >/dev/null 2>&1 && ! cmp -s "Auto-Test-Data/$FANNG_SET/SharingData.txt" Data/SharingData.txt; then
    echo "fanng: Data/ holds keys of another set; empty it before you load test set $FANNG_SET" >&2; exit 1
  fi
  for f in "Auto-Test-Data/$FANNG_SET"/*; do
    case "$f" in
      *.key | */choicebits-P*) [ -e "Data/${f##*/}" ] || cp "$f" Data/ ;;
      *) cp -R "$f" Data/ ;;
    esac
  done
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

# FANNG_HOSTS="p0 p1 ...": player i is reached at the i-th name instead of 127.0.0.1 (one container per player).
if [ -n "${FANNG_HOSTS:-}" ]; then
  awk -v h="$FANNG_HOSTS" 'BEGIN { split(h, H, " ") } NF == 4 && ($1 + 1) in H { $2 = H[$1 + 1] } { print }' \
    Data/NetworkData.txt > Data/NetworkData.tmp && mv Data/NetworkData.tmp Data/NetworkData.txt
fi

exec "$@"
