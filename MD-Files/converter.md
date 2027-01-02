# The converter

Two players need matrix triples for convolutions, and they get them from outside. This page explains where the triples come from, how to build the [FANNG-MPC-Converter](https://github.com/Crypto-TII/FANNG-MPC-Converter), and a demo with everything in one container. To run a whole network with it, go straight to [LeNet on a picture](lenet-demo.md). The cases C2, C4, C5, C9 and C10 are in the list of [test cases](test-cases.md).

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

## The mock converter

`Scripts/mock-converter.py` stands in for the converter in tests. It writes valid matrix triples for the three triple types of [offline_triple_lib.py](../Compiler/offline_triple_lib.py) (777777 to 777779) into the `share` table, with MAC shares under the MAC key of the test set. The first two types have a 5 x 5 input and a 3 x 3 kernel; the third has a 4 x 6 input and a 2 x 3 kernel, so that a swap of height and width shows. With `--types 777770:4,777771:2` it makes 4 and 2 plain matrix triples for [shuffles](permutation-lib.md#matrix-triples-of-dealers) instead. It prints SQL:

```bash
python3 Scripts/mock-converter.py --set Auto-Test-Data/18 --count 6 > triples.sql
```

`Programs/test_converter_triples` opens the triples, checks that C is the convolution of A and B for every triple, and stops with an error after the first triple type that has a wrong value. `--corrupt` makes the first triple of each type wrong, to check that the test fails:

```bash
docker/run-case.sh C2 --corrupt   # must fail with exit code 3
```

The mock uses the test set's MAC key: it is for tests only.

## The real converter (C5)

`docker/run-case.sh C5` runs the converter between mock dealers and the two players. `Scripts/mock-dealers.py` runs inside the converter image, next to a MySQL server of its own with no network:

1. It makes valid matrix triples, as the mock converter does, and splits each value and its MAC over the converter's three test dealers. The dealers' MAC key shares add up to the key of test set 18, so the players use that set's key files unchanged.
2. It starts the converter's super dealer, dealers, model owner and client.
3. It checks that the client's and the model owner's shares give back the dealers' values, their MACs and the key.
4. It writes the client's shares as player 0 and the model owner's as player 1 to a SQL file. `run-case.sh` loads that file into the `share` table of FANNG's MySQL.

The two players then run `Programs/test_converter_triples`, as in C4. Build the [converter image](#matrix-triples-and-the-converter) first, tagged `fanng-converter:v0.1.0`, or set `CONVERTER_IMAGE`. The case takes about 6 minutes on a 32-core machine, and `docker/run-case.sh C5 --corrupt` must fail with exit code 3. The run pulls `mysql:8.4` (pinned by digest) for the converter's database, and the players' log goes to `${TMPDIR:-/tmp}/fanng-C5.log`. The converter's MySQL has an empty root password: it is for tests only.

## Offline and online runs with the converter (C9)

`docker/run-case.sh C9` keeps each player's `Data/` on a volume and runs `Programs/test_converter_convolution`:

1. Test dealers make triples under a fresh random MAC key. The players do not install it: the online run must stop with `... shares made with another MAC key ...`.
2. New triples and a new key. `Scripts/install-mac-key.py` installs each player's share, and an offline run makes the other material under it.
3. The online run must give the right values and delete the one triple it used. Then `test_converter_triples_threads` takes the other six on two threads, and no triples of that type may be left.
4. Another online run of the convolution must stop, as the triples are gone.

With `FANNG_MOCK_CONVERTER=1` the triples come from the mock converter (`--new-key`), and the converter image is not needed.

## One container with everything (C10)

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
