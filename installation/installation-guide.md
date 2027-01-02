# FANNG-MPC Installation Guide

This guide provides instructions for setting up the [FANNG-MPC](https://github.com/Crypto-TII/FANNG-MPC) project, including installing dependencies and configuring the environment. __The project has been tested on Ubuntu versions up to 20.04__.

## Prerequisites
<a id="cpu-support"></a>
### CPU Requirements
FANNG-MPC needs a CPU with **AES-NI**, **PCLMULQDQ**, **SSE4.1**, **AVX** and **BMI2**. `Player.x` and `Setup.x` check this at start and stop if one is missing.

To check your CPU:
```bash
for f in aes pclmulqdq sse4_1 avx bmi2; do grep -qw $f /proc/cpuinfo && echo "$f yes" || echo "$f MISSING"; done
```

If all five say `yes`, you can proceed with the installation.

__NOTE:__ Please take into consideration that those instructions are only present on x86 architectures. At the moment we do not offer support for ARM chipsets.

---

## Docker (recommended)

The tested way to build and run FANNG-MPC is the Docker image; see "Run with Docker" in the [README](../README.md). It needs an x86-64 machine with AES-NI, PCLMUL, SSE4.1, AVX and BMI2 (Macs with an Apple chip do not work yet, see [macos-docker.md](../MD-Files/macos-docker.md)).

## Quick Installation Script

To simplify the setup process, a script is provided to automatically install dependencies and configure the project. It installs the same versions as the Docker image, into `/opt`, and checks every download against a fixed checksum.

1. Navigate to the root folder of the repository.
2. Run the setup script (optionally with the protocol variant, 1 to 27):
   ```bash
   bash installation/setup-project.sh 1
   ```
3. The script does not edit `~/.bashrc`. In every new shell, load the library paths first:
   ```bash
   source installation/export-variables.txt
   ```

The script consists of five stages, and upon successful execution, you will see the message:  
`------ FANNG-MPC IS NOW READY TO USE ------`.

### Important Notes:
- The script may fail if a required resource (e.g., a link) is unavailable. If this happens, open [setup-project.sh](setup-project.sh) and run its steps from where it failed, one command at a time.

After a successful setup, you can begin using the FANNG-MPC framework.

---

## Run a Simple Example

To confirm that the framework is working as expected, compile and run a simple example from the root folder:

1. Compile the example program:
   ```bash
   ./compile.sh Programs/tutorial
   ```

2. Run the program online:
   ```bash
   ./Scripts/run-online.sh Programs/tutorial
   ```

---

## Manual Installation
The manual steps are replaced by the script [setup-project.sh](setup-project.sh). To install by hand, for example into another folder than `/opt`, read it and run its five stages one by one:

1. Dependencies: Ubuntu packages, Python 2 with numpy, Rust, GMP, OpenSSL and Catch2. The repository's `rust-toolchain` file selects the right Rust version by itself.
2. Paths of the libraries: [export-variables.txt](export-variables.txt).
3. `CONFIG.mine`: a copy of `CONFIG` with your `ROOT` and `OSSL`.
4. Compilation: `make progs`.
5. Protocol variant: one of the 27 folders of `Auto-Test-Data`, copied to `Data`, and the test certificates, copied to `Cert-Store`.

---

## Alternative installation using nix-shell
**The nix shell is not maintained.** It uses an older OpenSSL than the image.

In the documentation, you will see quick install information
using `nix-shell` for installing the dependencies.

If you want to use this approach, install `nix-shell` if you haven't done it already.

(you may need a re-login to update the environment variables).

We suggest you to follow these steps:

### Install `nix-shell`:

First, download and install nix:
```
curl -L https://nixos.org/nix/install | sh
```

Once the installation is finished, please enable nix to your shell:

```
. ~/.nix-profile/etc/profile.d/nix.sh
```

You can make these changes permanent by adding nix to your `.bashrc`:
```
echo ". ~/.nix-profile/etc/profile.d/nix.sh" >> ~/.bashrc
```

Finally, don't forget to always source your `/.bashrc`:
```
source ~/.bashrc
```
### Configuring `FANNG-MPC` in your `nix-shell`: 
First, invoke `nix-shell` to get a fully ready development environment with all libraries installed via: 

```
cd <path_to_fanng>/FANNG_MPC
nix-shell
```
Create a `CONFIG.mine`: 
```
cp CONFIG CONFIG.mine
```
In `CONFIG.mine`, erase the `OSSL` variable and set `ROOT = ..`.

### Running `FANNG-MPC`:
Compile `FANNG-MPC` and choose a protocol variant, for example 1 (three parties, Shamir), with the test certificates:

```bash
make progs
cp Auto-Test-Data/1/* Data/
cp Auto-Test-Data/Cert-Store/* Cert-Store/
```

After you have finished both, you can now compile and run any program in
the `Programs` directory by invoking (we use `tutorial` as an example):

```
cd <path_to_fanng>/FANNG_MPC
./compile.sh Programs/tutorial
./Scripts/run-online.sh Programs/tutorial
```

Please note the above needs to be executed from `<path_to_fanng>/FANNG_MPC`.

If a player refuses to start after a run that failed or was stopped, see [A clean new run with the same test keys](../MD-Files/offline-online.md#a-clean-new-run-with-the-same-test-keys).

And that's it! Thanks for using `FANNG-MPC`.