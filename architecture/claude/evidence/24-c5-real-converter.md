# #24 evidence: case C5, real converter end to end

Run on maia (32 cores), 2026-12-12, from branch `feature/17-converter-and-test-cases` plus this change. Images built with the build engine `fanng-claude-builder`:

```
fanng-claude:testmode BUILD-EXIT=0 1195s
fanng-claude:check BUILD-EXIT=0 447s       (EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0")
fanng-claude:converter BUILD-EXIT=0 974s   (docker/converter.Dockerfile, tag FAANG-MPC-CONVERTER_v0.1.0, commit f63b86b)
```

Runner, with `FANNG_IMAGE=fanng-claude:testmode FANNG_CHECK_IMAGE=fanng-claude:check CONVERTER_IMAGE=fanng-claude:converter FANNG_COMPOSE_PROJECT=fanng-claude-c5`:

```
$ timeout -k 30 1800 docker/run-case.sh C5
CONVERTER-RUN-OK batch 1: 1248 values and their MACs reconstruct
SQL for FANNG written: 1248 rows per player
share rows written: 2496
p0-1  | triple type 777777: 0 wrong values
p0-1  | triple type 777778: 0 wrong values
p0-1  | CONVERTER-TRIPLES-OK
p0-1 exited with code 0
CASE C5 PASSED
C5-EXIT=0 341s

$ timeout -k 30 1800 docker/run-case.sh C5 --corrupt
CONVERTER-RUN-OK batch 1: 1248 values and their MACs reconstruct
share rows written: 2496
p0-1  | triple type 777777: 1 wrong values
p0-1  | terminate called after throwing an instance of 'crash_requested'
p1-1 exited with code 134
C5-EXIT=134 132s
```

The converter's own log for the passing run: the model owner gets batch 1 from the super dealer, asks the three dealers (1, 3, 5) for 1248 shares, the dealers send their seeds to the client, and the client fills its 2-party shares.

Notes:
- 1248 values = 2 types × 6 triples × 104 values (A 25×2, B 9×4, C 9×2), as `Programs/test_converter_triples` reads them.
- The MAC key: the dealers' key shares add up to set 18's key (MKey-0 + MKey-1), so FANNG's players use set 18's key files unchanged. `mock-dealers.py` checks that client + model owner key shares give the same sum.
- The converter re-shares what the dealers hold and does not check triple structure: with `--corrupt` its own check still passes, and the FANNG check program finds the wrong value.
- First run failed (`C5-EXIT=1 122s`): the readiness check reached MySQL's socket while the server was still initialising without TCP. The check now uses `-h127.0.0.1`.
- No key, share, MAC key or password in the logs (checked with `grep`).
- Converter findings, not fixed here (pinned tag): its exporter `scripts/share_converter_mpclib.py` drops the schema it creates and inserts into `scale_mamba`; rows are read without `ORDER BY`; its Python scripts need PyYAML and psycopg2, which its own instructions do not install (added, pinned, to `docker/converter.Dockerfile`).
