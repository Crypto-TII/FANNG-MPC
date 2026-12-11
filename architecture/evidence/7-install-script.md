# #7 evidence: one install script

## Run in a clean Ubuntu 20.04 container on maia, as a normal user with sudo

```
$ su - u -c "cd fanng && bash installation/setup-project.sh 1"
mpir-3.0.0.tar.bz2: OK
openssl-1.1.1g.tar.gz: OK
cryptopp820.zip: OK
catch2.tar.gz: OK
------ FANNG-MPC IS NOW READY TO USE ------
SETUP-EXIT=0


PlayerBinary.x built: 2915616 bytes (the same size as in the #7 image)
~/.bashrc lines mentioning openssl: 0   (the script no longer appends to it)
CONFIG.mine: ROOT = /home/u/fanng, OSSL = /opt/openssl
```

## What changed

- `installation/setup-project.sh` is the one script: dependencies, configuration, build, protocol variant (argument or prompt). It uses the same versions and checksums as the Dockerfile (MPIR sha512, OpenSSL, Crypto++, Catch2 v2.13.10 sha256), pip 20.3.4 and numpy 1.16.6 for Python 2, and rustup with no default toolchain (the repo's `rust-toolchain` picks it).
- `installation/install-dependencies.sh` is now a one-line pointer to it, so old instructions still work.
- No `~/.bashrc` append: the paths are loaded for the script's own run, and the user runs `source installation/export-variables.txt` in each new shell.
- Run with `bash`, not `source`, so `set -euo pipefail` and `cd` stay inside the script. The guide is updated and now lists Docker first.

## Bugs fixed on the way (the old script)

- Set `OSSL = /opt/ossl` while OpenSSL was installed in `/opt/openssl`.
- Ran `source rustup` (sourcing a binary) and `rustup default nightly`, which the pinned `rust-toolchain` overrides anyway.
- Downloaded Catch2 from the moving `v2.x` branch with `--no-check-certificate`, and nothing was checksum-checked.
- Had no `set -e`, so a failed download carried on.
