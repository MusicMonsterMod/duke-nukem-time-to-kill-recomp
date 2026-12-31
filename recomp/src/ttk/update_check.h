// D24V step 1, "look and tell": the game asks one address, at most once a day
// and only while the title is up, whether a newer version exists. It tells
// the player; update_install.h downloads, the launcher installs.
// Called from the game's own thread; the asking happens on another.
#pragma once
#include <string>
#include "update_install.h"
#include "update_news.h"
#include "update_rules.h"
namespace ttk::update {
enum class Look {Never,Looking,Newer,Newest,NoAnswer};
bool configured();          // an address and a key are built in
bool available();           // and this copy may use them (not Flatpak, not a developer's own launch)
bool looking_on();          // CHECK FOR UPDATES
void set_looking(bool on);
void title();               // the title is up: the day's look, if it is due
void look_now();            // CHECK NOW
Look look();                // the last look of this session
bool newer(News& out);      // a newer version is known (SKIP THIS VERSION hides it)
bool newest_seen(News& out);// the same without the skip, for CHECK NOW
bool ask_due();             // its page may open by itself
void asked();               // it did: not again in this session
void later();
void skip();
bool open_page();           // the download page, in the player's browser
bool question();            // the first start's question waits for its answer
void answer(bool on);       // it: CHECK FOR UPDATES on or off, never asked again
unsigned looks();           // diagnostics: how often this session asked the address
}
