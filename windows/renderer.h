#ifndef FETCH_WINDOWS_RENDERER_H
#define FETCH_WINDOWS_RENDERER_H
#ifdef _WIN32
#include "system_info.h"
int fetch_win_render(const fetch_win_info_item *items, int count, int max_frames, double duration, int rotation_mask, float speed, float size, float depth, const char *logo);
#endif
#endif
