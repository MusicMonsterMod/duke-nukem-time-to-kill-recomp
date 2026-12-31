#!/bin/sh
# D24I/K: the release program and the recompiler, built inside the build image
# (tools/release/Containerfile, an old enough glibc). Not for the host.
#   build_program.sh SOURCE BUILD PYTHON JOBS [normal|train|use|generate]
# generate: only the recompiler and what it writes of the disc (SOURCE/recomp/generated).
# train, use: link-time and profile-guided optimization as optimized_build.py
# does it, in BUILD/program-pgo: `use` builds from the counts (.gcda files
# beside the objects) that a training run left. `train` makes the program that
# counts: whole, with the generated game code of SOURCE linked in, whose counts
# go to BUILD/game-counts. It is not for shipping. A coverage-mismatch warning
# of `use` names a function whose counts are lost: the source changed since the
# training, or another GCC made them.
set -eu
source=$1/recomp build=$2 python=$3 jobs=$4 kind=${5:-normal}
static="-static-libstdc++ -static-libgcc"
export CMAKE_BUILD_PARALLEL_LEVEL="$jobs"   # for link_program.py
cmake -S "$source/psxrecomp/recompiler" -B "$build/recompiler" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXE_LINKER_FLAGS="$static" -DPython3_EXECUTABLE="$python"
cmake --build "$build/recompiler" --target psxrecomp-game psxrecomp-bios --parallel "$jobs"
if [ $kind = train ] || [ $kind = generate ]; then      # both made by the recompiler of this source; `use` links the same OpenBIOS
    (cd "$source" && PSXRECOMP_GAME="$build/recompiler/psxrecomp-game" PSXRECOMP_BIOS="$build/recompiler/psxrecomp-bios" \
        "$python" psxrecomp/psxrecomp_cli.py generate --config game.local.toml --project-root "$source" --disc disc/time-to-kill.cue --force-bios)
fi
[ $kind != generate ] || exit 0
# OpenGL is opened while running (psx_gl_late.c) and zlib is linked in: the C
# library is all the program needs of the system to start.
# Paths of the build machine stay out of the program (assertions, __FILE__).
map="-ffile-prefix-map=$1=. -ffile-prefix-map=$build=./build"
case $kind in
    normal) tree=program lto=OFF profile= ;;
    train) tree=program-pgo lto=ON profile="-fprofile-generate -fprofile-update=atomic" ;;
    use) tree=program-pgo lto=ON
        profile="-fprofile-use -fprofile-partial-training -fprofile-correction -Wno-missing-profile -Wno-error=coverage-mismatch" ;;
    *) echo "unknown kind of build: $kind" >&2; exit 2 ;;
esac
cmake -S "$source" -B "$build/$tree" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DPSX_GAME_VERSION="$(cat "$source/VERSION")" -DPSX_DEBUG_TOOLS=ON -DPSX_PLAYER_BUILD=ON -DPSX_RECOMP_UI=OFF -DPSX_ENABLE_VULKAN=OFF -DPSX_NETPLAY=OFF \
    -DZLIB_LIBRARY="$(cc -print-file-name=libz.a)" -DTTK_SPLIT_GAME_CODE=ON -DTTK_RECOMPILER="$build/recompiler/psxrecomp-game" \
    -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=$lto \
    -DCMAKE_C_FLAGS="$map $profile" -DCMAKE_CXX_FLAGS="$map $profile" \
    -DCMAKE_EXE_LINKER_FLAGS="$static $profile" -DPython3_EXECUTABLE="$python"
cmake --build "$build/$tree" --target psx-runtime --parallel "$jobs"
object="$build/game-train/game-code.o"
header="$build/$tree/game-code-key/psx_game_code_key.h"
# The check below compares with game code made with the headers of now. A new hook or header changes the key: that
# code is then compiled again, without training. Only a game that is played writes counts; these stay.
if [ $kind = train ] || { [ $kind = use ] && ! grep -q "$(sed -n 's/.*KEY "\([0-9a-f]*\)".*/\1/p' "$header")" "$object"; }; then
    "$python" "$source/tools/local/game_code.py" build --recompiler "$build/recompiler/psxrecomp-game" --jobs "$jobs" \
        --optimize 2 --train "$build/game-counts" --objects "$build/game-train" --output "$object"
fi
if [ $kind = train ]; then
    c++ -fprofile-generate -static-libgcc -Wl,--strip-debug "$build/$tree/player-link/program.o" "$object" \
        -lm -o "$build/$tree/Duke_Nukem__Time_to_Kill_Recompiled"
fi
# Not every linker stops when one half has a variable for each thread and the other
# one for all; the redraws would then write into the running game. It also counts
# the slow accesses to such variables that are left (game_code.THREAD_FLAGS).
if [ $kind != normal ]; then
    "$python" "$source/tools/release/link_program.py" --check "$build/$tree/player-link/program.o" "$object" \
        "$header"
fi
cc -O2 -s -Wall -o "$build/duke-ttk" "$source/tools/release/launcher.c"
