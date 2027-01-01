# syntax=docker/dockerfile:1.24@sha256:87999aa3d42bdc6bea60565083ee17e86d1f3339802f543c0d03998580f9cb89
# FANNG-MPC build and run image (linux/amd64, Ubuntu 20.04 for parity with the README).
# TEST MODE: src/config.h on master returns zero triples/daBits/shares and reuses
# garbled circuits. Images built from it are tagged -testmode; never use them with real data.
FROM ubuntu:20.04@sha256:8feb4d8ca5354def3d8fce243717141ce31e2c428701f6682bd2fafe15388214

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential m4 yasm cmake curl unzip ca-certificates git pkg-config procps \
      libboost-dev libmysqlcppconn-dev libcereal-dev python2 \
    && rm -rf /var/lib/apt/lists/*

# Python 2.7 for the MAMBA compiler; pip 20.3.4 and numpy 1.16.6 are the last for 2.7.
# get-pip.py sha256 pinned (same file at bootstrap.pypa.io and in github.com/pypa/get-pip, 2026-12-22).
ARG GETPIP_SHA256=40ee07eac6674b8d60fce2bbabc148cf0e2f1408c167683f110fd608b8d6f416
RUN curl -fsSL https://bootstrap.pypa.io/pip/2.7/get-pip.py -o /tmp/get-pip.py \
    && echo "${GETPIP_SHA256}  /tmp/get-pip.py" | sha256sum -c - \
    && python2 /tmp/get-pip.py "pip==20.3.4" && rm /tmp/get-pip.py \
    && python2 -m pip install --no-cache-dir numpy==1.16.6

WORKDIR /tmp/deps

# MPIR 3.0.0 (the URL carries its sha512, checked below).
ARG MPIR_SHA512=c735105db8b86db739fd915bf16064e6bc82d0565ad8858059e4e93f62c9d72d9a1c02a5ca9859b184346a8dc64fa714d4d61404cff1e405dc548cbd54d0a88e
RUN curl -fsSLO "https://src.fedoraproject.org/lookaside/extras/mpir/mpir-3.0.0.tar.bz2/sha512/${MPIR_SHA512}/mpir-3.0.0.tar.bz2" \
    && echo "${MPIR_SHA512}  mpir-3.0.0.tar.bz2" | sha512sum -c - \
    && tar xf mpir-3.0.0.tar.bz2 && cd mpir-3.0.0 \
    && ./configure --enable-cxx --prefix=/opt/mpir && make -j"$(nproc)" && make check && make install \
    && cd .. && rm -rf mpir-3.0.0*

# OpenSSL 3.5.10: 3.5 is the long-term release, supported until 8 April 2030. Without --libdir it installs into lib64.
ARG OPENSSL_SHA256=809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03
RUN curl -fsSLO https://github.com/openssl/openssl/releases/download/openssl-3.5.10/openssl-3.5.10.tar.gz \
    && echo "${OPENSSL_SHA256}  openssl-3.5.10.tar.gz" | sha256sum -c - \
    && tar xf openssl-3.5.10.tar.gz && cd openssl-3.5.10 \
    && ./config --prefix=/opt/openssl --openssldir=/opt/openssl --libdir=lib shared && make -j"$(nproc)" && make install_sw \
    && cd .. && rm -rf openssl-3.5.10*

# Crypto++ 8.2.0 and Catch2 v2.13.10, sha256 pinned (same value fetched from two networks, 2026-12-11).
ARG CRYPTOPP_SHA256=03f0e2242e11b9d19b28d0ec5a3fa8ed5cc7b27640e6bed365744f593e858058
ARG CATCH2_SHA256=d54a712b7b1d7708bc7a819a8e6e47b2fde9536f487b89ccbca295072a7d9943
RUN curl -fsSLO https://github.com/weidai11/cryptopp/releases/download/CRYPTOPP_8_2_0/cryptopp820.zip \
    && sha256sum cryptopp820.zip && echo "${CRYPTOPP_SHA256}  cryptopp820.zip" | sha256sum -c - \
    && unzip -q cryptopp820.zip -d cryptopp820 && cd cryptopp820 \
    && make -j"$(nproc)" static dynamic && make install PREFIX=/opt/cryptopp \
    && cd .. && rm -rf cryptopp820*
RUN curl -fsSL -o catch2.tar.gz https://github.com/catchorg/Catch2/archive/refs/tags/v2.13.10.tar.gz \
    && sha256sum catch2.tar.gz && echo "${CATCH2_SHA256}  catch2.tar.gz" | sha256sum -c - \
    && tar xf catch2.tar.gz && cd Catch2-2.13.10 \
    && cmake -Bbuild -H. -DBUILD_TESTING=OFF && cmake --build build --target install \
    && cd .. && rm -rf catch2.tar.gz Catch2-2.13.10

# Same paths as installation/export-variables.txt.
ENV PATH=/opt/openssl/bin:$PATH \
    C_INCLUDE_PATH=/opt/openssl/include:/opt/mpir/include \
    CPLUS_INCLUDE_PATH=/opt/openssl/include:/opt/mpir/include:/opt/cryptopp/include \
    LIBRARY_PATH=/opt/openssl/lib:/opt/mpir/lib:/opt/cryptopp/lib \
    LD_LIBRARY_PATH=/opt/openssl/lib:/opt/mpir/lib:/opt/cryptopp/lib

# Non-root user; the scripts write Data/, Scripts/logs and src/config.h, so it owns the tree.
RUN useradd -m -u 10001 fanng && install -d -o fanng /opt/fanng
USER fanng
ENV CARGO_HOME=/home/fanng/.cargo RUSTUP_HOME=/home/fanng/.rustup
ENV PATH=/home/fanng/.cargo/bin:$PATH

# rustup-init sha256 pinned; the toolchain comes from rust-toolchain.
ARG RUSTUP_VERSION=1.27.1
ARG RUSTUP_SHA256=6aeece6993e902708983b209d04c0d1dbb14ebb405ddb87def578d41f920f56d
RUN cd /tmp && curl -fsSLO "https://static.rust-lang.org/rustup/archive/${RUSTUP_VERSION}/x86_64-unknown-linux-gnu/rustup-init" \
    && echo "${RUSTUP_SHA256}  rustup-init" | sha256sum -c - \
    && chmod +x rustup-init && ./rustup-init -y --no-modify-path --profile minimal --default-toolchain none \
    && rm rustup-init

WORKDIR /opt/fanng

# Each build step copies only what it needs, so a change elsewhere (docs, programs, scripts) reuses it.
# ./scasm rebuilds the assembler at run time from the workspace root, which needs every
# workspace crate: fetch them all and build it the same way, so runs work with no network.
COPY --chown=fanng Cargo.toml Cargo.lock rust-toolchain ./
COPY --chown=fanng Assembler Assembler
COPY --chown=fanng WebAssembly WebAssembly
COPY --chown=fanng documentation_legacy documentation_legacy
RUN cargo fetch --locked \
    && cargo build --release --locked --bin scasm --bin scale_repo_helper

# Extra compiler flags for the runtime, kept for later rebuilds by compile.sh. The check image of the
# converter test cases turns two test switches off:
#   docker build --build-arg EXTRA_FLAGS="-Dreturn_share_zero=0 -Dignore_share_db_count=0" -t fanng-mpc:check .
ARG EXTRA_FLAGS=""
ENV EXTRA_FLAGS=${EXTRA_FLAGS}

COPY --chown=fanng CONFIG Makefile ./
COPY --chown=fanng src src
RUN cp CONFIG CONFIG.mine \
    && sed -i 's|^ROOT = .*|ROOT = /opt/fanng|; s|^OSSL = .*|OSSL = /opt/openssl|' CONFIG.mine \
    && make progs -j"$(nproc)"

COPY --chown=fanng Test Test
# BUILD_TESTS=0 leaves the unit test programs out (Scripts/test.sh unit then builds them when it runs)
ARG BUILD_TESTS=1
RUN [ "$BUILD_TESTS" = 0 ] || make test -j"$(nproc)"

# Everything else. The folders built above stay out: a second copy brings new file times, and then
# ./scasm and make would rebuild in every container.
COPY --chown=fanng --exclude=Cargo.toml --exclude=Cargo.lock --exclude=rust-toolchain \
     --exclude=Assembler --exclude=WebAssembly --exclude=documentation_legacy \
     --exclude=CONFIG --exclude=Makefile --exclude=src --exclude=Test . .

ENTRYPOINT ["docker/entrypoint.sh"]
CMD ["bash"]
