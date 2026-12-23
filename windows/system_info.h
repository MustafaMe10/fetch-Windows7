#ifndef FETCH_WINDOWS_SYSTEM_INFO_H
#define FETCH_WINDOWS_SYSTEM_INFO_H
#ifdef _WIN32
#define FETCH_WIN_INFO_ITEMS 24
typedef struct { char label[32]; char value[256]; } fetch_win_info_item;
int fetch_win_collect_system_info(fetch_win_info_item *items, int capacity);
#endif
#endif
