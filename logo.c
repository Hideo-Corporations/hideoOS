/* logo.c - hideoOS Boot Logo Renderer (Optimized) */
#include <stdint.h>
#include <stddef.h>

#define LOGO_WIDTH  16
#define LOGO_HEIGHT 16

/* Preserved 0/1 bitmap graphics array stored in read-only memory */
static const uint8_t hideo_logo_bitmap[LOGO_HEIGHT][LOGO_WIDTH] = {
    {0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0},
    {0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0},
    {1,1,0,0,1,1,0,0,0,0,1,1,0,0,1,1},
    {1,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1},
    {1,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1},
    {1,0,0,0,1,1,1,1,1,1,1,1,0,0,0,1},
    {1,0,0,0,1,1,1,1,1,1,1,1,0,0,0,1},
    {1,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1},
    {1,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1},
    {1,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1},
    {1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1},
    {0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0},
    {0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

typedef struct {
    uint32_t *buffer;
    uint32_t  width;
    uint32_t  height;
    uint32_t  pitch_pixels; /* pitch in 32-bit pixels (pitch_bytes / 4) */
} hideo_fb_t;

/* Renders the boot logo centered or at (pos_x, pos_y) with 1-bit color mapping */
void hideo_logo_draw(const hideo_fb_t *fb, uint32_t pos_x, uint32_t pos_y,
                     uint32_t fg_color, uint32_t bg_color, uint8_t transparent_bg) {
    if (!fb || !fb->buffer || pos_x >= fb->width || pos_y >= fb->height) {
        return;
    }

    /* Pre-clamp draw bounds once instead of checking inside the pixel loop */
    uint32_t max_y = (pos_y + LOGO_HEIGHT > fb->height) ? (fb->height - pos_y) : LOGO_HEIGHT;
    uint32_t max_x = (pos_x + LOGO_WIDTH  > fb->width)  ? (fb->width  - pos_x) : LOGO_WIDTH;

    for (uint32_t y = 0; y < max_y; ++y) {
        uint32_t *row_ptr = fb->buffer + ((pos_y + y) * fb->pitch_pixels) + pos_x;
        const uint8_t *bmp_row = hideo_logo_bitmap[y];

        for (uint32_t x = 0; x < max_x; ++x) {
            uint8_t bit = bmp_row[x];
            if (bit) {
                row_ptr[x] = fg_color;
            } else if (!transparent_bg) {
                row_ptr[x] = bg_color;
            }
        }
    }
}

/* Clears only the bounding box of the boot logo to make it disappear cleanly */
void hideo_logo_hide(const hideo_fb_t *fb, uint32_t pos_x, uint32_t pos_y, uint32_t clear_color) {
    if (!fb || !fb->buffer || pos_x >= fb->width || pos_y >= fb->height) {
        return;
    }

    uint32_t max_y = (pos_y + LOGO_HEIGHT > fb->height) ? (fb->height - pos_y) : LOGO_HEIGHT;
    uint32_t max_x = (pos_x + LOGO_WIDTH  > fb->width)  ? (fb->width  - pos_x) : LOGO_WIDTH;

    for (uint32_t y = 0; y < max_y; ++y) {
        uint32_t *row_ptr = fb->buffer + ((pos_y + y) * fb->pitch_pixels) + pos_x;
        for (uint32_t x = 0; x < max_x; ++x) {
            row_ptr[x] = clear_color;
        }
    }
}
