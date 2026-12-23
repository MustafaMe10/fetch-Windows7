#ifdef _WIN32
#include "platform.h"
#include <stdio.h>

static int fail_test(int stage) {
    fprintf(stderr, "Win32 platform test failed at stage %d\n", stage);
    return stage;
}

static int submit_and_expect(HANDLE input, INPUT_RECORD *record,
                              fetch_input_event *event, int expected_type) {
    DWORD written = 0;
    int attempt;
    if (!WriteConsoleInputA(input, record, 1, &written) || written != 1)
        return 0;
    for (attempt = 0; attempt < 16; ++attempt) {
        if (!fetch_win_poll_input(event))
            return 0;
        if (event->type == expected_type)
            return 1;
    }
    return 0;
}

int main(void) {
    HANDLE input;
    INPUT_RECORD record;
    fetch_input_event event;
    DWORD mode;
    CONSOLE_SCREEN_BUFFER_INFO screen;
    int expected_x, expected_y;
    fetch_memory_info memory;
    fetch_terminal_size terminal;
    char computer_name[256], cpu_name[256];
    double monotonic_seconds;

    FreeConsole();
    if (!AllocConsole())
        return fail_test(1);
    input = GetStdHandle(STD_INPUT_HANDLE);
    if (input == INVALID_HANDLE_VALUE || input == NULL ||
        !GetConsoleMode(input, &mode))
        return fail_test(2);
    if (!fetch_win_input_start())
        return fail_test(3);
    if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &screen))
        return fail_test(14);
    expected_x = 4 - screen.srWindow.Left;
    expected_y = 5 - screen.srWindow.Top;
    if (!fetch_win_get_memory(&memory) || memory.total_bytes == 0 ||
        memory.available_bytes > memory.total_bytes)
        return fail_test(9);
    if (!fetch_win_get_terminal_size(&terminal) || terminal.rows <= 0 ||
        terminal.columns <= 0)
        return fail_test(10);
    if (!fetch_win_get_computer_name(computer_name, sizeof(computer_name)) ||
        computer_name[0] == '\0')
        return fail_test(11);
    if (!fetch_win_get_cpu_name(cpu_name, sizeof(cpu_name)) || cpu_name[0] == '\0')
        return fail_test(12);
    if (!fetch_win_monotonic_time(&monotonic_seconds) || monotonic_seconds <= 0.0 ||
        fetch_win_get_uptime_ms() == 0)
        return fail_test(13);

    ZeroMemory(&record, sizeof(record));
    record.EventType = MOUSE_EVENT;
    record.Event.MouseEvent.dwMousePosition.X = 4;
    record.Event.MouseEvent.dwMousePosition.Y = 5;
    record.Event.MouseEvent.dwButtonState = FROM_LEFT_1ST_BUTTON_PRESSED;
    if (!submit_and_expect(input, &record, &event, 2) ||
        event.button != 1 || !event.button_down || event.x != expected_x || event.y != expected_y)
        return fail_test(4);

    record.Event.MouseEvent.dwButtonState = 0;
    if (!submit_and_expect(input, &record, &event, 2) ||
        event.button != 1 || event.button_down)
        return fail_test(5);

    record.Event.MouseEvent.dwEventFlags = MOUSE_WHEELED;
    record.Event.MouseEvent.dwButtonState = (DWORD)120 << 16;
    if (!submit_and_expect(input, &record, &event, 3) ||
        event.wheel_delta != 120)
        return fail_test(6);

    ZeroMemory(&record, sizeof(record));
    record.EventType = WINDOW_BUFFER_SIZE_EVENT;
    record.Event.WindowBufferSizeEvent.dwSize.X = 100;
    record.Event.WindowBufferSizeEvent.dwSize.Y = 30;
    if (!submit_and_expect(input, &record, &event, 5) ||
        event.columns != 100 || event.rows != 30)
        return fail_test(7);

    ZeroMemory(&record, sizeof(record));
    record.EventType = KEY_EVENT;
    record.Event.KeyEvent.bKeyDown = TRUE;
    record.Event.KeyEvent.uChar.AsciiChar = 'x';
    if (!submit_and_expect(input, &record, &event, 4) ||
        event.key_code != 'x' || !event.key_down)
        return fail_test(8);

    fetch_win_input_stop();
    FreeConsole();
    return 0;
}
#endif
