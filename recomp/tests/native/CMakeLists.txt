# D59B: standalone build of the portable native tests (portable_tests.cmake),
# for CI and any machine without the disc, the generated game code or SDL3:
#   cmake -S recomp/tests/native -B /tmp/ttk-native -G Ninja
#   cmake --build /tmp/ttk-native && ctest --test-dir /tmp/ttk-native --output-on-failure
# The patched framework must be applied first (apply_runtime_patches.py).
cmake_minimum_required(VERSION 3.20)
project(ttk_portable_tests C CXX)
get_filename_component(TTK_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(PSXRECOMP_ROOT "${TTK_SOURCE_ROOT}/psxrecomp")
set(TTK_PORTABLE_TEST_EXCLUDE "")
include("${CMAKE_CURRENT_SOURCE_DIR}/portable_tests.cmake")
enable_testing()
foreach(test ${TTK_PORTABLE_TESTS})
    add_test(NAME ${test} COMMAND ${test})
endforeach()
