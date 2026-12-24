/* logo.c - hideoOS Boot Logo Display & Cleanup Handler */
#include <stdint.h>
#include <stdbool.h>

/* VGA Text Mode Buffer & Dimensions */
#define VGA_MEMORY      ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH       80
#define VGA_HEIGHT      25

/* Color Attributes */
#define COLOR_LOGO      0x0D  /* Light Magenta / Pink on Black */
#define COLOR_CLEAR     0x07  /* Standard Light Grey on Black */

/* PIT Hardware Timer Ports (for smooth wipe transition) */
#define PIT_COMMAND     0x43
#define PIT_CHANNEL_0   0x40

static bool logo_visible = false;

static const char* hideo_logo[] = {
    "  _     _     _             ___  ____  ",
    " | |__ (_) __| | ___  ___  / _ \\/ ___| ",
    " | '_ \\| |/ _` |/ _ \\/ _ \\| | | \\___ \\ ",
    " | | | | | (_| |  __/ (_) | |_| |___) |",
    " |_| |_|_|\\__,_|\\___|\\___/ \\___/|____/ "
};

#define LOGO_ROWS       5
#define LOGO_START_ROW  8
#define LOGO_START_COL  20

/* Inline assembly port I/O for hardware delay */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* Short hardware delay using PIT channel 0 */
static void logo_delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms; i++) {
        outb(PIT_COMMAND, 0x30);
        outb(PIT_CHANNEL_0, 0xA9); /* ~1ms at 1.193182 MHz (low byte) */
        outb(PIT_CHANNEL_0, 0x04); /* high byte */
        while ((inb(PIT_CHANNEL_0) & 0x80) == 0) {
            /* Wait for timer countdown */
        }
    }
}

/* Reset hardware VGA cursor to top-left (0,0) */
static void vga_reset_cursor(void) {
    outb(0x3D4, 0x0F);
    outb(0x3D5, 0x00);
    outb(0x3D4, 0x0E);
    outb(0x3D5, 0x00);
}

/* Draw the boot logo on screen during early boot */
void logo_show(void) {
    volatile uint16_t* vga = VGA_MEMORY;

    /* Clear screen first */
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga[i] = ((uint16_t)COLOR_CLEAR << 8) | ' ';
    }

    /* Render ASCII logo centered on screen */
    for (int r = 0; r < LOGO_ROWS; r++) {
        const char* line = hideo_logo[r];
        for (int c = 0; line[c] != '\0'; c++) {
            int index = (LOGO_START_ROW + r) * VGA_WIDTH + (LOGO_START_COL + c);
            vga[index] = ((uint16_t)COLOR_LOGO << 8) | (uint8_t)line[c];
        }
    }

    logo_visible = true;
}

/* Make the logo disappear cleanly once hideoOS finishes booting */
void logo_dismiss_on_boot_complete(bool use_wipe_effect) {
    if (!logo_visible) {
        return;
    }

    volatile uint16_t* vga = VGA_MEMORY;

    if (use_wipe_effect) {
        /* Top-to-bottom scanline wipe across the logo area */
        for (int r = LOGO_START_ROW; r < LOGO_START_ROW + LOGO_ROWS; r++) {
            for (int c = 0; c < VGA_WIDTH; c++) {
                vga[r * VGA_WIDTH + c] = ((uint16_t)COLOR_CLEAR << 8) | ' ';
            }
            logo_delay_ms(35);
        }
    }

    /* Full screen scrub to remove any residual boot artifacts */
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga[i] = ((uint16_t)COLOR_CLEAR << 8) | ' ';
    }

    vga_reset_cursor();
    logo_visible = false;
}
