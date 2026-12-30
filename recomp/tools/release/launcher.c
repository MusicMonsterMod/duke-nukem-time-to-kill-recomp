/* D24K: the file the player starts. It hands over to the launcher in app/
 * (player.py on the packed Python) and is nothing else: no window, no
 * messages of its own unless that start fails. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
int WINAPI wWinMain(HINSTANCE self, HINSTANCE before, PWSTR args, int show) {
    static const DWORD pauses[4] = {200, 500, 1000, 2000};
    static wchar_t dir[32768], line[65536], text[256];
    STARTUPINFOW start = {0};
    PROCESS_INFORMATION child;
    DWORD code = 1, error;
    wchar_t *slash;
    int i;
    (void)self; (void)before; (void)show;
    if (!GetModuleFileNameW(NULL, dir, 32768) || !(slash = wcsrchr(dir, L'\\'))) return 1;
    *slash = 0;
    start.cb = sizeof start;
    _snwprintf(line, 65535, L"\"%ls\\app\\python\\pythonw.exe\" -X utf8 -E -s -B \"%ls\\app\\tools\\local\\player.py\" %ls", dir, dir, args);
    for (i = 0; !CreateProcessW(NULL, line, NULL, NULL, FALSE, 0, NULL, NULL, &start, &child); i++) {
        error = GetLastError();
        if (i < 4 && (error == 5 || error == 32 || error == 33 || error == 731)) {     /* game_code.START_AGAIN: refused, it did not run */
            Sleep(pauses[i]);
            continue;
        }
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
            wcscpy(text, L"The game's folder is incomplete. Please unpack the download again.");
        else if (error == 1260 || error == 4551 || (error >= 4556 && error <= 4559) || (error >= 4580 && error <= 4582))     /* game_code.refused_by */
            wcscpy(text, L"Windows does not let this program run: Smart App Control or another rule of this computer stopped it.\n\nREADME.txt says what that means.");
        else if (error == 225 || error == 226)
            wcscpy(text, L"An antivirus program stopped this program. Look in its history for what it found.\n\nREADME.txt says more.");
        else
            _snwprintf(text, 255, L"Windows could not start the game (error %lu).\n\nPlease start it again.", error);
        MessageBoxW(NULL, text, L"Duke Nukem: Time to Kill - Recompiled", MB_ICONERROR);
        return 1;
    }
    WaitForSingleObject(child.hProcess, INFINITE);
    GetExitCodeProcess(child.hProcess, &code);
    return (int)code;
}
#else
#include <limits.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
int main(int argc, char **argv) {
    static char self[PATH_MAX], python[PATH_MAX + 64], script[PATH_MAX + 64];
    char raw[PATH_MAX], *slash, **args;
    int i, n = 0;
#ifdef __APPLE__
    uint32_t size = sizeof raw;
    if (_NSGetExecutablePath(raw, &size)) return 1;
#else
    ssize_t got = readlink("/proc/self/exe", raw, sizeof raw - 1);
    if (got > 0) raw[got] = 0;
    else snprintf(raw, sizeof raw, "%s", argv[0]);
#endif
    if (!realpath(raw, self) || !(slash = strrchr(self, '/'))) return 1;
    *slash = 0;
    snprintf(python, sizeof python, "%s/app/python/bin/python3", self);
    snprintf(script, sizeof script, "%s/app/tools/local/player.py", self);
    args = calloc((size_t)argc + 6, sizeof *args);
    if (!args) return 1;
    args[n++] = python;
    args[n++] = "-E";   /* nothing of the player's own Python */
    args[n++] = "-s";
    args[n++] = "-B";
    args[n++] = script;
    for (i = 1; i < argc; ++i) args[n++] = argv[i];
    execv(python, args);
    fprintf(stderr, "The game's folder is incomplete (%s). Please unpack the download again.\n", python);
    return 1;
}
#endif
