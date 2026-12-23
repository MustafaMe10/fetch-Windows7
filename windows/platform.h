#ifndef FETCH_WINDOWS_PLATFORM_H
#define FETCH_WINDOWS_PLATFORM_H

#ifdef _WIN32
#include <windows.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int rows;
    int columns;
} fetch_terminal_size;

typedef struct {
    int type;       /* 1=mouse move, 2=button, 3=wheel, 4=key */
    int x;
    int y;
    int button;     /* 1=left, 2=right, 3=middle */
    int button_down;
    int wheel_delta;
    int key_code;
    int key_down;
    int rows;
    int columns;
} fetch_input_event;

typedef struct {
    unsigned long long total_bytes;
    unsigned long long available_bytes;
    unsigned long long used_bytes;
} fetch_memory_info;

/* Windows 7-compatible platform primitives. These do not depend on ConEmu. */
int fetch_win_get_terminal_size(fetch_terminal_size *size);
int fetch_win_get_memory(fetch_memory_info *memory);
unsigned long long fetch_win_get_uptime_ms(void);
int fetch_win_get_computer_name(char *buffer, size_t buffer_size);
int fetch_win_get_cpu_name(char *buffer, size_t buffer_size);
int fetch_win_enable_ansi_if_supported(void);
int fetch_win_input_start(void);
void fetch_win_input_stop(void);
int fetch_win_poll_input(fetch_input_event *event);
int fetch_win_key_available(void);
int fetch_win_read_key(void);
void fetch_win_sleep_ms(unsigned int milliseconds);

/* Renderer primitives: monotonic clock, buffered console output and sizing. */
int fetch_win_monotonic_time(double *seconds);
int fetch_win_write_stdout(const void *buffer, size_t length);

#endif
#endif
