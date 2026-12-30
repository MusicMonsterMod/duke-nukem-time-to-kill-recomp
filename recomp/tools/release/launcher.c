/* D24K: the file the player starts. It hands over to the launcher in app/
 * (player.py on the packed Python) and is nothing else: no window, no
 * messages of its own unless that start fails.
 * D24V: an update puts its program folder beside app/ and names it in
 * app-now.txt (tools/local/updater.py): the folder, then the BUILD of the app/
 * it came after. Another BUILD in app/: a newer download was unpacked over this
 * folder by hand, and app/ is started. No such file: app/, or else any app-*. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* First line of a small file, or an empty text; `second`: the line after it. */
static void lines(FILE *f, char *first, char *second) {
    first[0] = second[0] = 0;
    if (!f) return;
    if (fgets(first, 64, f)) first[strcspn(first, "\r\n")] = 0;
    if (fgets(second, 64, f)) second[strcspn(second, "\r\n")] = 0;
    fclose(f);
}
/* A folder of ours and nothing else: app-1.2.3-beta.4 */
static int named(const char *s) {
    return !strncmp(s, "app-", 4) && s[4] >= '0' && s[4] <= '9' && strspn(s + 4, "0123456789abcdefghijklmnopqrstuvwxyz.-") == strlen(s + 4) &&
           !strstr(s, "..") && !strstr(s, ".part");
}

#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
static wchar_t path[32768 + 128];
static FILE *look(const wchar_t *dir, const char *folder, const wchar_t *file) {
    _snwprintf(path, 32768 + 127, L"%ls\\%hs%ls", dir, folder, file);
    return _wfopen(path, L"rb");
}
static int whole(const wchar_t *dir, const char *folder) {
    FILE *f = look(dir, folder, L"\\tools\\local\\player.py");
    if (f) fclose(f);
    return f != NULL;
}
static void choose(const wchar_t *dir, char *app) {
    static char now[64], after[64], build[64], none[64];
    WIN32_FIND_DATAW found;
    HANDLE all;
    lines(look(dir, "app-now.txt", L""), now, after);
    lines(look(dir, "app", L"\\BUILD"), build, none);
    if (named(now) && whole(dir, now) && (!build[0] || !strcmp(build, after))) {strcpy(app, now); return;}
    strcpy(app, "app");
    if (whole(dir, app)) return;
    _snwprintf(path, 32768 + 127, L"%ls\\app-*", dir);
    if ((all = FindFirstFileW(path, &found)) == INVALID_HANDLE_VALUE) return;
    do {
        snprintf(now, sizeof now, "%ls", found.cFileName);
        if (named(now) && whole(dir, now)) strcpy(app, now);
    } while (FindNextFileW(all, &found));
    FindClose(all);
}
int WINAPI wWinMain(HINSTANCE self, HINSTANCE before, PWSTR args, int show) {
    static const DWORD pauses[4] = {200, 500, 1000, 2000};
    static wchar_t dir[32768], line[65536], text[256];
    static char app[64];
    STARTUPINFOW start = {0};
    PROCESS_INFORMATION child;
    DWORD code = 1, error;
    wchar_t *slash;
    int i;
    (void)self; (void)before; (void)show;
    if (!GetModuleFileNameW(NULL, dir, 32768) || !(slash = wcsrchr(dir, L'\\'))) return 1;
    *slash = 0;
    start.cb = sizeof start;
    choose(dir, app);
    _snwprintf(line, 65535, L"\"%ls\\%hs\\python\\pythonw.exe\" -X utf8 -E -s -B \"%ls\\%hs\\tools\\local\\player.py\" %ls", dir, app, dir, app, args);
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
#include <dirent.h>
#include <limits.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
static FILE *look(const char *dir, const char *folder, const char *file) {
    static char path[PATH_MAX + 128];
    snprintf(path, sizeof path, "%s/%s%s", dir, folder, file);
    return fopen(path, "rb");
}
static int whole(const char *dir, const char *folder) {
    FILE *f = look(dir, folder, "/tools/local/player.py");
    if (f) fclose(f);
    return f != NULL;
}
static void choose(const char *dir, char *app) {
    static char now[64], after[64], build[64], none[64];
    struct dirent *e;
    DIR *all;
    lines(look(dir, "app-now.txt", ""), now, after);
    lines(look(dir, "app", "/BUILD"), build, none);
    if (named(now) && whole(dir, now) && (!build[0] || !strcmp(build, after))) {strcpy(app, now); return;}
    strcpy(app, "app");
    if (whole(dir, app) || !(all = opendir(dir))) return;
    while ((e = readdir(all)))
        if (strlen(e->d_name) < sizeof now && named(e->d_name) && whole(dir, e->d_name)) strcpy(app, e->d_name);
    closedir(all);
}
int main(int argc, char **argv) {
    static char app[64];
    static char self[PATH_MAX], python[PATH_MAX + 128], script[PATH_MAX + 128];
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
    choose(self, app);
    snprintf(python, sizeof python, "%s/%s/python/bin/python3", self, app);
    snprintf(script, sizeof script, "%s/%s/tools/local/player.py", self, app);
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
