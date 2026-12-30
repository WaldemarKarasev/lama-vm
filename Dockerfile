FROM ubuntu:24.04

RUN apt-get update && \
    DEBIAN_FRONTEND=noninteractive \
    apt-get install -y --no-install-recommends \
    g++-multilib \
    cmake \
    git \
    ca-certificates \
    opam \
    m4 \
    rsync \
    pkg-config \
    libpcre2-dev \
    xxd && \
    apt-get clean && \
    rm -rf /var/lib/apt/lists/*

ENV HOME=/tmp \
    OPAMROOT=/workspace/.opam-docker \
    BUILD_DIR=build/docker

WORKDIR /workspace

CMD ["/bin/bash"]