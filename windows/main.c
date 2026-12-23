#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "system_info.h"
#include "renderer.h"

static int parse_frames(const char *text, int *frames) {
    char *end;
    long value;
    errno = 0;
    value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        value < 1 || value > INT_MAX)
        return 0;
    *frames = (int)value;
    return 1;
}

static int parse_duration(const char *text, double *duration) {
    char *end;
    double value;
    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE ||
        !isfinite(value) || value <= 0.0 || value > 86400.0)
        return 0;
    *duration = value;
    return 1;
}

int main(int argc, char **argv) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count = 0, max_frames = 0, show_info = 1, i;
    double duration = 0.0;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            puts("Aerofyl Fetch - native Windows 7 port");
            puts("Usage: fetch.exe [--frames N] [--duration SECONDS] [--no-info]");
            puts("Drag the logo with the left mouse button to rotate it.");
            puts("Use the mouse wheel to adjust rotation; press any key to exit.");
            return 0;
        }
        if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-V") == 0) {
            puts("Aerofyl Fetch Windows port 0.1.0");
            return 0;
        }
        if (strcmp(argv[i], "--no-info") == 0) {
            show_info = 0;
            continue;
        }
        if (strcmp(argv[i], "--frames") == 0) {
            if (++i >= argc || !parse_frames(argv[i], &max_frames)) {
                fprintf(stderr, "fetch: --frames requires a positive integer.\\n");
                return 2;
            }
            continue;
        }
        if (strcmp(argv[i], "--duration") == 0) {
            if (++i >= argc || !parse_duration(argv[i], &duration)) {
                fprintf(stderr, "fetch: --duration requires a number from 0 to 86400.\\n");
                return 2;
            }
            continue;
        }
        fprintf(stderr, "fetch: unknown option: %s (try --help)\\n", argv[i]);
        return 2;
    }

    SetConsoleOutputCP(CP_UTF8);
    if (show_info) {
        count = fetch_win_collect_system_info(items, FETCH_WIN_INFO_ITEMS);
        if (!count) {
            fprintf(stderr, "fetch: could not collect system information.\\n");
            return 1;
        }
    }
    return fetch_win_render(items, count, max_frames, duration);
}
#endif
