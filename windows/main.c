#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "system_info.h"

static void enable_ansi(void) {
    HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if(h!=INVALID_HANDLE_VALUE && h!=NULL && GetConsoleMode(h,&mode)) {
#ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        SetConsoleMode(h,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    }
}
int main(void) {
    fetch_win_info_item items[FETCH_WIN_INFO_ITEMS];
    int count,i;
    SetConsoleOutputCP(CP_UTF8);
    enable_ansi();
    count=fetch_win_collect_system_info(items,FETCH_WIN_INFO_ITEMS);
    printf("\033[1;36m   _    _indows Fetch\033[0m\n");
    printf("\033[1;36m  / \\  \\____\033[0m    \033[1;37mLive system information\033[0m\n");
    printf("\033[1;36m /___\\  |\033[0m\n");
    printf("\033[1;36m |   |  |\033[0m\n");
    printf("\033[1;36m |_|_|__|\033[0m\n\n");
    for(i=0;i<count;i++)
        printf("\033[1;36m%-16s\033[0m %s\n",items[i].label,items[i].value);
    if(!count) fprintf(stderr,"fetch: could not collect system information.\n");
    return count?0:1;
}
#endif
