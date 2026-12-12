# SPDX-License-Identifier: GPL-3.0-or-later
# Cross toolchain for the TrimUI Brick Pro (aarch64, glibc 2.33 on device).
# Debian bullseye ships glibc 2.31, so binaries built here run on the device.
FROM debian:bullseye
# Bullseye is end-of-life; its packages now live on archive.debian.org.
RUN printf 'deb http://archive.debian.org/debian bullseye main\ndeb http://archive.debian.org/debian-security bullseye-security main\n' > /etc/apt/sources.list && \
    echo 'Acquire::Check-Valid-Until "false";' > /etc/apt/apt.conf.d/99archive && \
    dpkg --add-architecture arm64 && apt-get update && \
    DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      crossbuild-essential-arm64 make pkg-config \
      libsdl2-dev:arm64 && \
    rm -rf /var/lib/apt/lists/*
ENV PKG_CONFIG_PATH=/usr/lib/aarch64-linux-gnu/pkgconfig
WORKDIR /src
