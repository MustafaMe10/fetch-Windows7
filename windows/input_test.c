#ifdef _WIN32
#include "platform.h"

static int submit_and_expect(HANDLE input, INPUT_RECORD *record,
                              fetch_input_event *event, int expected_type) {
    DWORD written = 0;
    if (!WriteConsoleInputA(input, record, 1, &written) || written != 1)
        return 0;
    if (!fetch_win_poll_input(event))
        return 0;
    return event->type == expected_type;
}

int main(void) {
    HANDLE input;
    INPUT_RECORD record;
    fetch_input_event event;
    DWORD mode;

    FreeConsole();
    if (!AllocConsole())
        return 1;
    input = GetStdHandle(STD_INPUT_HANDLE);
    if (input == INVALID_HANDLE_VALUE || input == NULL ||
        !GetConsoleMode(input, &mode))
        return 2;
    if (!fetch_win_input_start())
        return 3;

    ZeroMemory(&record, sizeof(record));
    record.EventType = MOUSE_EVENT;
    record.Event.MouseEvent.dwMousePosition.X = 4;
    record.Event.MouseEvent.dwMousePosition.Y = 5;
    record.Event.MouseEvent.dwButtonState = FROM_LEFT_1ST_BUTTON_PRESSED;
    if (!submit_and_expect(input, &record, &event, 2) ||
        event.button != 1 || !event.button_down || event.x != 4 || event.y != 5)
        return 4;

    record.Event.MouseEvent.dwButtonState = 0;
    if (!submit_and_expect(input, &record, &event, 2) ||
        event.button != 1 || event.button_down)
        return 5;

    record.Event.MouseEvent.dwEventFlags = MOUSE_WHEELED;
    record.Event.MouseEvent.dwButtonState = (DWORD)120 << 16;
    if (!submit_and_expect(input, &record, &event, 3) ||
        event.wheel_delta != 120)
        return 6;

    ZeroMemory(&record, sizeof(record));
    record.EventType = WINDOW_BUFFER_SIZE_EVENT;
    record.Event.WindowBufferSizeEvent.dwSize.X = 100;
    record.Event.WindowBufferSizeEvent.dwSize.Y = 30;
    if (!submit_and_expect(input, &record, &event, 5) ||
        event.columns != 100 || event.rows != 30)
        return 7;

    ZeroMemory(&record, sizeof(record));
    record.EventType = KEY_EVENT;
    record.Event.KeyEvent.bKeyDown = TRUE;
    record.Event.KeyEvent.uChar.AsciiChar = 'x';
    if (!submit_and_expect(input, &record, &event, 4) ||
        event.key_code != 'x' || !event.key_down)
        return 8;

    fetch_win_input_stop();
    FreeConsole();
    return 0;
}
#endif
