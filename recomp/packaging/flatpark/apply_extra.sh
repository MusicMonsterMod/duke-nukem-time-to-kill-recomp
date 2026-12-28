#!/bin/sh
# Runs offline at install time in /app/extra: the release archive has one
# folder, duke-ttk-recomp, with the start program in it.
set -eu
cd "${EXTRA_ROOT:-/app/extra}"
[ -f duke-ttk.tar.gz ] || { echo "missing extra-data: duke-ttk.tar.gz" >&2; exit 1; }
rm -rf duke-ttk-recomp
bsdtar --no-same-owner -xf duke-ttk.tar.gz
[ -x duke-ttk-recomp/duke-ttk ] || { echo "duke-ttk not found in the archive" >&2; exit 1; }
rm -f duke-ttk.tar.gz
