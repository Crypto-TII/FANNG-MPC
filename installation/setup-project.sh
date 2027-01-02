#!/bin/bash
# Installs FANNG-MPC's dependencies into /opt, configures and builds the project.
# Ubuntu 20.04 (same versions and checksums as the Dockerfile, which is the tested path).
# Usage, from the repository root:  bash installation/setup-project.sh [protocol variant 1-27]
# It does not edit ~/.bashrc: load the paths in each new shell with
#   source installation/export-variables.txt
set -euo pipefail

repo=$(cd "$(dirname "$0")/.." && pwd)
mylocal="/opt"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

MPIR_SHA512=c735105db8b86db739fd915bf16064e6bc82d0565ad8858059e4e93f62c9d72d9a1c02a5ca9859b184346a8dc64fa714d4d61404cff1e405dc548cbd54d0a88e
OPENSSL_SHA256=809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03
CRYPTOPP_SHA256=03f0e2242e11b9d19b28d0ec5a3fa8ed5cc7b27640e6bed365744f593e858058
GETPIP_SHA256=40ee07eac6674b8d60fce2bbabc148cf0e2f1408c167683f110fd608b8d6f416
RUSTUP_VERSION=1.27.1
RUSTUP_SHA256=6aeece6993e902708983b209d04c0d1dbb14ebb405ddb87def578d41f920f56d
CATCH2_SHA256=d54a712b7b1d7708bc7a819a8e6e47b2fde9536f487b89ccbca295072a7d9943

echo "===== Preparing FANNG-MPC Framework ====="

echo "------ Stage 1: Installing Necessary Dependencies ------"
sudo apt-get update
sudo DEBIAN_FRONTEND=noninteractive apt-get install -y \
  build-essential m4 yasm cmake curl unzip ca-certificates git pkg-config \
  libboost-dev libmysqlcppconn-dev libcereal-dev python2

# Python 2 dependencies (pip and numpy versions that still support Python 2)
curl -fsSL -o "$tmp/get-pip.py" https://bootstrap.pypa.io/pip/2.7/get-pip.py
echo "${GETPIP_SHA256}  $tmp/get-pip.py" | sha256sum -c -
python2 "$tmp/get-pip.py" --user "pip==20.3.4"
python2 -m pip install --user "numpy==1.16.6"

# Rust: the toolchain itself comes from the repository's rust-toolchain file
curl -fsSL -o "$tmp/rustup-init" "https://static.rust-lang.org/rustup/archive/${RUSTUP_VERSION}/x86_64-unknown-linux-gnu/rustup-init"
echo "${RUSTUP_SHA256}  $tmp/rustup-init" | sha256sum -c -
chmod +x "$tmp/rustup-init"
"$tmp/rustup-init" -y --default-toolchain none
source "$HOME/.cargo/env"

cd "$tmp"
# MPIR 3.0.0
curl -fsSLO "https://src.fedoraproject.org/lookaside/extras/mpir/mpir-3.0.0.tar.bz2/sha512/${MPIR_SHA512}/mpir-3.0.0.tar.bz2"
echo "${MPIR_SHA512}  mpir-3.0.0.tar.bz2" | sha512sum -c -
tar xf mpir-3.0.0.tar.bz2
(cd mpir-3.0.0 && ./configure --enable-cxx --prefix="${mylocal}/mpir" && make -j"$(nproc)" && make check && sudo make install)

# OpenSSL 3.5.10 (long-term release, supported until 8 April 2030)
curl -fsSLO https://github.com/openssl/openssl/releases/download/openssl-3.5.10/openssl-3.5.10.tar.gz
echo "${OPENSSL_SHA256}  openssl-3.5.10.tar.gz" | sha256sum -c -
tar xf openssl-3.5.10.tar.gz
(cd openssl-3.5.10 && ./config --prefix="${mylocal}/openssl" --openssldir="${mylocal}/openssl" --libdir=lib shared && make -j"$(nproc)" && sudo make install_sw)

# Crypto++ 8.2.0
curl -fsSLO https://github.com/weidai11/cryptopp/releases/download/CRYPTOPP_8_2_0/cryptopp820.zip
echo "${CRYPTOPP_SHA256}  cryptopp820.zip" | sha256sum -c -
unzip -q cryptopp820.zip -d cryptopp820
(cd cryptopp820 && make -j"$(nproc)" static dynamic && sudo make install PREFIX="${mylocal}/cryptopp")

# Catch2 v2.13.10
curl -fsSL -o catch2.tar.gz https://github.com/catchorg/Catch2/archive/refs/tags/v2.13.10.tar.gz
echo "${CATCH2_SHA256}  catch2.tar.gz" | sha256sum -c -
tar xf catch2.tar.gz
(cd Catch2-2.13.10 && cmake -Bbuild -H. -DBUILD_TESTING=OFF && sudo cmake --build build/ --target install)

echo "------ Stage 2: Environment variables (this run only) ------"
set +u  # the file extends variables that may be unset
source "$repo/installation/export-variables.txt"
set -u

echo "------ Stage 3: Setting up the Configuration ------"
cd "$repo"
cp CONFIG CONFIG.mine
sed -i "s|^ROOT = .*|ROOT = $repo|; s|^OSSL = .*|OSSL = ${mylocal}/openssl|" CONFIG.mine

echo "------ Stage 4: Compiling the project ------"
make progs -j"$(nproc)"

echo "------ Stage 5: Selecting the protocol variant ------"
prot_variant=${1:-}
if [ -z "$prot_variant" ]; then
  read -r -p "Enter the protocol variant [Default: 1 (Shamir)]: " prot_variant || true
fi
if [[ ! $prot_variant =~ ^[0-9]+$ ]] || ((prot_variant < 1 || prot_variant > 27)); then
  echo "Invalid or empty input. The protocol variant must be a number between 1 and 27. Defaulting to 1."
  prot_variant=1
fi
cp Auto-Test-Data/$prot_variant/* Data/
cp Auto-Test-Data/Cert-Store/* Cert-Store/

echo "------ FANNG-MPC IS NOW READY TO USE ------"
echo "In every new shell, run first:  source installation/export-variables.txt"
echo "Then see it work:  Scripts/demo.sh"
