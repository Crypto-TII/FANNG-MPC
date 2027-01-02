# Test Cases and the Converter

FANNG-MPC is tested in Docker. This page lists the test cases, how to run each one with a single command, and how the [FANNG-MPC-Converter](https://github.com/Crypto-TII/FANNG-MPC-Converter) fits in. For the basic image, see [Run with Docker](../README.md#run-with-docker); on a Mac, see [macos-docker.md](macos-docker.md).

## The test cases

Run them from the repository root. Each prints `CASE <name> PASSED` and exits with 0 when it passes. The log of a case is `${TMPDIR:-/tmp}/fanng-<name>.log`. C1 keeps one log for each program that fails, `fanng-C1-<program>.log`, and the output of its players in `fanng-C1-<program>-players/`. To run only some programs of C1, name them: `docker/run-case.sh C1 "test_array test_sfix"`. The unit tests and the assembler check have the names `unit` and `asm`.

| Case | What it runs | Command |
|---|---|---|
| C1 | One container, test set 1 (3 parties, Shamir): every program of `Scripts/test.sh`, each in a fresh container, 10 minutes at most, then the unit tests, the assembler check (below) and the examples of the [language guide](mamba-language-guide.md) | `docker/run-case.sh C1` |
| C2 | One container, test set 18 (2 parties): matrix triples from the mock converter, then `test_matrix_triple_lib` with more of them, then shuffles with the matrix triples of `TRIPLE_TYPES.SHUFFLE` | `docker/run-case.sh C2` |
| C3 | Two containers, one per player, test set 18: `test_array` | `docker/run-case.sh C3` |
| C4 | Two containers, test set 18: matrix triples from the mock converter | `docker/run-case.sh C4` |
| C5 | Two containers, test set 18: matrix triples from the real converter, fed by mock dealers | `docker/run-case.sh C5` |
| C6 | One container and MySQL: `Scripts/test_DB.sh`, which starts with the unit test `Test-GC_Storage` | `docker/run-case.sh C6` |
| C7 | Two containers, test set 18: online runs on mock material, stored in MySQL and in files | `docker/run-case.sh C7` |
| C8 | Two containers, test set 18: an offline run, then online runs in new containers, MySQL and files; one player is killed. Then one container: `Scripts/test-mac-keys.sh`, the [keys after a failed run](offline-online.md#new-keys-after-a-failed-run) in the normal mode | `docker/run-case.sh C8` |
| C9 | Two containers, test set 18: an offline run, then an online run of a convolution and ReLU, with matrix triples from the real converter under a fresh dealer key | `docker/run-case.sh C9` |
| C10 | One container with everything, test set 18: test dealers, the real converter, MySQL and both players; the triple check, then a convolution and ReLU | `docker/run-case.sh C10` |
| C11 | One container, test set 18: player 1 changes its MAC key or its choice bits between two runs, and must learn no secret of the first run ([keys between runs](keys-between-runs.md)). It also tries a changed opened value, and a stop after the memory is written. The parts with the memory file, with shares in a file and with two versions of a broadcast also run on sets 19 (three players) and 20 (several MAC keys). The last part, bounded random values, uses MySQL | `docker/run-case.sh C11` |

A program fails when any player stops with an error. In C1 and C6, a program also fails when a library test prints `FAILURE` in the output of any player. In C1, it fails as well when `Scripts/test-result.py` finds a wrong value; C1 prints the last 30 lines of each failed program. C2, C4, C5 and C10 fail when the triple check finds a wrong value.

`Scripts/test.sh` with no argument runs the unit tests and the assembler check first, then every program. `Scripts/test.sh unit` runs only the unit tests; `Scripts/test.sh asm` runs only the assembler check.

The unit tests are the C++ programs in `Test/` that check their results and need no database. Each one exits with an error when a value is wrong. `Scripts/test.sh unit` first rebuilds what changed: the library, when a source, a header or a flag in `src/` changed, and then the test programs. `Test-Adv-FHE` (more than 14 GB of memory) and `Test-Simplify` (more than 10 minutes) are not in the list: run them by hand (`make -C Test Test-Adv-FHE.x && Test/Test-Adv-FHE.x`; `Test-Simplify.x` asks for 0 or 1 first). `Test-GC_Storage` runs in C6. The other two that need MySQL, `Test-GC-Threads` and `Test-Converter-Threads`, run by hand on a test database. `make test` builds all programs in `Test/` and fails when one does not compile.

`./run_tests.sh` runs `Scripts/test.sh` on the test sets 1 to 27. It runs all of them, names the sets that failed, and then exits with an error.

The assembler check compiles five programs with the Python compiler only and compares the `.asm` files with the copies in `Test/asm/`, ignoring comment lines. It needs a test set:

```bash
docker run --rm -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh asm
```

After an intended compiler change, rebuild the image, write the new copies to `Test/asm/` on the host, and commit them with the change:

```bash
docker run --rm -e FANNG_SET=1 fanng-mpc:testmode bash -c 'Scripts/test-asm.sh save >&2 && tar c Test/asm' | tar x
```

What a PASS shows:

| Case | A PASS means | It does not show |
|---|---|---|
| C1 | Every program compiled and ran, and every value it checks equals the expected one | The skipped program `test_math` ([#25](https://github.com/Crypto-TII/FANNG-MPC/issues/25)) |
| C2, C4, C5 | Every triple of the three types was opened, its MACs were right, C is the convolution of A and B, and the `share` table is empty afterwards | A run of a whole network |
| C3 | Two containers ran `test_array` together, and player 0's values equal the expected ones | Matrix triples |
| C6 | Every program compiled and ran to its end, no player stopped with an error, and no library test found a wrong value | Values that a program only prints: read the output |
| C7, C8, C9 | Every value was right with stored material and each item was taken once. C8: a batch is refused after a player was killed. C9: the triples fail the MAC check under another key | A run of a whole network |
| C10 | The converter's triples passed the check, every value of the convolution and ReLU was right, and only the unused triple is left in the `share` table | Two separate machines: all secrets are in one container |
| C11 | The attacks that it tries show nothing, and wrong or missing key files stop the run before anything is opened | Other attacks |

With `--corrupt`, C2, C4, C5, C7, C8, C9 and C10 change some material and must fail with exit code 3.

C2, C4 to C9 and C11 use MySQL: copy `.env.sample` to `.env` and set `MYSQL_ROOT_PASSWORD` first. C2, C4 and C5 also need the check image (below), C5 the converter image, C7 and C8 the strict image of [offline-online.md](offline-online.md), C9 the converter image and the strict image. C11 needs the [fault image](#the-fault-image-c11). C10 needs only the [standalone image](#one-container-with-everything-c10), and no password.

The GitHub Actions workflow ([tests.yml](../.github/workflows/tests.yml)) runs C3, C4 and C4 `--corrupt` (which must fail at the triple check, exit code 3) every time. Pull requests add four programs of C1, the unit tests, the assembler check and the examples of the language guide. Pushes to `develop`, the weekly run and runs on demand add all of C1 and C2. The weekly run and runs on demand also run `Scripts/test-mac-keys.sh`, `Scripts/test-mock-material.sh` and `Scripts/test-offline-online.sh` on test sets 1, 4 and 18. C5 to C11 and the converter's own tests run only by hand.

C1 also runs a whole small network: `test_lenet_reduced` is the LeNet of `Programs/obliv_nn_lenet` with small layers, from the image to the class. It compares every layer with the same network computed in plain Python, and takes about 1 minute.

C1 skips `test_math`: it has 16 million instructions and takes longer than the 10 minutes that C1 gives a program (23 minutes in our test, on a busy server) ([#25](https://github.com/Crypto-TII/FANNG-MPC/issues/25)). To run it: `docker run --rm -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_math -O1`. C6 took about 10 minutes in our test, 6 of them for `test_bounded_randomness_lib`.

All cases compile through `compile.sh` and `compile-new.sh`, which use the Rust assembler `scasm`. Only the assembler check uses the Python compiler alone.

### The check image

The default image returns zero shares and never deletes what it reads from the database (test switches in `src/config.h`). To check real matrix triples, build a second image with those two switches off:

```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0" -t fanng-mpc:check .
```

`run-case.sh` uses `fanng-mpc:testmode`, `fanng-mpc:check`, for C7 to C9 `fanng-mpc:strict`, for C11 `fanng-mpc:fault` and for C10 `fanng-mpc:standalone`; set `FANNG_IMAGE`, `FANNG_CHECK_IMAGE`, `FANNG_STRICT_IMAGE`, `FANNG_FAULT_IMAGE` and `FANNG_STANDALONE_IMAGE` to use other tags. With `--build-arg BUILD_TESTS=0` the build leaves out the unit test programs, which the check image does not need.

### The fault image (C11)

C11 needs real shares and the code that lets a player cheat (`src/Tools/Fault.h`). Use this image for tests only:

```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dreturn_triple_zero=0 -Dreturn_dabit_zero=0 -Dignore_share_db_count=0 -Dignore_dabit_db_count=0 -Dignore_triple_db_count=0 -Dreuse_circuit_zero=0 -Dreturn_dpf_zero=0 -DFANNG_FAULT_INJECTION" -t fanng-mpc:fault .
```

`Scripts/test-one-mac-key.sh` in this image also runs by hand on test sets 18, 19 and 20, with `FANNG_SET=19` for example. Its part `circuits` also runs on set 4 (OT, no MACs). `Scripts/test-faults.sh` uses the same image.

### What goes into the images

`.dockerignore` keeps `.env`, `Data/`, `Cert-Store/`, `*.sql` and `*.log` files in the root folder, and compiled programs out of the images; files tracked in git stay. The test keys of `Auto-Test-Data` are in the image, and `FANNG_SET` loads them. It keeps keys and choice bits that `Data/` already has, and stops if they belong to another set.

A change outside `src/`, `Test/`, `CONFIG`, `Makefile` and the Rust crates (`Assembler/`, `WebAssembly/`, `documentation_legacy/`), for example in the docs or in `Compiler/`, reuses the compiled layers. A change in `src/` rebuilds the runtime and the unit tests, not the assembler.

The base image and the GitHub Actions are pinned by digest or commit, the downloaded archives and installers by checksum. The Python packages and the Rust toolchain are pinned by version only. The Ubuntu packages are not pinned, except MySQL in the standalone image.

The players' connections use OpenSSL 3.5, built in the image. The MySQL client library comes from Ubuntu 20.04 and uses Ubuntu's own OpenSSL 1.1.1.

## Matrix triples and the converter

Convolutions use matrix triples (A, B, C), where C is the convolution of A and B, as defined in [matrix_lib.py](../Compiler/matrix_lib.py). The runtime reads them from the `share` table of its MySQL database, one row per value and player, with its MAC share (see [matrix-triple-loading.md](matrix-triple-loading.md)).

In production the triples come from dealers. The converter turns the dealers' shares into shares for the two parties of the online phase. It lives in its own repository and is not part of this one:

* **Pinned by tag, not a submodule.** `docker/converter.Dockerfile` clones the converter at a release tag (`CONVERTER_TAG`, today `FAANG-MPC-CONVERTER_v0.1.0`) and the vcpkg commit it was written against. The build stops if the tag no longer points to the expected commit. To move to a new release, change `CONVERTER_TAG` and `CONVERTER_COMMIT` together.
* **Built only when asked.** The FANNG-MPC image does not need it. Building it takes about 20 minutes on a 32-core machine; the image is about 1 GB.

```bash
docker build -f docker/converter.Dockerfile -t fanng-converter:v0.1.0 docker
```

The converter's own tests run in the image; the commands below are the ones we used. Its REST tests need IPv6 inside the container, which Docker turns off by default, and its MySQL tests need a MySQL server with an empty root password, for example:

```bash
docker run -d --name converter-db --sysctl net.ipv6.conf.all.disable_ipv6=0 -e MYSQL_ALLOW_EMPTY_PASSWORD=yes \
  mysql:8.4@sha256:32e5836cf9530d670b55a27114f647c7d6bca27efacb87b47f83b41e7362c378
docker run --rm --network container:converter-db fanng-converter:v0.1.0 bash -c \
  'cp ../unittest/3p_test/config.yaml config/ && cd build && ./tests && ./tests_mysql'
docker rm -f converter-db
```

### The mock converter

`Scripts/mock-converter.py` stands in for the converter in tests. It writes valid matrix triples for the three triple types of [offline_triple_lib.py](../Compiler/offline_triple_lib.py) (777777 to 777779) into the `share` table, with MAC shares under the MAC key of the test set. The first two types have a 5 x 5 input and a 3 x 3 kernel; the third has a 4 x 6 input and a 2 x 3 kernel, so that a swap of height and width shows. With `--types 777770:4,777771:2` it makes 4 and 2 plain matrix triples for [shuffles](permutation-lib.md#matrix-triples-of-dealers) instead. It prints SQL:

```bash
python3 Scripts/mock-converter.py --set Auto-Test-Data/18 --count 6 > triples.sql
```

`Programs/test_converter_triples` opens the triples, checks that C is the convolution of A and B for every triple, and stops with an error after the first triple type that has a wrong value. `--corrupt` makes the first triple of each type wrong, to check that the test fails:

```bash
docker/run-case.sh C2 --corrupt   # must fail with exit code 3
```

The mock uses the test set's MAC key: it is for tests only.

### The real converter (C5)

`docker/run-case.sh C5` runs the converter between mock dealers and the two players. `Scripts/mock-dealers.py` runs inside the converter image, next to a MySQL server of its own with no network:

1. It makes valid matrix triples, as the mock converter does, and splits each value and its MAC over the converter's three test dealers. The dealers' MAC key shares add up to the key of test set 18, so the players use that set's key files unchanged.
2. It starts the converter's super dealer, dealers, model owner and client.
3. It checks that the client's and the model owner's shares give back the dealers' values, their MACs and the key.
4. It writes the client's shares as player 0 and the model owner's as player 1 to a SQL file. `run-case.sh` loads that file into the `share` table of FANNG's MySQL.

The two players then run `Programs/test_converter_triples`, as in C4. Build the converter image first (above), tagged `fanng-converter:v0.1.0`, or set `CONVERTER_IMAGE`. The case takes about 6 minutes on a 32-core machine, and `docker/run-case.sh C5 --corrupt` must fail with exit code 3. The run pulls `mysql:8.4` (pinned by digest) for the converter's database, and the players' log goes to `${TMPDIR:-/tmp}/fanng-C5.log`. The converter's MySQL has an empty root password: it is for tests only.

### Offline and online runs with the converter (C9)

`docker/run-case.sh C9` keeps each player's `Data/` on a volume and runs `Programs/test_converter_convolution`:

1. Test dealers make triples under a fresh random MAC key. The players do not install it: the online run must stop with `... shares made with another MAC key ...`.
2. New triples and a new key. `Scripts/install-mac-key.py` installs each player's share, and an offline run makes the other material under it.
3. The online run must give the right values and delete the one triple it used. Then `test_converter_triples_threads` takes the other six on two threads, and no triples of that type may be left.
4. Another online run of the convolution must stop, as the triples are gone.

With `FANNG_MOCK_CONVERTER=1` the triples come from the mock converter (`--new-key`), and the converter image is not needed.

### One container with everything (C10)

The standalone image shows the whole chain with one command, with no network and no `.env` file. It joins the check image, the converter and the MySQL 8.0 server of Ubuntu 20.04, pinned by version (`docker/standalone.Dockerfile`).

> **For a demo and tests only.** This one container holds the secrets of both players and of all dealers, so nothing is private in it. Never use it with real data. For real use, each party runs on its own machine.

Build the two images it is made of, then the image itself:

```bash
docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0" -t fanng-mpc:check .
docker build -f docker/converter.Dockerfile -t fanng-converter:v0.1.0 docker
docker compose build demo-converter
```

Run it:

```bash
docker compose run --rm demo-converter
```

`Scripts/demo-converter.sh` then does this, and stops with an error at the first step that fails:

1. It starts MySQL with a new random password. MySQL listens only inside the container.
2. `Scripts/mock-dealers.py` makes 21 matrix triples, 7 of each of the three types, and runs the converter, as in C5. The shares go into the `share` table.
3. Both players run `Programs/test_converter_triples`: they load 18 triples and check each one.
4. Both players run `Programs/test_converter_convolution`: a convolution with one more triple, then ReLU. Every value is compared with the same layer in clear. Only the one triple that is not used may be left in the table.

With `--corrupt` the first triple of each type is wrong. The run must stop at the triple check, with exit code 3; any other failure of the run gives 1:

```bash
docker compose run --rm demo-converter --corrupt   # must fail
```

For a whole network, with triples that FANNG-MPC makes itself instead of `Scripts/mock-dealers.py`, see [lenet-demo.md](lenet-demo.md).

`docker/run-case.sh C10` runs the same command. On a 32-core machine that also ran other jobs, a run took about 12 minutes, most of it for the players' own offline material, and a run with `--corrupt` less than one. The image is 3.9 GB; with the other two images there, it builds in about one minute.
