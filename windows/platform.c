#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include "platform.h"

#include <conio.h>
#include <stdio.h>
#include <string.h>

static DWORD saved_input_mode;
static int input_mode_saved;
static DWORD previous_mouse_buttons;

static int copy_registry_string(HKEY root, const char *subkey,
                                const char *value_name,
                                char *buffer, size_t buffer_size) {
    HKEY key;
    DWORD type = 0;
    DWORD bytes;
    LONG status;

    if (!buffer || buffer_size < 2 || buffer_size > 32768) return 0;
    buffer[0] = '\0';

    status = RegOpenKeyExA(root, subkey, 0, KEY_QUERY_VALUE, &key);
    if (status != ERROR_SUCCESS) return 0;

    bytes = (DWORD)buffer_size;
    status = RegQueryValueExA(key, value_name, NULL, &type,
                              (LPBYTE)buffer, &bytes);
    RegCloseKey(key);

    if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) {
        buffer[0] = '\0';
        return 0;
    }
    buffer[buffer_size - 1] = '\0';
    return buffer[0] != '\0';
}

int fetch_win_get_terminal_size(fetch_terminal_size *size) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE output;
    if (!size) return 0;

    output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output == INVALID_HANDLE_VALUE || output == NULL) return 0;
    if (!GetConsoleScreenBufferInfo(output, &info)) return 0;

    size->columns = (int)(info.srWindow.Right - info.srWindow.Left + 1);
    size->rows = (int)(info.srWindow.Bottom - info.srWindow.Top + 1);
    return size->columns > 0 && size->rows > 0;
}

int fetch_win_get_memory(fetch_memory_info *memory) {
    MEMORYSTATUSEX status;
    if (!memory) return 0;

    ZeroMemory(&status, sizeof(status));
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status)) return 0;

    memory->total_bytes = status.ullTotalPhys;
    memory->available_bytes = status.ullAvailPhys;
    memory->used_bytes = status.ullTotalPhys - status.ullAvailPhys;
    return 1;
}

unsigned long long fetch_win_get_uptime_ms(void) {
    /* GetTickCount64 is available starting with Windows Vista. */
    return (unsigned long long)GetTickCount64();
}

int fetch_win_get_computer_name(char *buffer, size_t buffer_size) {
    DWORD length;
    if (!buffer || buffer_size < 2 || buffer_size > 32768) return 0;
    length = (DWORD)buffer_size;
    if (!GetComputerNameA(buffer, &length)) {
        buffer[0] = '\0';
        return 0;
    }
    return 1;
}

int fetch_win_get_cpu_name(char *buffer, size_t buffer_size) {
    return copy_registry_string(
        HKEY_LOCAL_MACHINE,
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
        "ProcessorNameString", buffer, buffer_size);
}

int fetch_win_enable_ansi_if_supported(void) {
    /* Windows 7 has no native virtual-terminal processing mode.
       ConEmu handles ANSI sequences in its console hook. */
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (output == INVALID_HANDLE_VALUE || output == NULL) return 0;
    if (!GetConsoleMode(output, &mode)) return 0;
#ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    if (SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return 1;
#endif
    return 0;
}

int fetch_win_input_start(void) {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (input == INVALID_HANDLE_VALUE || input == NULL) return 0;
    if (!GetConsoleMode(input, &mode)) return 0;
    if (!input_mode_saved) {
        saved_input_mode = mode;
        input_mode_saved = 1;
    }
    mode |= ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS;
    mode &= ~ENABLE_QUICK_EDIT_MODE;
    if (!SetConsoleMode(input, mode)) return 0;
    return 1;
}

void fetch_win_input_stop(void) {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (input_mode_saved && input != INVALID_HANDLE_VALUE && input != NULL)
        SetConsoleMode(input, saved_input_mode);
    input_mode_saved = 0;
    previous_mouse_buttons = 0;
}

int fetch_win_poll_input(fetch_input_event *event) {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD record;
    DWORD available = 0, read_count = 0;
    if (!event || input == INVALID_HANDLE_VALUE || input == NULL) return 0;
    if (!GetNumberOfConsoleInputEvents(input, &available) || available == 0)
        return 0;
    while (available-- > 0) {
        if (!ReadConsoleInputA(input, &record, 1, &read_count) || read_count != 1)
            return 0;
        ZeroMemory(event, sizeof(*event));
        if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
            event->type = 5;
            event->columns = (int)record.Event.WindowBufferSizeEvent.dwSize.X;
            event->rows = (int)record.Event.WindowBufferSizeEvent.dwSize.Y;
            return 1;
        }
        if (record.EventType == MOUSE_EVENT) {
            const MOUSE_EVENT_RECORD *mouse = &record.Event.MouseEvent;
            {
                CONSOLE_SCREEN_BUFFER_INFO screen;
                event->x = mouse->dwMousePosition.X;
                event->y = mouse->dwMousePosition.Y;
                if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &screen)) {
                    event->x -= screen.srWindow.Left;
                    event->y -= screen.srWindow.Top;
                }
            }
            if (mouse->dwEventFlags == MOUSE_MOVED) {
                event->type = 1;
                return 1;
            }
            if (mouse->dwEventFlags == MOUSE_WHEELED ||
                mouse->dwEventFlags == MOUSE_HWHEELED) {
                event->type = 3;
                event->wheel_delta = (short)HIWORD(mouse->dwButtonState);
                return 1;
            }
            if (mouse->dwEventFlags == 0) {
                DWORD changed = mouse->dwButtonState ^ previous_mouse_buttons;
                DWORD mask = 0;
                if (changed & FROM_LEFT_1ST_BUTTON_PRESSED) {
                    event->button = 1;
                    mask = FROM_LEFT_1ST_BUTTON_PRESSED;
                } else if (changed & RIGHTMOST_BUTTON_PRESSED) {
                    event->button = 2;
                    mask = RIGHTMOST_BUTTON_PRESSED;
                } else if (changed & FROM_LEFT_2ND_BUTTON_PRESSED) {
                    event->button = 3;
                    mask = FROM_LEFT_2ND_BUTTON_PRESSED;
                }
                previous_mouse_buttons = mouse->dwButtonState;
                if (event->button) {
                    event->type = 2;
                    event->button_down = (mouse->dwButtonState & mask) != 0;
                    return 1;
                }
            }
        } else if (record.EventType == KEY_EVENT &&
                   record.Event.KeyEvent.bKeyDown) {
            event->type = 4;
            event->key_down = 1;
            event->key_code = (int)record.Event.KeyEvent.uChar.AsciiChar;
            return 1;
        }
        if (!GetNumberOfConsoleInputEvents(input, &available)) return 0;
    }
    return 0;
}

int fetch_win_key_available(void) {
    return _kbhit();
}

int fetch_win_read_key(void) {
    return _getch();
}

void fetch_win_sleep_ms(unsigned int milliseconds) {
    Sleep((DWORD)milliseconds);
}

int fetch_win_monotonic_time(double *seconds) {
    LARGE_INTEGER counter, frequency;
    if (!seconds || !QueryPerformanceFrequency(&frequency) ||
        !QueryPerformanceCounter(&counter) || frequency.QuadPart <= 0)
        return 0;
    *seconds = (double)counter.QuadPart / (double)frequency.QuadPart;
    return 1;
}

static int write_console_text(HANDLE output, const char *text, size_t length) {
    char translated[1024];
    while (length > 0) {
        size_t used = 0, consumed = 0;
        DWORD written = 0;
        while (consumed < length && used + 2 < sizeof(translated)) {
            char ch = text[consumed++];
            if (ch == '\\n' && (consumed < 2 || text[consumed - 2] != '\\r'))
                translated[used++] = '\\r';
            translated[used++] = ch;
        }
        if (!WriteConsoleA(output, translated, (DWORD)used, &written, NULL) ||
            written != used)
            return 0;
        text += consumed;
        length -= consumed;
    }
    return 1;
}

static WORD ansi_color_attribute(int code, WORD current) {
    static const WORD colors[8] = {
        0, FOREGROUND_RED, FOREGROUND_GREEN,
        FOREGROUND_RED | FOREGROUND_GREEN,
        FOREGROUND_BLUE, FOREGROUND_RED | FOREGROUND_BLUE,
        FOREGROUND_GREEN | FOREGROUND_BLUE,
        FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE
    };
    if (code >= 30 && code <= 37)
        return (WORD)((current & (BACKGROUND_RED | BACKGROUND_GREEN |
                                  BACKGROUND_BLUE | BACKGROUND_INTENSITY)) |
                      colors[code - 30]);
    if (code >= 90 && code <= 97)
        return (WORD)((current & (BACKGROUND_RED | BACKGROUND_GREEN |
                                  BACKGROUND_BLUE | BACKGROUND_INTENSITY)) |
                      colors[code - 90] | FOREGROUND_INTENSITY);
    if (code == 39)
        return (WORD)((current & (BACKGROUND_RED | BACKGROUND_GREEN |
                                  BACKGROUND_BLUE | BACKGROUND_INTENSITY)) |
                      (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE));
    if (code == 1)
        return (WORD)(current | FOREGROUND_INTENSITY);
    if (code == 22)
        return (WORD)(current & ~FOREGROUND_INTENSITY);
    if (code == 0)
        return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    return current;
}

/* Translate the small ANSI subset used by the renderer when running in the
   Windows 7 console. ConEmu and other VT terminals receive the bytes intact. */
static int write_legacy_console(HANDLE output, const char *text, size_t length) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    WORD attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    size_t i = 0, start = 0;
    if (GetConsoleScreenBufferInfo(output, &info))
        attributes = info.wAttributes;
    while (i < length) {
        if ((unsigned char)text[i] != 0x1b || i + 1 >= length ||
            text[i + 1] != '[') {
            i++;
            continue;
        }
        if (i > start && !write_console_text(output, text + start, i - start))
            return 0;
        i += 2;
        if (i < length && text[i] == '?') {
            int private_mode = 0;
            char private_command = 0;
            i++;
            while (i < length && text[i] >= '0' && text[i] <= '9') {
                private_mode = private_mode * 10 + (text[i] - '0');
                i++;
            }
            if (i < length) private_command = text[i++];
            if (private_mode == 25 && (private_command == 'h' ||
                                       private_command == 'l')) {
                CONSOLE_CURSOR_INFO cursor;
                if (GetConsoleCursorInfo(output, &cursor)) {
                    cursor.bVisible = private_command == 'h' ? TRUE : FALSE;
                    SetConsoleCursorInfo(output, &cursor);
                }
            }
            /* Mouse-reporting modes are provided by ConEmu, not Win7 cmd. */
            start = i;
            continue;
        }
        {
            int values[4] = {0, 0, 0, 0};
            int count = 0, value = 0, have_value = 0;
            char command = 0;
            while (i < length) {
                char ch = text[i++];
                if (ch >= '0' && ch <= '9') {
                    value = value * 10 + (ch - '0');
                    have_value = 1;
                } else if (ch == ';') {
                    if (count < 4) values[count++] = have_value ? value : 0;
                    value = 0;
                    have_value = 0;
                } else {
                    if (count < 4) values[count++] = have_value ? value : 0;
                    command = ch;
                    break;
                }
            }
            if (command == 'm') {
                int k;
                for (k = 0; k < count; k++)
                    attributes = ansi_color_attribute(values[k], attributes);
                SetConsoleTextAttribute(output, attributes);
            } else if (command == 'H' || command == 'f') {
                COORD pos;
                pos.X = 0; pos.Y = 0;
                SetConsoleCursorPosition(output, pos);
            } else if (command == 'J' && count && values[0] == 2) {
                DWORD cells, done;
                COORD home = {0, 0};
                if (GetConsoleScreenBufferInfo(output, &info)) {
                    cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
                    FillConsoleOutputCharacterA(output, ' ', cells, home, &done);
                    FillConsoleOutputAttribute(output, attributes, cells, home, &done);
                    SetConsoleCursorPosition(output, home);
                }
            } else if (command == 'K') {
                DWORD done;
                COORD pos;
                if (GetConsoleScreenBufferInfo(output, &info)) {
                    pos = info.dwCursorPosition;
                    FillConsoleOutputCharacterA(output, ' ',
                        (DWORD)(info.dwSize.X - pos.X), pos, &done);
                    FillConsoleOutputAttribute(output, attributes,
                        (DWORD)(info.dwSize.X - pos.X), pos, &done);
                }
            }
        }
        start = i;
    }
    if (start < length && !write_console_text(output, text + start, length - start))
        return 0;
    return 1;
}

int fetch_win_write_stdout(const void *buffer, size_t length) {
    const char *p = (const char *)buffer;
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (!buffer || output == INVALID_HANDLE_VALUE || output == NULL)
        return 0;
    if (GetConsoleMode(output, &mode)) {
        if (fetch_win_enable_ansi_if_supported()) {
            size_t offset = 0;
            while (offset < length) {
                DWORD written = 0;
                DWORD chunk = length - offset > 0x7fffffffU
                                  ? 0x7fffffffU : (DWORD)(length - offset);
                if (!WriteFile(output, p + offset, chunk, &written, NULL) || !written)
                    return 0;
                offset += written;
            }
            return 1;
        }
        return write_legacy_console(output, p, length);
    }
    while (length > 0) {
        DWORD chunk = length > 0x7fffffffU ? 0x7fffffffU : (DWORD)length;
        DWORD written = 0;
        if (!WriteFile(output, p, chunk, &written, NULL) || written == 0)
            return 0;
        p += written;
        length -= written;
    }
    return 1;
}
#endif
