#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "system_info.h"

#define C_RESET "\033[0m"
#define C_CYAN  "\033[1;36m"
#define C_BLUE  "\033[1;34m"
#define C_GREEN "\033[1;32m"
#define C_RED   "\033[1;31m"
#define C_YELLOW "\033[1;33m"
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

/* Fastfetch-inspired two-column layout. The final 3D renderer will occupy
   this same left-hand canvas; keep system information independent of it. */
static void print_logo_row(int row) {
    static const char *logo[] = {
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        "",
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        ""
    };
    if (row >= 0 && row < (int)(sizeof(logo) / sizeof(logo[0])))
        fputs(logo[row], stdout);
}

int main(void) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count, row, rows;
    SetConsoleOutputCP(CP_UTF8);
    enable_ansi();
    count = fetch_win_collect_system_info(items, FETCH_WIN_INFO_ITEMS);
    if (!count) {
        fprintf(stderr, "fetch: could not collect system information.\\n");
        return 1;
    }

    rows = count + 2;
    if (rows < 8) rows = 8;
    for (row = 0; row < rows; ++row) {
        print_logo_row(row);
        if (row == 0) {
            printf("   " C_CYAN "Windows Fetch" C_RESET "  " C_WHITE "Live system information" C_RESET);
        } else if (row == 1) {
            printf("   " C_CYAN "---------------------" C_RESET);
        } else if (row - 2 < count) {
            int i = row - 2;
            printf("   " C_CYAN "%-16s" C_RESET " " C_WHITE "%s" C_RESET,
                   items[i].label, items[i].value);
        }
        putchar('\\n');
    }
    return 0;
}ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "system_info.h"

#define C_RESET "\033[0m"
#define C_CYAN  "\033[1;36m"
#define C_BLUE  "\033[1;34m"
#define C_GREEN "\033[1;32m"
#define C_RED   "\033[1;31m"
#define C_YELLOW "\033[1;33m"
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

/* Fastfetch-inspired two-column layout. The final 3D renderer will occupy
   this same left-hand canvas; keep system information independent of it. */
static void print_logo_row(int row) {
    static const char *logo[] = {
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        " " C_RED    "####" C_RESET "  " C_GREEN "####" C_RESET,
        "",
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        " " C_BLUE   "####" C_RESET "  " C_YELLOW "####" C_RESET,
        ""
    };
    if (row >= 0 && row < (int)(sizeof(logo) / sizeof(logo[0])))
        fputs(logo[row], stdout);
}

int main(void) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count, i;
    SetConsoleOutputCP(CP_UTF8);
    enable_ansi();
    count = fetch_win_collect_system_info(items, FETCH_WIN_INFO_ITEMS);

    for (i = 0; i < count; ++i) {
        print_logo_row(i);
        if (i == 0)
            printf("   " C_CYAN "Windows Fetch" C_RESET "  " C_WHITE "Live system information" C_RESET);
        else if (i == 1)
            printf("   " C_CYAN "---------------------" C_RESET);
        else if (i < 8)
            printf("   ");
        else
            printf("   ");
        if (i == 0)
            putchar('\n');
        else if (i == 1)
            putchar('\n');
        else
            putchar('\n');
        printf("   " C_CYAN "%-16s" C_RESET " " C_WHITE "%s" C_RESET "\n",
               items[i].label, items[i].value);
    }

    if (!count)
        fprintf(stderr, "fetch: could not collect system information.\n");
    return count ? 0 : 1;
}
#endif
