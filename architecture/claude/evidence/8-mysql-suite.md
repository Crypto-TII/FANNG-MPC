# #8: evidence (MySQL suite in Docker)

Run on maia, 2026-12-11: `docker compose --profile db run --rm fanng ./Scripts/test_DB.sh` (MySQL 8.4, no published port).

- 40 checks pass, 0 failures (`T15-EXIT=0` for the storage unit tests).
- `test_bounded_randomness_lib` reached all its checks but ran for more than 3 hours, the three players at about 3% CPU: it waits on the database. Stopped by hand; issue #26 (P3, runtime).
- `test_matrix_triple_lib` needs matrix triples in storage; cases C2 and C4 now check mock triples (evidence #19).
