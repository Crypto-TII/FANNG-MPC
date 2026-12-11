# #18 evidence: converter image

Run on maia (32 cores), 2026-12-11. Image `docker/converter.Dockerfile`, tag `FAANG-MPC-CONVERTER_v0.1.0` (commit f63b86b0), vcpkg a69b6522.

- Build: `BUILD-EXIT=0`, 1217 s, image size 3,617,984,428 bytes.
- `./tests`: `All tests passed (10 assertions in 10 test cases)`, exit 0.
- `./tests_mysql` against `mysql:8.4` (same digest as the compose file) with an empty root password, sharing its network namespace: `All tests passed (7 assertions in 7 test cases)`, exit 0.
- Found: the two REST tests hang when IPv6 is off in the container (Docker's default): `localhost` resolves to `::1` and nothing answers. With `--sysctl net.ipv6.conf.all.disable_ipv6=0` they pass. Commands: `/private/tmp/.../t71b.sh` (scratch), reproduced in the user docs (#23).
- `tests_postgresql` not run: PostgreSQL is out of scope.
