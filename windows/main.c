#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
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

int main(void) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count;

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
