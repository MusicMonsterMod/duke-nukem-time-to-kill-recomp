# D24L: a small desktop for check_flatpak.py: a screen without a monitor, a window
# manager, the real portals, and no developer tools.
FROM docker.io/library/debian:13
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    dbus dbus-x11 ca-certificates flatpak fuse3 openbox procps python3 python3-dbus python3-gi x11-utils xdg-desktop-portal xdotool xvfb \
 && rm -rf /var/lib/apt/lists/*
