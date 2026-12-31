// D24V: where the game looks for a newer version, and whose signature it
// believes. While the address or both keys are empty the whole feature is off:
// no connection, no menu row (update::configured). The keys are public Ed25519
// keys, 64 hex digits (tools/release/update_file.py new-key prints one). Two,
// so that a lost first key does not end the updates: a file signed with either
// is good.
#pragma once
namespace ttk::update {
#if defined(TTK_UPDATE_TEST_ADDRESS) && defined(TTK_UPDATE_TEST_KEY)
// A developer's build against a server on this computer (CMakeLists.txt).
constexpr const char* channel_address=TTK_UPDATE_TEST_ADDRESS;
constexpr const char* channel_keys[2]={TTK_UPDATE_TEST_KEY,""};
constexpr bool channel_test=true;
constexpr bool channel_install=true;
constexpr bool channel_install_windows=true;
#else
constexpr const char* channel_address="https://musicmonstermod.github.io/duke-nukem-time-to-kill-recomp/update.txt";
constexpr const char* channel_keys[2]={"61bde477adbaf0e9f2f43d03ddab4447e66e06772209fbaac76849b76c1bb3ee",
                                       "fc9a6dd5f2980689d87769ce934723d2f9a0c504cc1b34cd5b146bae3bb0f690"};
constexpr bool channel_test=false;   // a real build only ever asks an https address
// Step 2, installing: false: UPDATE opens the download page, as in step 1.
constexpr bool channel_install=true;           // AppImage and tar.gz
constexpr bool channel_install_windows=true;    // proven on real Windows 11 (update_test_windows.py)
#endif
}
