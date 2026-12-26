#ifndef HIDEO_LAUNCHER_H
#define HIDEO_LAUNCHER_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_LAUNCHER_APPS 12
#define ICON_WIDTH        48
#define ICON_HEIGHT       48

typedef void (*app_entry_t)(void);

typedef struct {
    char name[16];
    int16_t x;
    int16_t y;
    uint32_t bg_color;
    app_entry_t entry_point;
    bool active;
} LauncherApp;

void launcher_init(void);
bool launcher_register_app(const char *name, int16_t x, int16_t y, uint32_t color, app_entry_t entry);
void launcher_draw(uint32_t *framebuffer, uint16_t screen_width);
bool launcher_on_tap(int16_t tap_x, int16_t tap_y);

#endif
