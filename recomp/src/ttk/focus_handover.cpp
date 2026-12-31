#include "focus_handover.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {
struct Search {DWORD process;HWND window;};
BOOL CALLBACK shown_window(HWND window,LPARAM data) {
    Search& s=*reinterpret_cast<Search*>(data);
    DWORD process=0;GetWindowThreadProcessId(window,&process);
    if(process!=s.process || !IsWindowVisible(window) || GetWindow(window,GW_OWNER))return TRUE;
    s.window=window;return FALSE;
}
}

bool ttk::focus_handover(unsigned long game) {
    static HANDLE process=OpenProcess(SYNCHRONIZE,FALSE,game);
    static const ULONGLONG began=GetTickCount64();
    static ULONGLONG seen=0;   // a game an antivirus program holds back has no window for minutes
    const ULONGLONG now=GetTickCount64();
    if(!process || WaitForSingleObject(process,0)==WAIT_OBJECT_0 || now-began>900000)return true;
    // Every frame: the player's next key or click takes the permission back. It is
    // refused when another program is in front, and the game then stays behind it.
    AllowSetForegroundWindow(game);
    Search s{game,nullptr};EnumWindows(shown_window,reinterpret_cast<LPARAM>(&s));
    if(!s.window)return false;
    if(!seen)seen=now;
    DWORD front=0;GetWindowThreadProcessId(GetForegroundWindow(),&front);
    return front==game || now-seen>2000;
}
#else
bool ttk::focus_handover(unsigned long) {return true;}
#endif
