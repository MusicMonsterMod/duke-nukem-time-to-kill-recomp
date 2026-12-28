#pragma once
// D24N: the setup window hands the keyboard over to the game it made. Windows
// gives the foreground to the desktop when its owner closes, and lets a program
// take it only while the owner allows that. Other systems need nothing: their
// window manager gives a new window the focus.
namespace ttk {
// The setup window calls it every frame. True: the game's window is there (or
// will not come), so the setup window can close.
bool focus_handover(unsigned long game);
}
