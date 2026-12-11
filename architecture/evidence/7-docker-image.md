# #7 evidence: image builds on maia

Raw output first. Built on maia (Ubuntu 20.04, Docker 27.5.1) with its own builder `fanng-claude-builder`, tag `fanng-claude:testmode`.

## Run 1: failed (kept on purpose)

```
#18 296.8 error[E0599]: no method named `generate_ir` found for struct `Compiler` in the current scope
#18 296.8   --> Assembler/src/bin/cranelift-ir.rs:28:17
ERROR: failed to solve: process "/bin/sh -c cp CONFIG CONFIG.mine     && sed -i 's|^ROOT = .*|ROOT = /opt/fanng|; s|^OSSL = .*|OSSL = /opt/openssl|' CONFIG.mine     && cargo build --release --locked -p scasm     && make progs -j\"$(nproc)\"     && make test" did not complete successfully: exit code: 101
EXIT=1
```

Cause: `Assembler/src/bin/cranelift-ir.rs` calls `generate_ir` from `cranelift.rs`, a module the crate never declares, so it has never compiled. The scripts use only the `scasm` and `scale_repo_helper` binaries (`./scasm` runs the second, which runs the first). Fix: build those two only (`--bin scasm --bin scale_repo_helper`). The dead binary is left for clean-up (#7).

## Run 2: passed

```
#10 [10/13] RUN cd /tmp && curl -fsSLO "https://static.rust-lang.org/rustup/archive/1.27.1/x86_64-unknown-linux-gnu/rustup-init"     && curl -fsSL "https://static.rust-lang.org/rustup/archive/1.27.1/x86_64-unknown-linux-gnu/rustup-init.sha256"        | sed 's|\*\?[^ ]*rustup-init$|rustup-init|' | sha256sum -c -     && chmod +x rustup-init && ./rustup-init -y --no-modify-path --profile minimal --default-toolchain none     && rm rustup-init
#11 [ 3/13] RUN curl -fsSL https://bootstrap.pypa.io/pip/2.7/get-pip.py -o /tmp/get-pip.py     && python2 /tmp/get-pip.py "pip==20.3.4" && rm /tmp/get-pip.py     && python2 -m pip install --no-cache-dir numpy==1.16.6
#12 [ 8/13] RUN curl -fsSL -o catch2.tar.gz https://github.com/catchorg/Catch2/archive/refs/tags/v2.13.10.tar.gz     && sha256sum catch2.tar.gz && echo "d54a712b7b1d7708bc7a819a8e6e47b2fde9536f487b89ccbca295072a7d9943  catch2.tar.gz" | sha256sum -c -     && tar xf catch2.tar.gz && cd Catch2-2.13.10     && cmake -Bbuild -H. -DBUILD_TESTING=OFF && cmake --build build --target install     && cd .. && rm -rf catch2.tar.gz Catch2-2.13.10
#13 [ 5/13] RUN curl -fsSLO "https://src.fedoraproject.org/lookaside/extras/mpir/mpir-3.0.0.tar.bz2/sha512/c735105db8b86db739fd915bf16064e6bc82d0565ad8858059e4e93f62c9d72d9a1c02a5ca9859b184346a8dc64fa714d4d61404cff1e405dc548cbd54d0a88e/mpir-3.0.0.tar.bz2"     && echo "c735105db8b86db739fd915bf16064e6bc82d0565ad8858059e4e93f62c9d72d9a1c02a5ca9859b184346a8dc64fa714d4d61404cff1e405dc548cbd54d0a88e  mpir-3.0.0.tar.bz2" | sha512sum -c -     && tar xf mpir-3.0.0.tar.bz2 && cd mpir-3.0.0     && ./configure --enable-cxx --prefix=/opt/mpir && make -j"$(nproc)" && make check && make install     && cd .. && rm -rf mpir-3.0.0*
#14 [ 7/13] RUN curl -fsSLO https://github.com/weidai11/cryptopp/releases/download/CRYPTOPP_8_2_0/cryptopp820.zip     && sha256sum cryptopp820.zip && echo "03f0e2242e11b9d19b28d0ec5a3fa8ed5cc7b27640e6bed365744f593e858058  cryptopp820.zip" | sha256sum -c -     && unzip -q cryptopp820.zip -d cryptopp820 && cd cryptopp820     && make -j"$(nproc)" static dynamic && make install PREFIX=/opt/cryptopp     && cd .. && rm -rf cryptopp820*
#15 [11/13] WORKDIR /opt/fanng
#16 [12/13] COPY --chown=fanng . .
#17 337.2 Test-Serialization.cpp:22:25: error: 'template<class SBit> class Garbled_Circuit_Serializer' used without template arguments
#17 340.0 make: [Makefile:10: test] Error 2 (ignored)
#17 [13/13] RUN cp CONFIG CONFIG.mine     && sed -i 's|^ROOT = .*|ROOT = /opt/fanng|; s|^OSSL = .*|OSSL = /opt/openssl|' CONFIG.mine     && cargo build --release --locked -p scasm --bin scasm --bin scale_repo_helper     && make progs -j"$(nproc)"     && make test
#5 [ 1/13] FROM docker.io/library/ubuntu:20.04@sha256:8feb4d8ca5354def3d8fce243717141ce31e2c428701f6682bd2fafe15388214
#6 [ 6/13] RUN curl -fsSLO https://www.openssl.org/source/old/1.1.1/openssl-1.1.1g.tar.gz     && echo "ddb04774f1e32f0c49751e21b67216ac87852ceb056b75209af2443400636d46  openssl-1.1.1g.tar.gz" | sha256sum -c -     && tar xf openssl-1.1.1g.tar.gz && cd openssl-1.1.1g     && ./config --prefix=/opt/openssl --openssldir=/opt/openssl shared && make -j"$(nproc)" && make install_sw     && cd .. && rm -rf openssl-1.1.1g*
#7 [ 2/13] RUN apt-get update && apt-get install -y --no-install-recommends       build-essential m4 yasm cmake curl unzip ca-certificates git pkg-config procps       libboost-dev libmysqlcppconn-dev libcereal-dev python2     && rm -rf /var/lib/apt/lists/*
#8 [ 4/13] WORKDIR /tmp/deps
#9 [ 9/13] RUN useradd -m -u 10001 fanng && install -d -o fanng /opt/fanng
EXIT=0
```

Checksums: MPIR sha512 (in the URL), OpenSSL 1.1.1g sha256 (matches openssl.org's published .sha256), Crypto++ and Catch2 sha256 (same value downloaded on the Mac and on maia), rustup-init against its published .sha256.

## The image

```
fanng-claude:testmode ee8c4d5b6281 3.25GB
fanng: TEST MODE: zero triples/daBits/shares and reused garbled circuits (src/config.h). Not secure; never use with real data.
PlayerBinary.x, SetupBinary.x, Test/{FHE-P,Test-Adv-FHE,Test-Circuit,Test-Convert,Test-FHE,Test-FP,Test-Merge,Test-Mod2-CAS,Test-Simplify,Test-gfp,Test}.x
Python 2.7.18; ./scasm --help -> scasm 0.1.0
```

## Found, not fixed (upstream, before Docker)

- `Test/Test-Serialization.cpp` no longer compiles: it uses `Garbled_Circuit_Serializer` without the template argument it now takes. `Makefile` ignores `make test` errors (`-cd Test`), so `Test-Serialization.x`, `Test-Choicebits.x` and `Test-GC_Storage.x`, the three that `Scripts/test.sh` runs, are never built. Not fixed here: a test fix is a decision for the user.
