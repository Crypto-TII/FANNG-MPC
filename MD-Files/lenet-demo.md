# LeNet on a picture: the whole flow

One command takes a picture of a handwritten digit and runs LeNet on it with MPC, with every part of the flow:

1. **Dealers.** Three dealers run FANNG-MPC (test set 19: three players, full threshold). Its offline phase makes ordinary multiplication triples, and [matrix_triples_generation](../Programs/matrix_triples_generation/matrix_triples_generation.mpc) turns them into one random matrix triple for each of the five layers. Nobody learns the triples: each dealer has shares only.
2. **Converter.** The [FANNG-MPC-Converter](https://github.com/Crypto-TII/FANNG-MPC-Converter) turns the shares of the three dealers into shares for two players, with a MAC key made by the dealers. They go into the `share` table of the players' MySQL.
3. **Players.** Two players (test set 18) install their shares of that key, load the triples and run [our LeNet](../Programs/obliv_nn_lenet/obliv_nn_lenet.mpc). Player 0 gives the picture, player 1 the weights. Only player 0 learns the ten scores, after the MAC check.
4. **Check.** The same network in plain Python, on the same picture, must give the same scores up to the error of the fixed-point numbers. Then the script prints the digit.

> **For a demo and tests only.** One container, or one machine with all the containers, holds the picture, the weights and the secrets of all parties, so nothing is private in it. The certificates and the FHE keys are test keys from this repository. Never use it with real data. For real use, each party runs on its own machine.

## Two sizes

The script runs a **small LeNet** unless you ask for the full one. The output says at the start which network runs.

| | Small (default) | Full (`--full`) |
|---|---|---|
| Picture | 14 x 14 | 32 x 32 |
| Outputs of the three convolutions | 5, 10, 40 | 6, 16, 120 |
| Kernels | 3 x 3, 3 x 3, 2 x 2 | 5 x 5 |
| Outputs of the fully connected layers | 24, 10 | 84, 10 |
| Weights | 3,384 | 61,706 |
| ReLUs | 944 | 6,508 |
| Right on the 10,000 test pictures of MNIST | 96.57 % | 99.01 % |

Both have the same five layers and run the same programs; the full one is LeNet for MNIST. Each network has its own trained weights.

## Run it

**Before you start.** You need an x86-64 machine ([Run with Docker](../README.md#run-with-docker)), 12 GB of memory for the small network and 26 GB for the full one. There are three images to build: FANNG-MPC takes about 15 minutes, the converter about 20 minutes on 32 cores, the last one about a minute. Each run then takes about 13 minutes, or 39 for the full network. For a first look in one minute, without any of this, use [the small test](lenet-step-by-step-guide.md).

Build the strict image (every test switch off), the converter, and the image of the demo:

```bash
docker build --build-arg BUILD_TESTS=0 --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dreturn_triple_zero=0 -Dreturn_dabit_zero=0 -Dignore_share_db_count=0 -Dignore_dabit_db_count=0 -Dignore_triple_db_count=0 -Dreuse_circuit_zero=0 -Dreturn_dpf_zero=0" -t fanng-mpc:strict .
docker build -f docker/converter.Dockerfile -t fanng-converter:v0.1.0 docker
docker compose build demo-lenet
```

Everything in one container, with no network:

```bash
docker compose run --rm demo-lenet Auto-Test-Data/lenet/seven.png
```

Each party in its own container:

```bash
docker/demo-lenet.sh Auto-Test-Data/lenet/seven.png
```

For the full LeNet, put `--full` before the picture, in both commands.

The picture can be any PNG or JPG in the folder of the repository that all users can read. For another folder, set `LENET_PICTURES`: `LENET_PICTURES=$HOME/pictures docker compose run --rm demo-lenet my-digit.jpg`. `docker/demo-lenet.sh` takes any path. The picture becomes grey, square and as small as the network needs, and dark ink on light paper is turned into white on black, as in MNIST. The network knows single digits that fill most of the picture; it gives a digit for any other picture too.

With `--corrupt` before the picture, one dealer changes its share of one value in every triple. The MAC check must stop the players, already when they load the triples, and the exit code is 3. A wrong call or a picture that cannot be read gives 2, any other failure 1.

## What it takes

Measured with `seven.png` on a server, with six processor cores for all containers together:

| | Small, one container | Small, each party in its own | Full, one container |
|---|---|---|---|
| 1. Dealers | 334 s | 296 s | 1,142 s |
| 2. Converter | 21 s | 81 s | 50 s |
| 3. Players | 401 s | 373 s | 1,110 s |
| Whole run | 12 min 40 s | 12 min 38 s | 38 min 28 s |
| Most memory | 12 GB | 11 GB | 26 GB |
| Largest difference from plain Python | 0.0006 | 0.0010 | 0.0010 |

With `--corrupt`, the small network stops with exit code 3 after about 11 minutes, both ways.

## The matrix triples

| Full LeNet | Type | A | B | C | Values | Multiplication triples |
|---|---|---|---|---|---|---|
| Convolution 5 x 5, 1 to 6 | 777780 | 1024 x 1 | 25 x 6 | 784 x 6 | 5,878 | 117,600 |
| Convolution 5 x 5, 6 to 16 | 777781 | 196 x 6 | 25 x 96 | 100 x 16 | 5,176 | 240,000 |
| Convolution 5 x 5, 16 to 120 | 777782 | 25 x 16 | 25 x 1920 | 1 x 120 | 48,520 | 48,000 |
| Fully connected, 120 to 84 | 777783 | 1 x 120 | 120 x 84 | 1 x 84 | 10,284 | 10,080 |
| Fully connected, 84 to 10 | 777784 | 1 x 84 | 84 x 10 | 1 x 10 | 934 | 840 |

| Small LeNet | Type | A | B | C | Values | Multiplication triples |
|---|---|---|---|---|---|---|
| Convolution 3 x 3, 1 to 5 | 777785 | 196 x 1 | 9 x 5 | 144 x 5 | 961 | 6,480 |
| Convolution 3 x 3, 5 to 10 | 777786 | 36 x 5 | 9 x 50 | 16 x 10 | 790 | 7,200 |
| Convolution 2 x 2, 10 to 40 | 777787 | 4 x 10 | 4 x 400 | 1 x 40 | 1,680 | 1,600 |
| Fully connected, 40 to 24 | 777788 | 1 x 40 | 40 x 24 | 1 x 24 | 1,024 | 960 |
| Fully connected, 24 to 10 | 777789 | 1 x 24 | 24 x 10 | 1 x 10 | 274 | 240 |

One picture takes one triple of each type. With the random values of A and B, the full network takes 448,657 multiplication triples for 70,792 values, and the small one 18,368 for 4,729. The offline phase makes at least 65,536 at a time.

## The weights and the sample picture

`Auto-Test-Data/lenet/weights-full.i16` and `weights-small.i16` hold the weights, 16 bits each, in units of 2^-12. [train-for-demo.sh](../pytorch-implementations/Lenet/Scripts/train-for-demo.sh) makes them. It runs the [LeNet notebook](../pytorch-implementations/Lenet/LeNet_jupiter.ipynb), for the small network with other sizes, and rounds the result: MNIST from `download-datasets.sh`, random seed 42, 10 epochs, on a CPU with PyTorch 1.13.1. The accuracies above are with the rounded weights. A new training can give slightly different weights.

`Auto-Test-Data/lenet/seven.png` is a 7 that we drew for this demo. It is not from MNIST.

## What is simplified

- All parties run on one machine, and the script carries files between them. The converter's own parties (super dealer, dealers, model owner and client) share one container.
- The players open nothing but the ten scores, to player 0. The scores say more about the weights than the digit alone.
- The players trust the dealers that C is the product of A and B, as in every run with the converter. The MAC check finds shares that were changed afterwards.
- The weights are public: they are in this repository.

## What the check means

Each truncation in MPC can be wrong by 2^-12, at random. We simulated that on the 10,000 test pictures: no score was off by more than 0.0019 in the full network and 0.0029 in the small one, and the digit was always the same. The script allows 0.0039 (16 units of 2^-12) and fails above it.
