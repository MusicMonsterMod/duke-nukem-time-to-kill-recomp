cmake_minimum_required(VERSION 3.20)
project(duke_nukem_time_to_kill_recomp LANGUAGES C CXX)

# D24M: the redraw threads' own variables (PSX_RL) are reached through the thread register. Intel's performance cores do
# about one such access a cycle, against three ordinary loads, and the emulation thread was 5 to 12 percent slower for it.
# With this option a function loads the thread's address once and uses ordinary addresses. ARM and Windows work that way
# without it, and macOS calls a function. The link needs it too: whole-program optimization makes the machine code there.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND NOT WIN32 AND NOT APPLE)
    include(CheckCCompilerFlag)
    check_c_compiler_flag(-mno-tls-direct-seg-refs PSX_HAS_NO_TLS_DIRECT_SEG_REFS)
    if(PSX_HAS_NO_TLS_DIRECT_SEG_REFS)
        add_compile_options(-mno-tls-direct-seg-refs)
        add_link_options(-mno-tls-direct-seg-refs)
    endif()
endif()

# Keep debug symbols/server in the player build, but optimize the generated
# instruction helpers for throughput. The opening scene exhausted its CPU
# budget with the default RelWithDebInfo -O2 build (D17B, 2026-10-03).
# Preserve additional caller-supplied flags and non-GNU compiler defaults.
foreach(_ttk_lang C CXX)
    if(CMAKE_${_ttk_lang}_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        string(REGEX REPLACE "(^| )-O2( |$)" "\\1-O3\\2"
            CMAKE_${_ttk_lang}_FLAGS_RELWITHDEBINFO "${CMAKE_${_ttk_lang}_FLAGS_RELWITHDEBINFO}")
    endif()
endforeach()

set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH
    "Path to psxrecomp")

# --- Opt-in product surfaces (OFF by default in the framework) -------------
# Scaffold prompts / flags fill these. Without recomp-ui, PSX_RECOMP_UI is OFF.
# Setup-host CI requires WIZARD_CMAKE_BLOCK / ENABLE_SETUP_WIZARD (FORCE_SETUP_HOST
# alone does not open first-run / Generate & rebuild).
# recomp-ui submodule present (PSX_RECOMP_UI defaults ON).
# Full netplay UI — enable after adding recomp-ui + testing:
# if(EXISTS "${PSXRECOMP_ROOT}/lib/recomp-net/CMakeLists.txt")
#     set(PSX_NETPLAY ON CACHE BOOL "…" FORCE)
# endif()
# D24I: the release holds no game code. The build ends in one object with all
# the rest; the first start makes the game code from the player's disc and links
# the two (tools/local/game_code.py). Off (the default, and every developer
# build): the generated C is compiled and linked here.
# The windows' identity for desktops. Provisional. The packages name it as well:
# packaging/linux/build_packages.py.
set(TTK_APP_ID "io.github.musicmonstermod.DukeTTKRecomp")
option(TTK_SPLIT_GAME_CODE "Release program without game code or disc packs" OFF)
if(TTK_SPLIT_GAME_CODE)
    set(PSX_GAME_CODE_LATER ON CACHE BOOL "Leave the generated game code to a later link" FORCE)
    set(PSX_GAME_CODE_KEY_DIR "${CMAKE_BINARY_DIR}/game-code-key")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(TTK_RECOMPILER "${CMAKE_CURRENT_SOURCE_DIR}/build-recompiler/psxrecomp-game${CMAKE_EXECUTABLE_SUFFIX}"
        CACHE FILEPATH "The recompiler shipped with this program")
    add_custom_target(ttk-game-code-key
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/game_code.py" key
            --recompiler "${TTK_RECOMPILER}" --header "${PSX_GAME_CODE_KEY_DIR}/psx_game_code_key.h"
        BYPRODUCTS "${PSX_GAME_CODE_KEY_DIR}/psx_game_code_key.h"
        COMMENT "Checking the game code key" VERBATIM)
    # The program as one object for the player's own link, then as it is shipped.
    set(CMAKE_CXX_LINK_EXECUTABLE "\"${Python3_EXECUTABLE}\" \"${CMAKE_CURRENT_SOURCE_DIR}/tools/release/link_program.py\" \
<CMAKE_CXX_COMPILER> <FLAGS> <CMAKE_CXX_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>")
endif()
set(PSX_SETUP_WIZARD ON CACHE BOOL
    "Advertise first-run setup wizard + Generate & rebuild in recomp-ui" FORCE)
# D24I: OpenBIOS is the only BIOS this program links, so a retail image is never
# looked for, asked for or used, whatever a settings file or --bios names.
set(PSXRECOMP_BIOS_STEMS "OpenBIOS" CACHE STRING "Recompiled BIOS stems to link" FORCE)
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

psxrecomp_add_game_runtime(psx-runtime
    # ENABLE_NETPLAY_IF_PRESENT
    # NETPLAY_LOBBY_URL "ws://netplay.retcomm.net:8765"
    ENABLE_SETUP_WIZARD
    WINDOW_TITLE "Duke Nukem: Time to Kill - Recompiled"
    EXE_NAME "Duke_Nukem__Time_to_Kill_Recompiled"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 2
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    GEN_MARKER "generated/SLUS_005.83_dispatch.c"
    GEN_FULL_GLOB "generated/SLUS_005.83_full_*.c"
)

# D24N: Windows executable resources beside the icon: UTF-8 paths and the version.
if(WIN32)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" TTK_VERSION_TEXT)
    string(STRIP "${TTK_VERSION_TEXT}" TTK_VERSION_TEXT)
    string(REGEX MATCHALL "[0-9]+" _ttk_version_parts "${TTK_VERSION_TEXT}")
    list(APPEND _ttk_version_parts 0 0 0 0)
    list(SUBLIST _ttk_version_parts 0 4 _ttk_version_parts)
    list(JOIN _ttk_version_parts "," TTK_RC_VERSION)
    set(TTK_FILE_NAME "Duke_Nukem__Time_to_Kill_Recompiled.exe")
    configure_file(assets/windows/app.rc.in "${CMAKE_CURRENT_BINARY_DIR}/ttk_app.rc" @ONLY)
    target_sources(psx-runtime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/ttk_app.rc")
    target_link_libraries(psx-runtime PRIVATE winhttp ole32)   # D24V: update_fetch.cpp, update_save.cpp
endif()

# D15: retain projection provenance through resident mesh drawing/subdivision.
# Compile authored build definitions, never edit generated C or change save ABI.
# D23F developer calibration build: measure the accurate model instead.
set_property(SOURCE "${PSXRECOMP_ROOT}/runtime/src/gpu.c" APPEND PROPERTY COMPILE_DEFINITIONS PSX_GAME_TTK=1)

option(TTK_FT_CALIBRATE "D23F: build the accurate-model timing calibration (developer only)" OFF)
if(TTK_FT_CALIBRATE)
    set(_ttk_timing_header fast_timing_calibrate.h)
else()
    set(_ttk_timing_header fast_timing.h)
endif()
set(_ttk_generated_mesh "")
if(TTK_SPLIT_GAME_CODE)
    add_dependencies(psx-runtime ttk-game-code-key)
    set_property(TARGET psx-runtime APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/release/link_program.py")
    target_sources(psx-runtime PRIVATE src/ttk/setup_ui.cpp)
else()
    # The same flags for the later link: tools/local/game_code.py.
    file(GLOB _ttk_generated_mesh "${CMAKE_CURRENT_SOURCE_DIR}/generated/SLUS_005.83_full_*.c")
endif()
foreach(_ttk_source IN LISTS _ttk_generated_mesh)
    file(STRINGS "${_ttk_source}" _ttk_mesh_entry REGEX "^void func_800(10000|11020|1205C|12960)")
    if(_ttk_mesh_entry)
        set_property(SOURCE "${_ttk_source}" APPEND PROPERTY COMPILE_DEFINITIONS PSX_PGXP=1)
    endif()
    # D23F: optional fast CPU timing for the game code (runtime-selected,
    # Modernized gameplay only). The generated C itself is unchanged.
    set_property(SOURCE "${_ttk_source}" APPEND PROPERTY COMPILE_OPTIONS
        -include "${CMAKE_CURRENT_SOURCE_DIR}/src/ttk/${_ttk_timing_header}")
    set_property(SOURCE "${_ttk_source}" APPEND PROPERTY OBJECT_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ttk/${_ttk_timing_header}")
endforeach()
target_sources(psx-runtime PRIVATE src/ttk/fast_timing.c)
if(TTK_FT_CALIBRATE)
    set_property(SOURCE src/ttk/fast_timing.c APPEND PROPERTY COMPILE_DEFINITIONS TTK_FT_CALIBRATE=1)
endif()

# Repair the pinned fetched SDL3 X11 raw-event millisecond/nanosecond mismatch.
# Never modify an installed/system SDL library.
if(PSX_SDL3 AND SDL3_SOURCE_DIR AND EXISTS "${SDL3_SOURCE_DIR}/src/video/x11/SDL_x11events.c")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    execute_process(COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/fix_sdl_x11_time.py" "${SDL3_SOURCE_DIR}"
        RESULT_VARIABLE _ttk_sdl_time_result)
    if(NOT _ttk_sdl_time_result EQUAL 0)
        message(FATAL_ERROR "SDL3 X11 timestamp repair needs review")
    endif()
endif()

# Stage runtime configs next to the exe for direct build/ launches. Only copy
# files that exist — never fail POST_BUILD when game_options.toml is absent.
foreach(_PSX_RUNTIME_CONFIG game.toml game_options.toml)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}")
        add_custom_command(TARGET psx-runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}"
                "$<TARGET_FILE_DIR:psx-runtime>/${_PSX_RUNTIME_CONFIG}"
            COMMENT "Staging ${_PSX_RUNTIME_CONFIG}"
            VERBATIM)
    endif()
endforeach()

# Time to Kill-specific, byte-guarded movie-ring wait acceleration.
target_sources(psx-runtime PRIVATE src/ttk/fmv_poll.c src/ttk/scene_lifetime.cpp)
# Title-owned preloaded mod packages (D14 widescreen hook), staged after the
# framework catalog so they sit beside the executable in mods/packages.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded/packages")
    add_custom_command(TARGET psx-runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded/packages"
            "$<TARGET_FILE_DIR:psx-runtime>/mods/packages"
        COMMENT "Staging Time to Kill preloaded mod packages"
        VERBATIM)
endif()

# Native MOVIE.OVR shard (intro FMV decoder). Its cache namespace includes the
# game.local.toml hook list, so re-check it after every runtime build instead of
# only from build.py; a stranded shard silently drops the intro to the
# interpreter. Skips without a prepared disc/recompiler; a failed compile fails
# the build. See documentation/59-fmv-shard-namespace.md.
# D24N: a cross-build cannot use this computer's shards (tools/local/build_windows.py makes its own).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(NOT TTK_SPLIT_GAME_CODE AND NOT CMAKE_CROSSCOMPILING)   # D24J: the first start makes both shards
add_custom_target(ttk-movie-shard ALL
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_movie_overlay.py"
        --if-ready --quiet
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Checking the native movie shard"
    VERBATIM)
add_dependencies(ttk-movie-shard psx-runtime)

# The geometry library modifies two opcodes during initialization. Retain an
# exactly guarded native version so fresh games do not fall back to interpreting
# this hot routine, and keep it in the same checked cache namespace as the FMV.
add_custom_target(ttk-math-shard ALL
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_math_overlay.py"
        --if-ready --quiet
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Checking the initialized geometry math shard"
    VERBATIM)
add_dependencies(ttk-math-shard psx-runtime)
endif()

# D04 PC action input; framework seams are retained in patches/.
target_sources(psx-runtime PRIVATE src/ttk/pc_input.cpp src/ttk/modern_controls.cpp src/ttk/weapon_aim.cpp src/ttk/near_clip.cpp src/ttk/sky_widescreen.cpp src/ttk/sky_borrow.cpp src/ttk/disc_palettes.cpp src/ttk/hog_forecourt.cpp src/ttk/wall_art.cpp src/ttk/gas_widescreen.cpp src/ttk/frame_replay.cpp src/ttk/loading_logo.cpp src/ttk/native_pose.cpp src/ttk/screen_flash.cpp src/ttk/rumble.cpp src/ttk/frontend_input.cpp src/ttk/level_select.cpp src/ttk/game_menu.cpp src/ttk/menu_click.cpp src/ttk/driver_notice.cpp src/ttk/power_saver.cpp src/ttk/power_request.cpp src/ttk/switch_back.cpp src/ttk/sound_test_audio.cpp src/ttk/menu_latency.cpp src/ttk/live_env.cpp src/ttk/anim_override.cpp src/ttk/loading_widescreen.cpp src/ttk/water_pocket.cpp src/ttk/security_monitor.cpp src/ttk/prop_lights.cpp src/ttk/lamp_bake.cpp src/ttk/lamp_bake_map.cpp
    src/ttk/movie_player.cpp src/ttk/movie_codec.cpp src/ttk/movie_str.cpp src/ttk/pl_mpeg_impl.c   # D18F
    src/ttk/update_check.cpp src/ttk/update_fetch.cpp src/ttk/update_install.cpp src/ttk/update_save.cpp src/ttk/focus_handover.cpp third_party/monocypher/monocypher.c third_party/monocypher/monocypher-ed25519.c)   # D24V
set_source_files_properties(src/ttk/update_check.cpp src/ttk/update_fetch.cpp src/ttk/update_install.cpp src/ttk/game_menu.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/monocypher")
# D24V (developer): ask a server on this computer, believe a throwaway key.
set(TTK_UPDATE_TEST_ADDRESS "" CACHE STRING "D24V: http://127.0.0.1:PORT/... of a test server (developer only)")
set(TTK_UPDATE_TEST_KEY "" CACHE STRING "D24V: the public key of the test server's files (developer only)")
if(TTK_UPDATE_TEST_ADDRESS AND TTK_UPDATE_TEST_KEY)
    set_property(SOURCE src/ttk/update_check.cpp src/ttk/update_install.cpp APPEND PROPERTY COMPILE_DEFINITIONS
        TTK_UPDATE_TEST_ADDRESS="${TTK_UPDATE_TEST_ADDRESS}" TTK_UPDATE_TEST_KEY="${TTK_UPDATE_TEST_KEY}")
endif()
# D41D: level light files are edited in the source tree in a dev build. The
# release program finds both folders beside its packs (D24K).
if(TTK_SPLIT_GAME_CODE)
    target_compile_definitions(psx-runtime PRIVATE TTK_LIGHTS_DIR="" TTK_ATLAS_DIR="")
# D41D: level light files are edited in the source tree in a dev build.
# D24N: a build for another computer reads the copies beside the executable.
elseif(CMAKE_CROSSCOMPILING)
    target_compile_definitions(psx-runtime PRIVATE TTK_LIGHTS_DIR="" TTK_ATLAS_DIR="")
    foreach(_ttk_dir lights atlas audio/streamer)
        get_filename_component(_ttk_name "${_ttk_dir}" NAME)
        add_custom_command(TARGET psx-runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/${_ttk_dir}" "$<TARGET_FILE_DIR:psx-runtime>/${_ttk_name}"
            VERBATIM)
    endforeach()
else()
    target_compile_definitions(psx-runtime PRIVATE TTK_LIGHTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/lights")
    target_compile_definitions(psx-runtime PRIVATE TTK_ATLAS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/atlas")   # D61 goto landmarks
    set_property(SOURCE src/ttk/movie_player.cpp APPEND PROPERTY COMPILE_DEFINITIONS TTK_STREAMER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/streamer")   # D76
endif()
target_include_directories(psx-runtime PRIVATE src/ttk)
set_property(SOURCE "${PSXRECOMP_ROOT}/runtime/src/main.cpp" src/ttk/setup_ui.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSX_APP_ID="${TTK_APP_ID}")

# Explicit opt-in native input checks use the same SDL backend as the player.
if(TARGET SDL3::SDL3)
    add_executable(ttk-input-test EXCLUDE_FROM_ALL tests/local/pc_input_native.cpp src/ttk/pc_input.cpp src/ttk/driver_notice.cpp src/ttk/power_saver.cpp src/ttk/power_request.cpp src/ttk/live_env.cpp src/ttk/lamp_bake.cpp)
    target_include_directories(ttk-input-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-input-test PRIVATE PSX_SDL3=1)
    target_compile_features(ttk-input-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-input-test PRIVATE SDL3::SDL3)
    add_executable(ttk-lamp-bake-test EXCLUDE_FROM_ALL tests/local/lamp_bake_stop_native.cpp src/ttk/lamp_bake.cpp)
    target_include_directories(ttk-lamp-bake-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-lamp-bake-test PRIVATE PSX_SDL3=1)
    target_compile_options(ttk-lamp-bake-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-lamp-bake-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-lamp-bake-test PRIVATE SDL3::SDL3)
    add_executable(ttk-driver-notice-test EXCLUDE_FROM_ALL tests/local/driver_notice_native.cpp)   # D24L
    target_include_directories(ttk-driver-notice-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-driver-notice-test PRIVATE PSX_SDL3=1)
    target_compile_features(ttk-driver-notice-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-driver-notice-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-controls-test EXCLUDE_FROM_ALL tests/local/modern_controls_native.cpp
        src/ttk/modern_controls.cpp src/ttk/power_saver.cpp src/ttk/power_request.cpp src/ttk/near_clip.cpp src/ttk/screen_flash.cpp src/ttk/rumble.cpp src/ttk/live_env.cpp src/ttk/lamp_bake.cpp src/ttk/lamp_bake_map.cpp ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c
        ${PSXRECOMP_ROOT}/runtime/src/stall_log.c ${PSXRECOMP_ROOT}/runtime/src/host_time.c)
    target_include_directories(ttk-controls-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-controls-test PRIVATE PSX_SDL3=1 TTK_ATLAS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/atlas")
    target_compile_options(ttk-controls-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-controls-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-controls-test PRIVATE SDL3::SDL3)
endif()

# D59B: the portable native tests (flash, automap, console syntax, XA) are
# defined once in tests/native/portable_tests.cmake, also built by CI.
set(TTK_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(TTK_PORTABLE_TEST_EXCLUDE EXCLUDE_FROM_ALL)
include("${CMAKE_CURRENT_SOURCE_DIR}/tests/native/portable_tests.cmake")

if(TARGET SDL3::SDL3)
add_executable(ttk-near-test EXCLUDE_FROM_ALL tests/local/near_clip_native.cpp src/ttk/near_clip.cpp src/ttk/live_env.cpp src/ttk/lamp_bake_map.cpp
    ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
target_include_directories(ttk-near-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_options(ttk-near-test PRIVATE -UNDEBUG)
target_compile_features(ttk-near-test PRIVATE cxx_std_17)
target_compile_definitions(ttk-near-test PRIVATE PSX_SDL3=1)
target_link_libraries(ttk-near-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    # D24N: the drawing code's threads and locks, the same on every system.
    add_executable(ttk-lock-test EXCLUDE_FROM_ALL tests/local/psx_lock_native.c)
    target_include_directories(ttk-lock-test PRIVATE ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-lock-test PRIVATE PSX_SDL3=1)
    target_compile_features(ttk-lock-test PRIVATE c_std_11)
    target_link_libraries(ttk-lock-test PRIVATE SDL3::SDL3)
    add_executable(ttk-render-queue-test EXCLUDE_FROM_ALL tests/local/render_queue_native.c)
    add_executable(ttk-sleep-test EXCLUDE_FROM_ALL tests/local/host_sleep_native.c ${PSXRECOMP_ROOT}/runtime/src/host_time.c)
    add_executable(ttk-stall-test EXCLUDE_FROM_ALL tests/local/stall_log_native.c
        ${PSXRECOMP_ROOT}/runtime/src/stall_log.c ${PSXRECOMP_ROOT}/runtime/src/host_time.c)   # D24W1
    foreach(test ttk-render-queue-test ttk-sleep-test ttk-stall-test)
        target_include_directories(${test} PRIVATE ${PSXRECOMP_ROOT}/runtime/include ${PSXRECOMP_ROOT}/runtime/src)
        target_compile_definitions(${test} PRIVATE PSX_SDL3=1)
        target_compile_features(${test} PRIVATE c_std_11)
        target_link_libraries(${test} PRIVATE SDL3::SDL3)
    endforeach()
    if(WIN32)
        add_executable(ttk-freeze-stack-test EXCLUDE_FROM_ALL tests/local/freeze_stack_native.c)
        target_include_directories(ttk-freeze-stack-test PRIVATE ${PSXRECOMP_ROOT}/runtime/src)
        target_link_libraries(ttk-freeze-stack-test PRIVATE dbghelp user32)
    endif()
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-aim-test EXCLUDE_FROM_ALL tests/local/weapon_aim_native.cpp
        src/ttk/weapon_aim.cpp src/ttk/live_env.cpp ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
    target_include_directories(ttk-aim-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-aim-test PRIVATE PSX_SDL3=1)
    target_compile_options(ttk-aim-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-aim-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-aim-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-sky-test EXCLUDE_FROM_ALL tests/local/sky_widescreen_native.cpp src/ttk/sky_widescreen.cpp
        ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
    target_include_directories(ttk-sky-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_options(ttk-sky-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-sky-test PRIVATE cxx_std_17)
    target_compile_definitions(ttk-sky-test PRIVATE PSX_SDL3=1)
    target_link_libraries(ttk-sky-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-gas-test EXCLUDE_FROM_ALL tests/local/gas_widescreen_native.cpp src/ttk/gas_widescreen.cpp
        ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
    target_include_directories(ttk-gas-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_options(ttk-gas-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-gas-test PRIVATE cxx_std_17)
    target_compile_definitions(ttk-gas-test PRIVATE PSX_SDL3=1)
    target_link_libraries(ttk-gas-test PRIVATE SDL3::SDL3)
endif()

add_executable(ttk-scene-test EXCLUDE_FROM_ALL tests/local/scene_lifetime_native.cpp
    src/ttk/scene_lifetime.cpp ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
target_include_directories(ttk-scene-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_options(ttk-scene-test PRIVATE -UNDEBUG)
target_compile_features(ttk-scene-test PRIVATE cxx_std_17)

# Title-specific cheat feedback uses the existing host OSD without launcher UI.
set_source_files_properties("${PSXRECOMP_ROOT}/runtime/src/host_osd.c" PROPERTIES COMPILE_DEFINITIONS TTK_CHEAT_OSD=1)

# Modernized text and inventory art. D24A: no Duke Nukem 3D art and no research/
# input. Fonts and HUD icons are extracted from the player's own prepared disc
# (disc/, made by build.py) at build time; never committed. Without a prepared
# disc the runtime keeps its generic host font and the switcher shows no icons.
target_sources(psx-runtime PRIVATE src/ttk/ttk_font.cpp src/ttk/inventory_hud.cpp src/ttk/savestate_panel.cpp src/ttk/console_syntax.cpp)
target_sources(psx-runtime PRIVATE src/ttk/hidden_level_sound.cpp src/ttk/hidden_level_look.cpp src/ttk/automap.cpp src/ttk/automap_build.cpp src/ttk/challenge_era.cpp src/ttk/belfry_bells.cpp)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(TTK_DISC_IMAGE "${CMAKE_CURRENT_SOURCE_DIR}/disc/time-to-kill.bin")
set(TTK_DISC_EXE "${CMAKE_CURRENT_SOURCE_DIR}/disc/SLUS_005.83")
if(EXISTS "${TTK_DISC_IMAGE}" AND EXISTS "${TTK_DISC_EXE}" AND NOT TTK_SPLIT_GAME_CODE)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-fonts.pack" "${CMAKE_CURRENT_BINARY_DIR}/ttk-fonts.json" "${CMAKE_CURRENT_BINARY_DIR}/ttk-ui.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_fonts.py"
            --image "${TTK_DISC_IMAGE}" --exe "${TTK_DISC_EXE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-fonts.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${TTK_DISC_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_fonts.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/fonts/microfont/3x5-Microfont_1D.png"
        VERBATIM)
    add_custom_target(ttk-font-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-fonts.pack" "${CMAKE_CURRENT_BINARY_DIR}/ttk-fonts.json" "${CMAKE_CURRENT_BINARY_DIR}/ttk-ui.pack")
    add_dependencies(psx-runtime ttk-font-assets)
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-icons.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
            --image "${TTK_DISC_IMAGE}" --exe "${TTK_DISC_EXE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-icons.pack"
            --png-dir "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-icons-review"
        DEPENDS "${TTK_DISC_IMAGE}" "${TTK_DISC_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/item-frame.png" "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/items/gadget-medkit.png"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/items/hud-steroids.png"
        VERBATIM)
    add_custom_target(ttk-inv-icon-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-icons.pack")
    add_dependencies(psx-runtime ttk-inv-icon-assets)
    # D17AO1: Duke Hill's sky (meshes and VRAM image) for painted skylights
    # in levels with no sky; loaded by sky_borrow.cpp. Retail-derived output.
    # D17CE2: with the city skyline (assets/sky, the project's own art).
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-sky.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_sky.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-sky.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_sky.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/sky/la-skyline.png"
        VERBATIM)
    add_custom_target(ttk-sky-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-sky.pack")
    add_dependencies(psx-runtime ttk-sky-assets)
    # D24J: the few palettes our own looks are made from (the teleporter pads'
    # disc and frame, FAMILY JEWELS' ridge); loaded by disc_palettes.cpp. Retail-derived.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-palettes.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_palettes.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-palettes.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_palettes.py"
        VERBATIM)
    add_custom_target(ttk-palette-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-palettes.pack")
    add_dependencies(psx-runtime ttk-palette-assets)
    # D45B, D24J: HOG HEAVEN's forecourt, laid out from the level's own pieces;
    # loaded by hog_forecourt.cpp. Retail-derived.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-court.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_court.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-court.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_court.py"
        VERBATIM)
    add_custom_target(ttk-court-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-court.pack")
    add_dependencies(psx-runtime ttk-court-assets)
    # D17CK: repaired wall tiles (DUKE HILL, HOG HEAVEN) and the faces that
    # take them; loaded by wall_art.cpp. Retail-derived output.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-walls.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_walls.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-walls.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_walls.py"
        VERBATIM)
    add_custom_target(ttk-wall-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-walls.pack")
    add_dependencies(psx-runtime ttk-wall-assets)
    # D18E: the era Duke costumes (cowboy, medieval, Roman) for the challenge
    # stages; loaded by challenge_era.cpp. Retail-derived output.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-costume.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_costume.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-costume.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_costume.py"
        VERBATIM)
    add_custom_target(ttk-costume-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-costume.pack")
    add_dependencies(psx-runtime ttk-costume-assets)
    # D61B: the shipped sounds the hidden levels lack (gadget group, menu
    # group, disabled ids); loaded by hidden_level_sound.cpp. Retail-derived.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-sound.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_sound.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-sound.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_sound.py"
        VERBATIM)
    add_custom_target(ttk-sound-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-sound.pack")
    add_dependencies(psx-runtime ttk-sound-assets)
    # D61B: textures for the hidden levels' untextured models (shipped twins'
    # blocks, the level's own, recomp/assets/hidden-levels); loaded by
    # hidden_level_look.cpp. Retail-derived.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-look.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_look.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-look.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_look.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/hidden-levels/true-grit-totem-wing.png"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/cart-skull.png"
        VERBATIM)
    add_custom_target(ttk-look-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-look.pack")
    add_dependencies(psx-runtime ttk-look-assets)
    # D08A51: the Holy Hand Grenade pickup for levels that never load it
    # (TIME TO KILL): level 6's mesh and art; loaded by hhg_look.inc. Retail-derived.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-hhg.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_hhg.py"
            --image "${TTK_DISC_IMAGE}" --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-hhg.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_hhg.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_look.py"
        VERBATIM)
    add_custom_target(ttk-hhg-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-hhg.pack")
    add_dependencies(psx-runtime ttk-hhg-assets)
    # D08K4: crouch-walk legs clips authored on Duke's skeleton from the owned disc
    # (ttk_crouch_walk.py);
    # loaded by anim_override.cpp as extra clips.
    add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-anim.pack"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_crouch_walk.py"
            --host-pack "${CMAKE_CURRENT_BINARY_DIR}/ttk-anim.pack"
        DEPENDS "${TTK_DISC_IMAGE}" "${TTK_DISC_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_crouch_walk.py" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/np_lite.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_anim.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_onehand_pullup.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_quick_kick.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_ladder_entry.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_wall_climb.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_pole_climb.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_prayer_kneel.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/ttk_walks.py"
        VERBATIM)
    add_custom_target(ttk-anim-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-anim.pack")
    add_dependencies(psx-runtime ttk-anim-assets)
endif()
# D24A: inventory switcher digits and % from the open 3x5 Microfont (CC0, tracked in
# assets/ui/fonts/microfont), generated in every build: no local or research input.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-digits.pack"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_digits.py"
        --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-digits.pack"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/fonts/microfont/3x5-Microfont_1D.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_digits.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
    VERBATIM)
add_custom_target(ttk-inv-digit-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-inv-digits.pack")
add_dependencies(psx-runtime ttk-inv-digit-assets)
# D08A5: mission item icons and the frame colors from the project's own art
# (assets/ui/items, item-frame.png), generated in every build.
file(GLOB TTK_MISSION_ICONS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/items/*")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-mission-items.pack"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_mission_items.py"
        --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-mission-items.pack"
    DEPENDS ${TTK_MISSION_ICONS} "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/item-frame.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_mission_items.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
    VERBATIM)
add_custom_target(ttk-mission-item-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-mission-items.pack")
add_dependencies(psx-runtime ttk-mission-item-assets)
# D53: the Duke 3D-style security TV atlas and camera frame from the project's
# own art (assets/ui/security-monitor, Photon Studio), generated in every build.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ttk-security-monitor.pack"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_security_monitor.py"
        --output "${CMAKE_CURRENT_BINARY_DIR}/ttk-security-monitor.pack"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/security-monitor/tv-atlas.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/security-monitor/camera-overlay-frame.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/security-monitor/camera-overlay-light.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_security_monitor.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/build_ttk_inv_icons.py"
    VERBATIM)
add_custom_target(ttk-security-monitor-assets DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/ttk-security-monitor.pack")
add_dependencies(psx-runtime ttk-security-monitor-assets)
if(TARGET SDL3::SDL3)
    add_executable(ttk-font-test EXCLUDE_FROM_ALL tests/local/ttk_font_native.cpp src/ttk/ttk_font.cpp)
    target_include_directories(ttk-font-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-font-test PRIVATE PSX_SDL3=1)
    target_compile_options(ttk-font-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-font-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-font-test PRIVATE SDL3::SDL3)
endif()


# live_env.cpp owns the SDL draw clock (D23N1), so it needs the player's SDL3.
if(TARGET SDL3::SDL3)
add_executable(ttk-live-env-test EXCLUDE_FROM_ALL tests/local/live_env_native.cpp src/ttk/live_env.cpp)
target_include_directories(ttk-live-env-test PRIVATE src/ttk)
target_compile_options(ttk-live-env-test PRIVATE -UNDEBUG)
target_compile_features(ttk-live-env-test PRIVATE cxx_std_17)
target_compile_definitions(ttk-live-env-test PRIVATE PSX_SDL3=1)
target_link_libraries(ttk-live-env-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-redraw-worker-test EXCLUDE_FROM_ALL tests/local/redraw_worker_native.c ${PSXRECOMP_ROOT}/runtime/src/psx_replay_local.c)
    target_include_directories(ttk-redraw-worker-test PRIVATE ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-redraw-worker-test PRIVATE PSX_SDL3=1)
    target_link_libraries(ttk-redraw-worker-test PRIVATE SDL3::SDL3)
endif()

if(TARGET SDL3::SDL3)
    add_executable(ttk-inventory-test EXCLUDE_FROM_ALL tests/local/inventory_hud_native.cpp
        src/ttk/inventory_hud.cpp src/ttk/ttk_font.cpp)
    target_include_directories(ttk-inventory-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_definitions(ttk-inventory-test PRIVATE PSX_SDL3=1)
    target_compile_options(ttk-inventory-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-inventory-test PRIVATE cxx_std_17)
    target_link_libraries(ttk-inventory-test PRIVATE SDL3::SDL3)
endif()

# D08A25: embed the selected licensed cue; no working-directory file lookup.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/night_vision_pcm.h"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/embed_night_vision_audio.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/night-vision-on.wav"
        "${CMAKE_CURRENT_BINARY_DIR}/night_vision_pcm.h"
    DEPENDS tools/local/embed_night_vision_audio.py assets/audio/night-vision-on.wav VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bio_mask_pcm.h"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/embed_night_vision_audio.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/bio-mask-toggle.wav"
        "${CMAKE_CURRENT_BINARY_DIR}/bio_mask_pcm.h" bio_mask
    DEPENDS tools/local/embed_night_vision_audio.py assets/audio/bio-mask-toggle.wav VERBATIM)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/piano_pcm.h"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/embed_night_vision_audio.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/piano.wav"
        "${CMAKE_CURRENT_BINARY_DIR}/piano_pcm.h" piano
    DEPENDS tools/local/embed_night_vision_audio.py assets/audio/piano.wav VERBATIM)
# D74: the belfry bell toll.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bell_toll_pcm.h"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/local/embed_night_vision_audio.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/bell-toll.wav"
        "${CMAKE_CURRENT_BINARY_DIR}/bell_toll_pcm.h" bell_toll
    DEPENDS tools/local/embed_night_vision_audio.py assets/audio/bell-toll.wav VERBATIM)
add_custom_target(ttk-night-vision-asset DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/night_vision_pcm.h" "${CMAKE_CURRENT_BINARY_DIR}/bio_mask_pcm.h" "${CMAKE_CURRENT_BINARY_DIR}/piano_pcm.h" "${CMAKE_CURRENT_BINARY_DIR}/bell_toll_pcm.h")
target_sources(psx-runtime PRIVATE src/ttk/night_vision_audio.cpp src/ttk/piano_audio.cpp src/ttk/bell_audio.cpp src/ttk/drill_ambience.cpp src/ttk/concurrent_music.cpp)
set_source_files_properties(src/ttk/night_vision_audio.cpp src/ttk/piano_audio.cpp src/ttk/bell_audio.cpp PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
add_dependencies(psx-runtime ttk-night-vision-asset)
if(TARGET SDL3::SDL3)
add_executable(ttk-audio-test EXCLUDE_FROM_ALL tests/local/night_vision_audio_native.cpp src/ttk/night_vision_audio.cpp src/ttk/piano_audio.cpp src/ttk/bell_audio.cpp src/ttk/drill_ambience.cpp)
target_include_directories(ttk-audio-test PRIVATE src/ttk "${CMAKE_CURRENT_BINARY_DIR}" ${PSXRECOMP_ROOT}/runtime/include)
target_compile_features(ttk-audio-test PRIVATE cxx_std_17)
target_compile_options(ttk-audio-test PRIVATE -UNDEBUG)
target_compile_definitions(ttk-audio-test PRIVATE PSX_SDL3=1)
target_link_libraries(ttk-audio-test PRIVATE SDL3::SDL3)
add_dependencies(ttk-audio-test ttk-night-vision-asset)
endif()

# D18F: the recomp's own movie decoder over the owned disc (developer tool,
# tools/local/movie_lab.py; note 657). Output is retail-derived and stays local.
add_executable(ttk-movie-dump EXCLUDE_FROM_ALL tools/local/movie_dump.cpp src/ttk/movie_codec.cpp src/ttk/movie_str.cpp
    ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
target_include_directories(ttk-movie-dump PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/src ${PSXRECOMP_ROOT}/runtime/include)
target_compile_features(ttk-movie-dump PRIVATE cxx_std_17)

if(TARGET SDL3::SDL3)
add_executable(ttk-music-test EXCLUDE_FROM_ALL tests/local/concurrent_music_native.cpp
    src/ttk/concurrent_music.cpp ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
target_include_directories(ttk-music-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_features(ttk-music-test PRIVATE cxx_std_17)
target_compile_options(ttk-music-test PRIVATE -UNDEBUG)
target_compile_definitions(ttk-music-test PRIVATE PSX_SDL3=1)
target_link_libraries(ttk-music-test PRIVATE SDL3::SDL3)
endif()


if(TARGET SDL3::SDL3)
    add_executable(ttk-loading-test EXCLUDE_FROM_ALL tests/local/loading_widescreen_native.cpp src/ttk/loading_widescreen.cpp
        ${PSXRECOMP_ROOT}/runtime/src/psx_sha256.c)
    target_include_directories(ttk-loading-test PRIVATE src/ttk ${PSXRECOMP_ROOT}/runtime/include)
    target_compile_options(ttk-loading-test PRIVATE -UNDEBUG)
    target_compile_features(ttk-loading-test PRIVATE cxx_std_17)
    target_compile_definitions(ttk-loading-test PRIVATE PSX_SDL3=1)
    target_link_libraries(ttk-loading-test PRIVATE SDL3::SDL3)
endif()

if(TTK_SPLIT_GAME_CODE)
    # The place of the game code: optimized with the rest, its empty functions
    # would be built into their callers.
    set_property(SOURCE "${PSXRECOMP_ROOT}/runtime/src/psx_game_code_none.c" APPEND PROPERTY COMPILE_OPTIONS
        $<$<C_COMPILER_ID:GNU,Clang,AppleClang>:-fno-lto>)
endif()

# D23AH (developer): PSX_NO_LTO_GLOB is a list of file patterns compiled without
# link-time optimization in an LTO build (tools/local/optimized_build.py), to
# find which sources change behavior under LTO. Empty (the default): no effect.
if(PSX_NO_LTO_GLOB)
    file(GLOB _ttk_no_lto ${PSX_NO_LTO_GLOB})
    foreach(_ttk_source IN LISTS _ttk_no_lto)
        set_property(SOURCE "${_ttk_source}" APPEND PROPERTY COMPILE_OPTIONS -fno-lto)
    endforeach()
    list(LENGTH _ttk_no_lto _ttk_no_lto_n)
    message(STATUS "PSX_NO_LTO_GLOB: ${_ttk_no_lto_n} sources without LTO")
endif()

# D24M: title sources with per-thread replay state register it; the native
# tests link that registry too.
get_property(_ttk_test_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(_ttk_test IN LISTS _ttk_test_targets)
    if(_ttk_test MATCHES "^ttk-.*-test$")
        target_sources(${_ttk_test} PRIVATE ${PSXRECOMP_ROOT}/runtime/src/psx_replay_local.c)
        target_include_directories(${_ttk_test} PRIVATE ${PSXRECOMP_ROOT}/runtime/include)
    endif()
endforeach()
