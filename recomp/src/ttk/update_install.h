// D24V step 2: UPDATE fetches the download and hands it to the launcher, which
// installs it once the game has closed (tools/local/updater.py). Here nothing
// of the installed game is touched: one new file is written, checked and named.
// The launcher says what it can install, in the environment:
//   DNTTK_UPDATE_KIND   appimage, windows or tar; missing: only the page
//   DNTTK_UPDATE_FILE   where the download goes
//   DNTTK_UPDATE_PLACE  the folder the new version will need to write in
//   DNTTK_UPDATE_CODE   the game code this version has (another: a new setup)
//   DNTTK_UPDATE_PAGE   (Windows) the file in which it names the process of its page
//   DNTTK_UPDATE_PROOF  (a new version's first start) the file that says that
//                       the title was reached
#pragma once
#include <cstdint>
#include <string>
#include "update_rules.h"
namespace ttk::update {
enum class Install {Idle,Loading,Checking,Ready,Canceled,Failed};
bool can_install(const News& n);        // UPDATE installs; false: it opens the page
bool long_setup(const News& n);         // the new version builds its game code again
void install(const News& n);            // starts, or fails with a reason
void install_cancel();
void install_forget();                  // back to Idle
Install installing();
std::string install_problem();          // a line for the player
void install_progress(uint64_t& have,uint64_t& all);
bool handed_over();                     // Windows: the launcher's page has the keyboard, the game may close
void prove();                           // the title is there
}
