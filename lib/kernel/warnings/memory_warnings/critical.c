#include "SystemStop.h"

#define VGA_ADDR   0xB8000
#define VGA_COLS   80
#define VGA_ROWS   25

/* PS/2 Keyboard I/O Ports */
#define KBD_STATUS_PORT 0x64
#define KBD_DATA_PORT   0x60

/* Scan Codes (Set 1) */
#define SCANCODE_F12    0x58 /* Startup shortcut key (e.g., F12) */
#define SCANCODE_UP     0x48
#define SCANCODE_DOWN   0x50
#define SCANCODE_ENTER  0x1C

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static void vga_clear(uint8_t attr) {
    volatile uint16_t* vga = (volatile uint16_t*)VGA_ADDR;
    uint16_t blank = (uint16_t)' ' | ((uint16_t)attr << 8);
    for (int i = 0; i < VGA_COLS * VGA_ROWS; i++) {
        vga[i] = blank;
    }
}

static void vga_write_at(int x, int y, const char* text, uint8_t attr) {
    volatile uint16_t* vga = (volatile uint16_t*)VGA_ADDR;
    int offset = y * VGA_COLS + x;
    for (int i = 0; text[i] != '\0' && (x + i) < VGA_COLS; i++) {
        vga[offset + i] = (uint16_t)text[i] | ((uint16_t)attr << 8);
    }
}

static uint8_t kbd_read_scancode_blocking(void) {
    while ((inb(KBD_STATUS_PORT) & 0x01) == 0) {
        __asm__ volatile ("pause");
    }
    return inb(KBD_DATA_PORT);
}

static void system_reboot(void) {
    /* Pulse CPU reset line via 8042 keyboard controller */
    uint8_t good = 0x02;
    while (good & 0x02) {
        good = inb(KBD_STATUS_PORT);
    }
    outb(KBD_STATUS_PORT, 0xFE);
    __asm__ volatile ("cli; hlt");
}

static void enter_transfer_data_mode(void) {
    vga_clear(0x1F); /* White on Blue */
    vga_write_at(4, 3, "hideoOS // DATA TRANSFER MODE ACTIVE", 0x1E);
    vga_write_at(4, 5, "Waiting for host connection over serial/USB...", 0x1F);
    while (1) {
        __asm__ volatile ("hlt");
    }
}

static void render_warning_ui(BootWarningAction selected) {
    const uint8_t bg_attr       = 0x07; /* Light Gray on Black */
    const uint8_t warn_attr     = 0x0C; /* Light Red on Black */
    const uint8_t normal_opt    = 0x0F; /* White on Black */
    const uint8_t selected_opt  = 0x70; /* Black on Light Gray (Highlighted) */

    vga_clear(bg_attr);
    vga_write_at(6, 4, "cannot run hideo system.", warn_attr);

    if (selected == BOOT_ACTION_REBOOT) {
        vga_write_at(8, 7, "> reboot", selected_opt);
        vga_write_at(8, 9, "  transfer data", normal_opt);
    } else {
        vga_write_at(8, 7, "  reboot", normal_opt);
        vga_write_at(8, 9, "> transfer data", selected_opt);
    }
}

BootWarningAction hideo_show_boot_warning(void) {
    BootWarningAction selected = BOOT_ACTION_REBOOT;
    render_warning_ui(selected);

    while (1) {
        uint8_t sc = kbd_read_scancode_blocking();

        /* Ignore key release break codes (bit 7 set) */
        if (sc & 0x80) {
            continue;
        }

        if (sc == SCANCODE_UP || sc == SCANCODE_DOWN) {
            selected = (selected == BOOT_ACTION_REBOOT)
                       ? BOOT_ACTION_TRANSFER_DATA
                       : BOOT_ACTION_REBOOT;
            render_warning_ui(selected);
        } else if (sc == SCANCODE_ENTER) {
            if (selected == BOOT_ACTION_REBOOT) {
                system_reboot();
            } else {
                enter_transfer_data_mode();
            }
            return selected;
        }
    }
}

void hideo_check_startup_warning(void) {
    /* Non-blocking check during early boot for shortcut key */
    if (inb(KBD_STATUS_PORT) & 0x01) {
        uint8_t sc = inb(KBD_DATA_PORT);
        if (sc == SCANCODE_F12) {
            hideo_show_boot_warning();
        }
    }
}
