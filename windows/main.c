#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "system_info.h"
#include "renderer.h"

#define C_RESET "\033[0m"
#define C_CYAN  "\033[1;36m"
#define C_RED   "\033[1;31m"
#define C_GREEN "\033[1;32m"
#define C_YELLOW "\033[1;33m"
#define C_BLUE  "\033[1;34m"
#define C_WHITE "\033[1;37m"

static void enable_ansi(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (h != INVALID_HANDLE_VALUE && h != NULL && GetConsoleMode(h, &mode)) {
#ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    }
}

int main(int argc, char **argv) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count;

    if (argc > 1) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            puts("Aerofyl Fetch - native Windows 7 port");
            puts("Usage: fetch.exe [--help | --version]");
            puts("Drag the logo with the left mouse button to rotate it.");
            puts("Use the mouse wheel to adjust rotation; press any key to exit.");
            return 0;
        }
        if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0) {
            puts("Aerofyl Fetch Windows port 0.1.0");
            return 0;
        }
        fprintf(stderr, "fetch: unknown option: %s (try --help)\\n", argv[1]);
        return 2;
    }

    SetConsoleOutputCP(CP_UTF8);
    enable_ansi();

    count = fetch_win_collect_system_info(items, FETCH_WIN_INFO_ITEMS);
    if (!count) {
        fprintf(stderr, "fetch: could not collect system information.\n");
        return 1;
    }

    return fetch_win_render(items, count);

}
#endif
