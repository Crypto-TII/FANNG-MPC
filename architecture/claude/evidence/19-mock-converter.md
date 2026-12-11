# #19 evidence: mock converter and test cases

Run on maia, 2026-12-11, images `fanng-claude:e7` (test mode) and `fanng-claude:check` (`EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0"`), both `BUILD-EXIT=0`.

Local checks of `Scripts/mock-converter.py`: its convolution equals a plain convolution formula (assert passed); for 104 values, MAC shares sum to alpha * value mod p (alpha = MKey-0 + MKey-1 of set 18).

| Case | Command | Result |
|---|---|---|
| C3 | `docker/run-case.sh C3` | EXIT=0, 238 s |
| C2 | `docker/run-case.sh C2` | EXIT=0, 288 s; 2496 share rows written; "triple type 777777: 0 wrong values", "777778: 0 wrong values", CONVERTER-TRIPLES-OK; share table empty afterwards |
| C2 negative | `docker/run-case.sh C2 --corrupt` | EXIT=1 as expected: "triple type 777777: 1 wrong values", crash requested by the program |
| C4 | `docker/run-case.sh C4` | EXIT=0, 287 s |
| C4 negative | `docker/run-case.sh C4 --corrupt` | EXIT=134 as expected (program crash) |
| C1 | `docker/run-case.sh C1` | running |
| C6 | MySQL suite, see #8 | running |
| C5 | real converter | moved to #24 (#24, P3) |
