# Brief: case C5, real converter end to end (#24)

Parent #17. Priority P3. Branch `feature/17-converter-and-test-cases`; one commit `test(docker): … (#24)`.

## Goal
`docker/run-case.sh C5` runs the real FANNG-MPC-Converter (tag `FAANG-MPC-CONVERTER_v0.1.0`, commit f63b86b) between mock dealers and two FANNG players in two containers, set 18, and the players check the triples they receive.

## Done when
1. `docker/run-case.sh C5` exits 0 on maia: `CONVERTER-TRIPLES-OK` in player 0's log, no MAC abort, `share` table empty afterwards.
2. `docker/run-case.sh C5 --corrupt` fails: one wrong C in the dealers' data makes the check program stop.
3. The converter's own end-to-end check passes on the way: client + model owner shares sum to the dealers' sums.

## Facts it rests on (converter source at f63b86b)
- Prime: hard-coded `TiiPrime::p = 2^127 + 47·2^16 + 1` (`src/tii_prime.cpp:3`), the same as set 18's `SharingData.txt`. No recompile.
- Values leave the converter in signed form, in (−p/2, p/2]; FANNG wants [0, p).
- MAC key: α = sum of the dealers' `batch.mac_key_share`. FANNG's MAC check uses only the sum of the players' key shares, so dealers whose key shares sum to set 18's α (MKey-0 + MKey-1) work with set 18's key files unchanged.
- Types 777777 (`LENET11_25_2_9_4_9_2`) and 777778 (`PRUNEDRESNET_5_5_2_3_3_2_1_0`) are 104 values per triple in both repos.
- The converter does not check triple structure; it re-shares what the dealers hold.
- Its exporter `share_converter_mpclib.py` drops the schema, writes to `scale_mamba` instead of the schema it creates, and reads without `ORDER BY`. Not used; reported as a finding.
- All its services talk over `localhost`: they run in one container that shares the network of the converter's own MySQL.

## Design
1. **Mock dealers** (`Scripts/mock-dealers.py`, Python 3): valid convolution triples (same `conv` as `Scripts/mock-converter.py`), each value and its MAC split additively over the 3 dealers of the converter's 3p config; dealer key shares sum to α. Writes the dealers' `share_<id>` files and batch rows the converter's `fill_db.py` loads. `--corrupt` adds 1 to the first C of each type.
2. **Converter run**: one converter container on its own MySQL (empty root password, test only, internal network): super dealer, dealers, model owner, client, as `end2end_test.py` starts them, our materials in place of its dummy ones.
3. **Adapter** (`Scripts/converter-to-share.py`): reads the client (player 0) and model-owner (player 1) `share` tables ordered by `share_id`, maps signed values to [0, p), prints `INSERT INTO share …` for FANNG's database. No `DROP`, no schema change.
4. **Check**: the C4 path (two containers, check image, `test_converter_triples`).

## Constraints
- Test data only: set 18's MAC key and test certificates. No key, share or MAC key in logs or evidence.
- No change to the converter repo; it stays pinned by tag.
- No weaker check: the check image and the C4 pass rule, unchanged.
- maia only, in Docker; everything created is named `fanng-claude-*` and removed after.

## Oracle
The convolution in `test_converter_triples` (FANNG side) and the converter's own sum check; the negative run proves the check can fail.

## Out of scope
PostgreSQL, HTTPS variants, more than one batch, fixing the converter's exporter.

## Cost
Images to rebuild on maia: FANNG test mode, check image, converter (about 20 minutes).
