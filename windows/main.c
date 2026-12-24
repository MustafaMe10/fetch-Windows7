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


static int parse_float(const char *text, float *out, double minimum, double maximum) {
    char *end;
    double value;
    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE ||
        !isfinite(value) || value < minimum || value > maximum)
        return 0;
    *out = (float)value;
    return 1;
}

int main(int argc, char **argv) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count = 0, max_frames = 0, show_info = 1, i;
    int rotation_mask = 3, rotation_selected = 0;
    float speed = 1.0f, size = 1.0f, depth = 1.0f;
    double duration = 0.0;
    const char *logo = "windows7";

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            puts("Aerofyl Fetch - native Windows 7 port");
            puts("Usage: fetch.exe [-l LOGO] [--frames N] [--duration SECONDS] [--no-info]");
            puts("       [--rotate-x | --rotate-y | --rotate-z] [--speed N] [--size N] [--depth N]");
            puts("Logos: windows7 (default), windows10, windows11, linux");
            puts("Drag the logo with the left mouse button to rotate it.");
            puts("Use the mouse wheel to adjust rotation; press any key to exit.");
            return 0;
        }
        if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-V") == 0) {
            puts("Aerofyl Fetch Windows port 0.1.0");
            return 0;
        }
        if (strcmp(argv[i], "-l") == 0 || strcmp(argv[i], "--logo") == 0) {
            if (++i >= argc) { fprintf(stderr, "fetch: -l requires a logo name.\n"); return 2; }
            if (_stricmp(argv[i], "windows7") == 0 || _stricmp(argv[i], "win7") == 0) logo = "windows7";
            else if (_stricmp(argv[i], "windows10") == 0 || _stricmp(argv[i], "win10") == 0) logo = "windows10";
            else if (_stricmp(argv[i], "windows11") == 0 || _stricmp(argv[i], "win11") == 0) logo = "windows11";
            else if (_stricmp(argv[i], "linux") == 0 || _stricmp(argv[i], "tux") == 0) logo = "linux";
            else { fprintf(stderr, "fetch: unknown logo: %s (available: windows7, windows10, windows11, linux)\n", argv[i]); return 2; }
            continue;
        }
        if (strcmp(argv[i], "--rotate-x") == 0 ||
            strcmp(argv[i], "--rotate-y") == 0 ||
            strcmp(argv[i], "--rotate-z") == 0) {
            if (!rotation_selected) { rotation_mask = 0; rotation_selected = 1; }
            if (strcmp(argv[i], "--rotate-x") == 0) rotation_mask |= 1;
            else if (strcmp(argv[i], "--rotate-y") == 0) rotation_mask |= 2;
            else rotation_mask |= 4;
            continue;
        }
        if (strcmp(argv[i], "--speed") == 0) {
            if (++i >= argc || !parse_float(argv[i], &speed, 0.1, 5.0)) {
                fprintf(stderr, "fetch: --speed must be from 0.1 to 5.0.\n");
                return 2;
            }
            continue;
        }
        if (strcmp(argv[i], "--size") == 0) {
            if (++i >= argc || !parse_float(argv[i], &size, 0.25, 2.0)) {
                fprintf(stderr, "fetch: --size must be from 0.25 to 2.0.\n");
                return 2;
            }
            continue;
        }
        if (strcmp(argv[i], "--depth") == 0) {
            if (++i >= argc || !parse_float(argv[i], &depth, 0.25, 4.0)) {
                fprintf(stderr, "fetch: --depth must be from 0.25 to 4.0.\n");
                return 2;
            }
            continue;
        }
        if (strcmp(argv[i], "--no-info") == 0) {
            show_info = 0;
            continue;
        }
        if (strcmp(argv[i], "--frames") == 0) {
            if (++i >= argc || !parse_frames(argv[i], &max_frames)) {
                fprintf(stderr, "fetch: --frames requires a positive integer.\n");
                return 2;
            }
            continue;
        }
        if (strcmp(argv[i], "--duration") == 0) {
            if (++i >= argc || !parse_duration(argv[i], &duration)) {
                fprintf(stderr, "fetch: --duration requires a number from 0 to 86400.\n");
                return 2;
            }
            continue;
        }
        fprintf(stderr, "fetch: unknown option: %s (try --help)\n", argv[i]);
        return 2;
    }

    SetConsoleOutputCP(CP_UTF8);
    if (show_info) {
        count = fetch_win_collect_system_info(items, FETCH_WIN_INFO_ITEMS);
        if (!count) {
            fprintf(stderr, "fetch: could not collect system information.\n");
            return 1;
        }
    }
    return fetch_win_render(items, count, max_frames, duration, rotation_mask, speed, size, depth, logo);
}
#endif
