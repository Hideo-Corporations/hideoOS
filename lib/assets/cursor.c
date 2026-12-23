#include <stdint.h>
#include <stdbool.h>

// Screen & Framebuffer Configuration (Adjust to match hideoOS video mode)
#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define CURSOR_W      12
#define CURSOR_H      16
#define SCALE         2   // Doubles pixel size (24x32 on screen) for chunky visibility

// High-Visibility Color Palette (32-bit ARGB)
#define COL_TRANSPARENT 0x00000000
#define COL_OUTLINE     0xFF000000 // Pure Black border
#define COL_FILL        0xFFFFFF00 // High-visibility Bright Yellow
#define COL_HIGHLIGHT   0xFFFFFFFF // Pure White inner shine

// 0 = Transparent, 1 = Black Outline, 2 = Bright Yellow Fill, 3 = White Highlight
static const uint8_t hideo_cursor_bitmap[CURSOR_H][CURSOR_W] = {
    {1,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,0,0,0,0,0,0,0,0,0,0},
    {1,3,1,0,0,0,0,0,0,0,0,0},
    {1,3,2,1,0,0,0,0,0,0,0,0},
    {1,3,2,2,1,0,0,0,0,0,0,0},
    {1,3,2,2,2,1,0,0,0,0,0,0},
    {1,3,2,2,2,2,1,0,0,0,0,0},
    {1,3,2,2,2,2,2,1,0,0,0,0},
    {1,3,2,2,2,2,2,2,1,0,0,0},
    {1,3,2,2,2,2,2,2,2,1,0,0},
    {1,3,2,2,2,2,1,1,1,1,1,0},
    {1,3,2,1,2,2,1,0,0,0,0,0},
    {1,1,1,0,1,2,2,1,0,0,0,0},
    {0,0,0,0,1,2,2,1,0,0,0,0},
    {0,0,0,0,0,1,2,1,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0}
};

typedef struct {
    int32_t x;
    int32_t y;
    int32_t prev_x;
    int32_t prev_y;
    bool initialized;
    uint32_t under_buffer[CURSOR_H * SCALE][CURSOR_W * SCALE];
} HideoCursor;

static HideoCursor cursor = { .x = SCREEN_WIDTH / 2, .y = SCREEN_HEIGHT / 2, .initialized = false };

// Helper to safely write a pixel with screen bounds checking
static inline void put_pixel(uint32_t* fb, int32_t x, int32_t y, uint32_t color) {
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        fb[y * SCREEN_WIDTH + x] = color;
    }
}

// Helper to safely read a pixel from the framebuffer
static inline uint32_t get_pixel(const uint32_t* fb, int32_t x, int32_t y) {
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        return fb[y * SCREEN_WIDTH + x];
    }
    return 0;
}

// Restores the background pixels that were covered by the cursor
void hideo_cursor_erase(uint32_t* framebuffer) {
    if (!cursor.initialized) return;

    for (int32_t py = 0; py < CURSOR_H * SCALE; py++) {
        for (int32_t px = 0; px < CURSOR_W * SCALE; px++) {
            put_pixel(framebuffer, cursor.prev_x + px, cursor.prev_y + py, cursor.under_buffer[py][px]);
        }
    }
}

// Saves background under new position and draws the scaled pixelated cursor
void hideo_cursor_draw(uint32_t* framebuffer) {
    // 1. Save background pixels under the new position
    for (int32_t py = 0; py < CURSOR_H * SCALE; py++) {
        for (int32_t px = 0; px < CURSOR_W * SCALE; px++) {
            cursor.under_buffer[py][px] = get_pixel(framebuffer, cursor.x + px, cursor.y + py);
        }
    }

    // 2. Draw the cursor scaled up by SCALE for chunky pixels
    for (int32_t row = 0; row < CURSOR_H; row++) {
        for (int32_t col = 0; col < CURSOR_W; col++) {
            uint8_t pixel_type = hideo_cursor_bitmap[row][col];
            if (pixel_type == 0) continue; // Skip transparent pixels

            uint32_t color = COL_OUTLINE;
            if (pixel_type == 2) color = COL_FILL;
            else if (pixel_type == 3) color = COL_HIGHLIGHT;

            // Draw a SCALE x SCALE block for each bitmap pixel
            for (int32_t sy = 0; sy < SCALE; sy++) {
                for (int32_t sx = 0; sx < SCALE; sx++) {
                    put_pixel(framebuffer, 
                              cursor.x + (col * SCALE) + sx, 
                              cursor.y + (row * SCALE) + sy, 
                              color);
                }
            }
        }
    }

    cursor.prev_x = cursor.x;
    cursor.prev_y = cursor.y;
    cursor.initialized = true;
}

// Call this from your PS/2 or USB mouse interrupt handler
void hideo_cursor_update(uint32_t* framebuffer, int32_t delta_x, int32_t delta_y) {
    hideo_cursor_erase(framebuffer);

    cursor.x += delta_x;
    // Invert delta_y because PS/2 mouse packets treat +Y as up, while screen +Y is down
    cursor.y -= delta_y; 

    // Clamp cursor hotspot to screen boundaries
    if (cursor.x < 0) cursor.x = 0;
    if (cursor.y < 0) cursor.y = 0;
    if (cursor.x >= SCREEN_WIDTH)  cursor.x = SCREEN_WIDTH - 1;
    if (cursor.y >= SCREEN_HEIGHT) cursor.y = SCREEN_HEIGHT - 1;

    hideo_cursor_draw(framebuffer);
}
