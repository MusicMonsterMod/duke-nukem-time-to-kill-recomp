# D59B: the native tests that need no SDL3, generated game code or retail
# data. One definition for both builds: the main build (recomp/CMakeLists.txt,
# EXCLUDE_FROM_ALL) and the standalone project beside this file, which CI
# builds and runs (tests/native/CMakeLists.txt).
# Needs TTK_SOURCE_ROOT (the recomp directory), PSXRECOMP_ROOT and
# TTK_PORTABLE_TEST_EXCLUDE (EXCLUDE_FROM_ALL or empty).
set(TTK_PORTABLE_TESTS ttk-flash-test ttk-automap-test ttk-console-syntax-test ttk-xa-test ttk-media-test ttk-unlock-test ttk-prop-box-test ttk-slot-picture-test ttk-rumble-test ttk-stick-test ttk-menu-stick-test ttk-power-saver-test ttk-switch-back-test ttk-memcard-test ttk-update-rules-test)

# Screen flash rules (D23F).
add_executable(ttk-flash-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/screen_flash_native.cpp)
target_include_directories(ttk-flash-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-flash-test PRIVATE -UNDEBUG)
target_compile_features(ttk-flash-test PRIVATE cxx_std_17)

# D09C: the controller rumble mixer.
add_executable(ttk-rumble-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/rumble_native.cpp)
target_include_directories(ttk-rumble-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-rumble-test PRIVATE -UNDEBUG)
target_compile_features(ttk-rumble-test PRIVATE cxx_std_17)

# D24W6: the notice of a braked processor, and its clock.
add_executable(ttk-power-saver-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/power_saver_native.cpp)
target_include_directories(ttk-power-saver-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_features(ttk-power-saver-test PRIVATE cxx_std_17)

# D24AA: a memory card that is there is never replaced by a blank one.
add_executable(ttk-memcard-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/card_guard_native.c ${PSXRECOMP_ROOT}/runtime/src/memcard.c)
target_include_directories(ttk-memcard-test PRIVATE ${PSXRECOMP_ROOT}/runtime/include)

# D24W4: the window goes away and comes back.
add_executable(ttk-switch-back-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/switch_back_native.cpp)
target_include_directories(ttk-switch-back-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_features(ttk-switch-back-test PRIVATE cxx_std_17)

# D09F: the left stick's rebound after a quick release.
add_executable(ttk-stick-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/stick_spring_native.cpp)
target_include_directories(ttk-stick-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-stick-test PRIVATE -UNDEBUG)
target_compile_features(ttk-stick-test PRIVATE cxx_std_17)

# D19AO: the left stick as a menu's d-pad.
add_executable(ttk-menu-stick-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/menu_stick_native.cpp)
target_include_directories(ttk-menu-stick-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-menu-stick-test PRIVATE -UNDEBUG)
target_compile_features(ttk-menu-stick-test PRIVATE cxx_std_17)

# D70: the level map's builder on a synthetic level (no retail data).
add_executable(ttk-automap-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/automap_native.cpp ${TTK_SOURCE_ROOT}/src/ttk/automap_build.cpp)
target_include_directories(ttk-automap-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_options(ttk-automap-test PRIVATE -UNDEBUG)
target_compile_features(ttk-automap-test PRIVATE cxx_std_17)

# D26L2: the console's syntax classifier, its run-time names stubbed.
add_executable(ttk-console-syntax-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/console_syntax_native.cpp ${TTK_SOURCE_ROOT}/src/ttk/console_syntax.cpp)
target_include_directories(ttk-console-syntax-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-console-syntax-test PRIVATE -UNDEBUG)
target_compile_features(ttk-console-syntax-test PRIVATE cxx_std_17)

# Concurrent XA streams in the runtime's audio mixer.
add_executable(ttk-xa-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/concurrent_xa_native.c)
target_include_directories(ttk-xa-test PRIVATE ${PSXRECOMP_ROOT}/runtime/include)
target_compile_options(ttk-xa-test PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
target_link_options(ttk-xa-test PRIVATE -Wl,--gc-sections)

# D18F: the movie decoder and STR demultiplexer on synthetic frames and sectors.
add_executable(ttk-media-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/movie_media_native.cpp
    ${TTK_SOURCE_ROOT}/src/ttk/movie_codec.cpp ${TTK_SOURCE_ROOT}/src/ttk/movie_str.cpp)
target_include_directories(ttk-media-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-media-test PRIVATE -UNDEBUG)
target_compile_features(ttk-media-test PRIVATE cxx_std_17)

# D26O: dnunlock's level tables and door rules.
add_executable(ttk-unlock-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/unlock_rules_native.cpp)
target_include_directories(ttk-unlock-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-unlock-test PRIVATE -UNDEBUG)
target_compile_features(ttk-unlock-test PRIVATE cxx_std_17)

# D10J: which props hide Duke and which panels stop the third-person lens.
add_executable(ttk-prop-box-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/prop_box_native.cpp)
target_include_directories(ttk-prop-box-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk ${PSXRECOMP_ROOT}/runtime/include)
target_compile_options(ttk-prop-box-test PRIVATE -UNDEBUG)
target_compile_features(ttk-prop-box-test PRIVATE cxx_std_17)

# D19Z13: save previews in their true proportions, and the menu pages' frame.
add_executable(ttk-slot-picture-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/slot_picture_native.cpp)
target_include_directories(ttk-slot-picture-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk)
target_compile_options(ttk-slot-picture-test PRIVATE -UNDEBUG)
target_compile_features(ttk-slot-picture-test PRIVATE cxx_std_17)

# D24V: the signed update file's rules, and the fetch against a local server.
add_executable(ttk-update-rules-test ${TTK_PORTABLE_TEST_EXCLUDE} ${TTK_SOURCE_ROOT}/tests/local/update_rules_native.cpp
    ${TTK_SOURCE_ROOT}/third_party/monocypher/monocypher.c ${TTK_SOURCE_ROOT}/third_party/monocypher/monocypher-ed25519.c)
target_include_directories(ttk-update-rules-test PRIVATE ${TTK_SOURCE_ROOT}/src/ttk ${TTK_SOURCE_ROOT}/third_party/monocypher)
target_compile_options(ttk-update-rules-test PRIVATE -UNDEBUG)
target_compile_features(ttk-update-rules-test PRIVATE cxx_std_17)
