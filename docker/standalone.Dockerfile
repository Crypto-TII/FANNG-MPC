# FANNG-MPC, the FANNG-MPC-Converter and MySQL in one image, for the demo of the whole chain (Scripts/demo-converter.sh).
# One container holds the secrets of both players and of all dealers: for a demo and tests only, never for real data.
# It takes two images, which must exist (see MD-Files/test-cases-and-converter.md): the converter, and FANNG-MPC as the
# check image (docker compose build demo-converter) or as the strict image (docker compose build demo-lenet)
ARG FANNG_CHECK_IMAGE=fanng-mpc:check
ARG CONVERTER_IMAGE=fanng-converter:v0.1.0
FROM ${CONVERTER_IMAGE} AS converter

# Both images are Ubuntu 20.04, so the converter needs only the Ubuntu packages that it links and that FANNG does not have
FROM ${FANNG_CHECK_IMAGE}
USER root
# MySQL of Ubuntu, pinned by version (apt checks the signature)
ARG MYSQL_VERSION=8.0.42-0ubuntu0.20.04.1
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      mysql-server-core-8.0=${MYSQL_VERSION} mysql-client-core-8.0=${MYSQL_VERSION} \
      python3 python3-pil libboost-program-options1.71.0 libcpprest2.10 libpq5 libpqxx-6.4 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=converter /usr/local/lib/python3.8 /usr/local/lib/python3.8
COPY --from=converter --chown=fanng /opt/converter /opt/converter
# The build stops if a library is missing. docker/db-init.sh reads the schemas from /fanng-schemas
RUN cd /opt/converter/MPCTo2PCConverter/proj/build \
    && for p in super_dealer dealer model_owner client; do env -u LD_LIBRARY_PATH ldd $p > /tmp/ldd && ! grep 'not found' /tmp/ldd || exit 1; done \
    && rm /tmp/ldd && ln -s /opt/fanng/database /fanng-schemas
USER fanng
ENTRYPOINT ["Scripts/demo-converter.sh"]
CMD []
