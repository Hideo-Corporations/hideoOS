// session_warning.c
// Freestanding VGA Warning Overlay & Session Tracker for hideoOS File Selector

#include <stdint.h>
#include <stdbool.h>

#define VGA_MEMORY          ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH           80
#define VGA_HEIGHT          25

// Alert Box VGA Colors
#define COLOR_BOX_BG        0x4F // White text on Red background
#define COLOR_BOX_BORDER    0x4E // Yellow border on Red background
#define COLOR_BOX_HINT      0x47 // Light Grey on Red background

#define KEY_ENTER           0x1C
#define KEY_ESC             0x01
#define MAX_SESSION_BYTES   (256 * 1024) // 262,144 bytes (256 KB)

// Assembly hook from session_guard.asm
extern bool check_selector_session_quota(uint32_t current_session_bytes);
extern uint8_t kbd_read_scancode(void);

// Tracks background cache/buffer bytes used by the active file selector session
static uint32_t g_selector_session_bytes = 0;

static inline uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

static void vga_write_str(int x, int y, const char* str, uint8_t color) {
    int i = 0;
    while (str[i] != '\0' && (x + i) < VGA_WIDTH) {
        VGA_MEMORY[y * VGA_WIDTH + (x + i)] = vga_entry(str[i], color);
        i++;
    }
}

static void vga_draw_box(int x, int y, int w, int h, uint8_t bg_color, uint8_t border_color) {
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            char ch = ' ';
            uint8_t attr = bg_color;

            if (row == y || row == y + h - 1) {
                ch = '=';
                attr = border_color;
            } else if (col == x || col == x + w - 1) {
                ch = '|';
                attr = border_color;
            }
            VGA_MEMORY[row * VGA_WIDTH + col] = vga_entry(ch, attr);
        }
    }
}

// Called automatically by assembly when session > 256 KB
void trigger_storage_low_warning(void) {
    // Draw centered 66x9 modal box (Columns 7..72, Rows 8..16)
    vga_draw_box(7, 8, 66, 9, COLOR_BOX_BG, COLOR_BOX_BORDER);

    vga_write_str(28, 9,  "[!] SYSTEM WARNING [!]", COLOR_BOX_BORDER);
    vga_write_str(10, 11, "cannot do previous operation, your storage may be too low.", COLOR_BOX_BG);
    vga_write_str(16, 13, "File selector background session exceeded 256 KB.", COLOR_BOX_HINT);
    vga_write_str(22, 15, "Press [ENTER] or [ESC] to dismiss", COLOR_BOX_BORDER);

    // Block until user acknowledges the warning
    while (true) {
        uint8_t scancode = kbd_read_scancode();
        if (scancode == KEY_ENTER || scancode == KEY_ESC) {
            break;
        }
    }
}

// Call this inside file_selector.c before loading directory entries or previewing files
bool selector_try_allocate_session(uint32_t bytes_needed) {
    uint32_t projected_usage = g_selector_session_bytes + bytes_needed;

    // Delegate the 256 KB threshold check to the x86 assembly guard
    if (check_selector_session_quota(projected_usage)) {
        // Operation aborted and warning shown; do not commit the extra bytes
        return false;
    }

    g_selector_session_bytes = projected_usage;
    return true;
}

void selector_reset_session(void) {
    g_selector_session_bytes = 0;
}
