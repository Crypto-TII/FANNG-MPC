# FANNG-MPC-Converter (https://github.com/Crypto-TII/FANNG-MPC-Converter), built from a release tag.
# Optional: only needed to make matrix triples with the real converter.
#   docker build -f docker/converter.Dockerfile -t fanng-converter:v0.1.0 docker
# The build takes about 20 minutes on 32 cores (vcpkg builds gRPC, protobuf and SEAL from source).
FROM ubuntu:20.04@sha256:8feb4d8ca5354def3d8fce243717141ce31e2c428701f6682bd2fafe15388214 AS base

ARG DEBIAN_FRONTEND=noninteractive
# Ubuntu 20.04 ships Boost 1.71, the version the converter needs. libpqxx-dev is needed to build
# its PostgreSQL target, which FANNG-MPC does not use.
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake git curl openssl zip unzip tar pkg-config ca-certificates autoconf \
      libboost-program-options-dev libssl-dev libgmp3-dev liblog4cpp5-dev zlib1g-dev \
      libmysqlcppconn-dev libcpprest-dev libpq-dev libpqxx-dev python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Python for the converter's scripts, pinned (last versions for Python 3.8).
# shortcut: versions are pinned, not hashes; add --require-hashes when the image is published.
RUN python3 -m pip install --no-cache-dir \
      numpy==1.24.4 grpcio==1.62.2 grpcio-tools==1.62.2 mysql-connector-python==8.0.33 requests==2.32.3 \
      PyYAML==6.0.1 psycopg2-binary==2.9.9

FROM base AS build
# vcpkg at the commit the converter was written against, checked out before bootstrap.
ARG VCPKG_COMMIT=a69b65229b3956b7f45abd81671b7330114bcaad
RUN git clone https://github.com/microsoft/vcpkg.git /opt/vcpkg \
    && cd /opt/vcpkg && git checkout -q "${VCPKG_COMMIT}" \
    && ./bootstrap-vcpkg.sh -disableMetrics \
    && ./vcpkg install openssl seal grpc protobuf yaml-cpp "cryptopp[pem-pack]" catch2 --recurse \
    && rm -rf buildtrees downloads packages

# The converter itself, by release tag, checked against the commit the tag had on 2026-12-22.
# Optimised, but without -DNDEBUG: its asserts check seed and database row sizes.
ARG CONVERTER_TAG=FAANG-MPC-CONVERTER_v0.1.0
ARG CONVERTER_COMMIT=f63b86b045e8b767b892bd4ff01b90ce9d9f695c
RUN git clone --depth 1 --branch "${CONVERTER_TAG}" https://github.com/Crypto-TII/FANNG-MPC-Converter.git /opt/converter \
    && test "$(git -C /opt/converter rev-parse HEAD)" = "${CONVERTER_COMMIT}" \
    && cd /opt/converter/MPCTo2PCConverter/proj \
    && cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE=-O2 -DCMAKE_TOOLCHAIN_FILE=/opt/vcpkg/scripts/buildsystems/vcpkg.cmake -S . -B build \
    && cmake --build build --target all -j"$(nproc)" \
    && rm -rf build/CMakeFiles && find build -maxdepth 1 -type f -perm -u+x -exec strip {} +

# The image: the converter with its binaries, without vcpkg and the object files.
FROM base
RUN useradd -m mt2converter
COPY --from=build --chown=mt2converter /opt/converter /opt/converter
USER mt2converter
WORKDIR /opt/converter/MPCTo2PCConverter/proj
