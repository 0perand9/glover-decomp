# A build environment for any host that can run Linux x86-64 containers:
# macOS, Windows without WSL, or a Linux distribution the README does not
# list. The checkout is mounted, not copied, so the build output and the
# fetched toolchain land in it as usual (README.md, "Building").
#
#   docker build --platform linux/amd64 -t glover-build .
#   docker run --rm -it --platform linux/amd64 -v "$PWD:/glover" glover-build make setup
#   docker run --rm -it --platform linux/amd64 -v "$PWD:/glover" glover-build make
#   docker run --rm -it --platform linux/amd64 -v "$PWD:/glover" glover-build make verify
#
# On Linux, add --user "$(id -u):$(id -g)" so the files it writes are yours.
FROM ubuntu:24.04

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      make python3 python3-venv cpp binutils-mips-linux-gnu git cmake g++ ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# The Python packages live in the image, not in the checkout's .venv/, which
# would point at this container's interpreter.
COPY requirements.txt /tmp/requirements.txt
RUN python3 -m venv /opt/venv \
 && /opt/venv/bin/pip install --no-cache-dir -r /tmp/requirements.txt \
 && rm /tmp/requirements.txt
ENV PYTHON=/opt/venv/bin/python PATH=/opt/venv/bin:$PATH HOME=/tmp

WORKDIR /glover
