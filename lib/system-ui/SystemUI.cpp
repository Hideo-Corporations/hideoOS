#include "launcher.h"

static LauncherApp app_grid[MAX_LAUNCHER_APPS];
static uint8_t app_count = 0;

/* External kernel hook to spawn/track running tasks */
extern int kernel_exec_task(const char *name, app_entry_t entry);

static void copy_name(char *dest, const char *src, uint8_t max_len) {
    uint8_t i = 0;
    while (i < max_len - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

void launcher_init(void) {
    app_count = 0;
    for (uint8_t i = 0; i < MAX_LAUNCHER_APPS; i++) {
        app_grid[i].active = false;
    }
}

bool launcher_register_app(const char *name, int16_t x, int16_t y, uint32_t color, app_entry_t entry) {
    if (app_count >= MAX_LAUNCHER_APPS || entry == 0) {
        return false;
    }

    LauncherApp *app = &app_grid[app_count++];
    copy_name(app->name, name, sizeof(app->name));
    app->x = x;
    app->y = y;
    app->bg_color = color;
    app->entry_point = entry;
    app->active = true;

    return true;
}

void launcher_draw(uint32_t *framebuffer, uint16_t screen_width) {
    if (!framebuffer) return;

    for (uint8_t i = 0; i < app_count; i++) {
        if (!app_grid[i].active) continue;

        int16_t start_x = app_grid[i].x;
        int16_t start_y = app_grid[i].y;
        uint32_t color = app_grid[i].bg_color;

        for (int16_t dy = 0; dy < ICON_HEIGHT; dy++) {
            for (int16_t dx = 0; dx < ICON_WIDTH; dx++) {
                /* Draw a 2px white border around each app icon */
                bool is_border = (dx < 2 || dx >= ICON_WIDTH - 2 || dy < 2 || dy >= ICON_HEIGHT - 2);
                uint32_t pixel = is_border ? 0xFFFFFFFF : color;

                uint32_t offset = (uint32_t)(start_y + dy) * screen_width + (uint32_t)(start_x + dx);
                framebuffer[offset] = pixel;
            }
        }
    }
}

bool launcher_on_tap(int16_t tap_x, int16_t tap_y) {
    for (uint8_t i = 0; i < app_count; i++) {
        if (!app_grid[i].active) continue;

        bool within_x = (tap_x >= app_grid[i].x) && (tap_x < app_grid[i].x + ICON_WIDTH);
        bool within_y = (tap_y >= app_grid[i].y) && (tap_y < app_grid[i].y + ICON_HEIGHT);

        if (within_x && within_y) {
            kernel_exec_task(app_grid[i].name, app_grid[i].entry_point);
            return true;
        }
    }
    return false;
}
