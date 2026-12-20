# SPDX-License-Identifier: GPL-2.0-or-later
# INN, the InterNetNews server, from Debian for local NNTP reading and posting.
FROM docker.io/library/debian:trixie-slim

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends inn2 \
    && rm -rf /var/lib/apt/lists/*

COPY readers.conf /etc/news/readers.conf
COPY entrypoint.sh /usr/local/bin/opus-mc-inn

EXPOSE 119
ENTRYPOINT ["/usr/local/bin/opus-mc-inn"]
