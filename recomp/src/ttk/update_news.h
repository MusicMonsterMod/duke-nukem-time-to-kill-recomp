// D24V: what is new in this version. Written once: WHAT'S NEW shows it, and
// tools/release/update_file.py puts the same lines into the signed update
// file. At most 8 lines of 56 letters, in the letters the menu has.
#pragma once
namespace ttk::update {
constexpr const char* news_version="0.1.0-beta.1";
constexpr const char* news_lines[]={
    "ICE HURTS, THEN FREEZES, AND DUKE KICKS, AS IN DUKE 3D",
    "THE GAME LOOKS FOR NEW VERSIONS ONCE A DAY",
    "STREAMER MODE: A FREE SONG IN THE INTRO",
    "ALL GUNS KEEP FIRING WHILE YOU LAND OR PUSH A CRATE",
    "DUKE NO LONGER TURNS BLUE BESIDE A FROZEN ENEMY",
};
}
