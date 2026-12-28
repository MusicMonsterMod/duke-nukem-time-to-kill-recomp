# D24L: Ubuntu 22.04 (glibc 2.35, the oldest supported) with a desktop's OpenGL and no developer tools.
FROM docker.io/library/ubuntu:22.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends libgl1 libegl1 libgl1-mesa-dri && rm -rf /var/lib/apt/lists/*
