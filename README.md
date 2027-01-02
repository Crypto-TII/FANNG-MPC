[![forthebadge](https://forthebadge.com/images/badges/built-by-codebabes.svg)](https://www.tii.ae/cryptography)
[<img src="https://img.shields.io/badge/slack-@fanngmpc-blue.svg?logo=slack">](https://join.slack.com/t/fanng-mpc/shared_invite/zt-1v7c59129-B5Im3WXZ_rturvVV~MEEUA) 
[![contributions welcome](https://img.shields.io/badge/contributions-welcome-brightgreen.svg?style=flat)](https://github.com/Crypto-TII/FANNG-MPC/issues)
[![tests on develop](https://github.com/Crypto-TII/FANNG-MPC/actions/workflows/tests.yml/badge.svg?branch=develop)](https://github.com/Crypto-TII/FANNG-MPC/actions/workflows/tests.yml?query=branch%3Adevelop)

# WELCOME to FANNG-MPC - a SCALE-MAMBA FORK made by TII.
* Technology Innovation Institute Abu Dhabi*                  : TII 
* Framework for Artificial Neural Networks and General - MPC* : FANNG-MPC.  

FANNG-MPC runs programs on secret data. Several parties compute together, and none of them sees the input of another. The main use is private neural-network inference: a client and a model owner compute a prediction, and both keep their data to themselves.

> **Experimental research code.** Use it to try ideas and to measure speed, not to protect real data. It has had no formal security audit that we know of, and the default build is a test build that protects nothing ([what that means](#test-mode)).

Licence: [BSD 3-Clause](License.txt). What is in each version: [CHANGES.md](CHANGES.md). Paper: [how to cite it](#how-to-cite-it).

![The dealers and the offline run store material. For each query the evaluation engine loads it and combines the input of the client with the weights of the model owner.](architecture/system.svg)

## Start here
You need an x86-64 Linux machine with Docker 23 or newer, about 10 GB of free disk space and 8 GB of memory. On a Mac with an Apple chip, use [this command](MD-Files/macos-docker.md) instead: it needs one extra build option.

```bash
git clone --depth 1 https://github.com/Crypto-TII/FANNG-MPC.git
cd FANNG-MPC
docker compose run --rm --build demo
```
This builds the image, compiles the [tutorial](Programs/tutorial/tutorial.mpc), runs it with three players on your machine and checks every result. The first build took 15 minutes on a server with 32 cores that was also doing other work, and takes longer on a smaller machine. The image has 3.2 GB. The demo itself then needs less than a minute. It worked if the last line says `13 of 13 right`. If not, see [troubleshooting](MD-Files/troubleshooting.md).

**What next?**

- **See a neural network run, in about one minute:** LeNet with small layers, every layer compared with plain Python. It uses the image that the demo has built.
  ```bash
  docker run --rm -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_lenet_reduced -O3 -l
  ```
- **Write a program of your own:** the [language guide](MD-Files/mamba-language-guide.md), for people who know Python but not MPC.
- **LeNet on your own picture of a digit, with every part of the system:** the [LeNet demo](MD-Files/lenet-demo.md). It needs three more images, 12 GB of memory and about 13 minutes for each picture.

## Find your page

| I want to | Read |
|---|---|
| Install and start | [Run with Docker](#run-with-docker) · [Without Docker](installation/installation-guide.md) · [On a Mac](MD-Files/macos-docker.md) · [Troubleshooting](MD-Files/troubleshooting.md) |
| Write programs | [Language guide](MD-Files/mamba-language-guide.md) · [Input and output](MD-Files/input-output.md) · [Shuffle, permute and sort](MD-Files/permutation-lib.md) · [Secret indexes with DPFs](MD-Files/dpf.md) · [Graph algorithms](MD-Files/mpc-graph-lib.md) |
| Write large programs | [Opening huge vectors](MD-Files/open-huge-vectors-workaround.md) · [Register sizes](MD-Files/streamlined-memory-management.md) |
| Run and measure | [Options, timers and honest measurements](MD-Files/running-and-measuring.md) · [Offline and online runs](MD-Files/offline-online.md) · [When opened values are checked](MD-Files/revealing-values.md) |
| Run neural networks | [LeNet on a picture](MD-Files/lenet-demo.md) · [Train LeNet yourself and compare every layer](MD-Files/lenet-step-by-step-guide.md) · [Pruned ResNet step by step](MD-Files/pruned-resnet-step-by-step-guide.md) · [Build a private network](MD-Files/oblivios_nn.md) · Blocks: [ReLU](MD-Files/relu-lib.md), [convolution and fully connected layers](MD-Files/matrix_lib.md), [pooling, normalization, softmax](MD-Files/folding_lib.md) |
| Run on several machines | [Security settings and your own keys](MD-Files/security-settings.md) · [What to keep and delete between runs](MD-Files/keys-between-runs.md) · [Keys without a dealer](MD-Files/keygen.md) · [Storage config file](MD-Files/storage-config-file.md) · [MySQL set-up](MD-Files/database-setup.md) |
| Get matrix triples | [The converter](MD-Files/converter.md) |
| Store material from a program | [Which way to choose](MD-Files/preprocessing-material-loading.md) · [Beaver triples](MD-Files/beaver-triple-loading.md) · [Matrix triples](MD-Files/matrix-triple-loading.md) · [Bounded randomness](MD-Files/bounded-randomness-loading.md) · [daBits](MD-Files/dabit-tuple-loading.md) · [Garbled circuits](MD-Files/offline-garbling.md) |
| Understand or change FANNG-MPC | [Architecture](architecture/index.html) (open it in a browser from your clone) · [Design of the offline and online runs](MD-Files/offline-online-design.md) · [How the shuffles work](MD-Files/permutation-lib-design.md) · [Test cases](MD-Files/test-cases.md) · [How we build FANNG-MPC](architecture/software-factory/README.md) |
| Upgrade | [Changelog](CHANGES.md) |

These pages are ours. `documentation_legacy/`, `RustDocumentation/`, `WebAssembly/` and the docs in `Assembler/` come from SCALE-MAMBA. We keep them but do not update them.

## Run with Docker
The tested way to build and run FANNG-MPC. It needs Docker with BuildKit (the default since Docker 23) and an x86-64 CPU with AES-NI, PCLMULQDQ, SSE4.1, AVX and BMI2; the image checks them when it starts.

Build the image, in the folder of the repository:
```bash
docker build -t fanng-mpc:testmode .
```

Run one test program on test set 1 (three parties, one container). `FANNG_SET=<n>` loads `Auto-Test-Data/<n>`:
```bash
docker run --rm -e FANNG_SET=1 fanng-mpc:testmode Scripts/test.sh test_array
```

Two parties, one container each (test set 18, full threshold, the paper's setting). `FANNG_PROGRAM=<name>` picks another program in `Programs/`. For the library programs that `Scripts/test.sh` runs with `-l`, also set `FANNG_NO_RESULT_CHECK=1`:
```bash
docker compose --profile two-party up --abort-on-container-exit --exit-code-from p0
```

With MySQL (copy `.env.sample` to `.env` and set `MYSQL_ROOT_PASSWORD` first). No port is published: the database is reachable only from the containers:
```bash
docker compose --profile db run --rm fanng ./Scripts/test_DB.sh
docker compose --profile db down -v
```

**A player refuses to start after a run that failed or was stopped?** That run left the file `Data/MaterialKey-<player>.in-use`, and its keys are no longer safe. For a clean new run with test keys this file must be deleted, with some others: [the command](MD-Files/offline-online.md#a-clean-new-run-with-the-same-test-keys). With real keys, [make new ones](MD-Files/offline-online.md#new-keys-after-a-failed-run). New containers start without the file.

### Test mode
The image is built with the test switches of `src/config.h` on: zero triples, daBits and shares, reused garbled circuits, and no mask on secret indexes. It uses the test certificates of `Auto-Test-Data`, whose CA key is in this repository. So nothing is private in it, and it says so every time it starts. This is the default on purpose, because it makes trying things fast. To switch it off, see [the strict image](MD-Files/security-settings.md#test-mode).

## About this fork
We focus on the usability/deployability aspects of legacy **SCALE-MAMBA**. The new additions target Mamba rather than the rust compiler: `compile.sh` runs the Mamba compiler, then the `scasm` assembler from **SCALE-MAMBA**. The Python compiler is maintained. We fix `scasm` but do not extend it. We dedicate time to implement missing functionality and new libraries to manage ML related operations.

Remember, **this is a completely independent** fork from version 1.13, If you want to revise the original documentation of ```SCALE-MAMBA```, you can do so [here](https://nigelsmart.github.io/SCALE/Documentation.pdf).

## Who do I talk to?

This is a `Confidential Computing Team` contribution, in affiliation with various institutions. But don't worry we show you some cool ways to contact us below:

### Authors and Maintainers: 
There is no **I** in team, there is an **e**, and an **a**, but no **I**. Regardless **I** digress, here are the names of all the peeps who made this possible (in alphabetic order):

* Najwa Aaraj
* Abdelrahaman Aly
* Tim Güneysu
* Chiara Marcolla
* Johannes Mono
* Jose Angel Nieda
* Ivan Santos
* Mireia Scholz
* Eduardo Soria Vasquez
* Victor Sucasas 
* Ajith Suresh 
  
### How to Contribute:

If you would like to contribute, which you are welcome to do so, please follow this simple rules:

* Follow the coding style of the framework. 
* Include test files. 
* Check that the tests pass. Start with a short run, `docker/run-case.sh C1 "test_array test_sfix"`, and name the programs you touched. All of C1 takes about 25 minutes on a 32-core server (see [test cases](MD-Files/test-cases.md)).
* Submit a PR, stating a Description, and what tests are concerned.

How we organise the work (drawn on the [architecture page](architecture/index.html#sdlc), explained in [how we build FANNG-MPC](architecture/software-factory/README.md)):

* Work is planned as GitHub issues: a parent issue per goal, split into sub-issues, each labelled with a priority, `P1` to `P3`.
* Each parent issue has one branch, named as in git flow: `feature/<issue>-<short-name>`, cut from `develop`. Each sub-issue is one commit holding the code, its test and its docs.
* Issue, commit and pull-request titles follow [Conventional Commits](https://www.conventionalcommits.org/), and a commit ends with its issue: `fix(compiler): restore the third argument of or_op (#12)`.
* Bug fixes for the current release are the exception: their branch, `hotfix/<issue>-<short-name>`, is cut from `master`, returns to it by pull request squashed into one commit, and `master` is then merged into `develop`. When a hotfix builds on another one, merge the first, then bring the second up to date with `master` before its review: until then it still shows the commits of the first.
* A parent issue reaches `develop` through a pull request. A release squashes `develop` into `master`, is tagged and is listed in [CHANGES.md](CHANGES.md).

### Report Issues
We appreciate your inputs. If you have found some issues and wish to report them, please don't forget the following:

* Please Create a Github Issue/Jira ticket. For a security weakness, see also [SECURITY.md](SECURITY.md).
* Add a description of the issue, including inputs and outputs and configuration (prime size, protocols, players and parameters if modified).  
* Include a code example of your issue. Be sure is reproducible. 
  
If you want to have a chat or have questions, you can also find us on this [Slack Channel](https://fanng-mpc.slack.com). If you are ol'school and would like to mail us, you can do so at [fanng-mpc@tii.ae](mailto:fanng-mpc@tii.ae). 

## How to Cite it?
Please cite us as follows:

```bibtex 
@article{AAGMMPSSSSS23,
  author = {Najwa Aaraj and Abdelrahaman Aly and Tim Güneysu and Chiara Marcolla and Johannes Mono and Rogerio Paludo and Iván Santos-González and Mireia Scholz and Eduardo Soria-Vazquez and Victor Sucasas and Ajith Suresh},
  title = {{FANNG-MPC: Framework for Artificial Neural Networks and Generic MPC}},
  journal = {IACR Transactions on Cryptographic Hardware and Embedded Systems},
  year = {2025},
  volume = {2025},
  number = {1},
  pages = {1--36},
  doi = {10.46586/tches.v2025.i1.1-36},
  url = {https://doi.org/10.46586/tches.v2025.i1.1-36}
}
```

Besides what you can find above, the framework is complemented by following contributions:

* [Finding and Evaluating Parameters for BGV](https://eprint.iacr.org/2022/706). We use it to define the underlying ```BGV``` parameters.
* [Through the Looking-Glass: Benchmarking Secure Multi-Party Computation Comparisons for ReLU's](https://eprint.iacr.org/2022/202). We use it to produce our ReLUs. 
* [Implementing and Optimizing Matrix Triples with Homomorphic Encryption](https://eprint.iacr.org/2023/593). We use it to create our Matrix Triples. 
* [Improving and Automating BFV Parameters Selection: An Average-Case Approach](https://eprint.iacr.org/2023/600). We also use some elements from here on our parameter calculations. 
  
If you are interested on only one of the aspects above, we do not mind you citing that work instead.
