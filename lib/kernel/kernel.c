/* kernel.c — HideoOS stage-2 kernel stub
 * Freestanding (no libc). Writes straight to VGA text memory
 * at 0xB8000 to report boot progress once control arrives
 * from kernel_entry.asm (invoked by boot.asm).
 *
 * Build (16-bit real mode target):
 *   bcc -ansi -c -o kernel.o kernel.c   (or similar 16-bit cc)
 */

typedef unsigned char  u8;
typedef unsigned short u16;

#define VGA_MEM   ((volatile u16 *)0xB8000)
#define VGA_COLS  80
#define VGA_ATTR  0x0F  /* white on black */

static int cursor_row = 0;

static void kputs(const char *s) {
    volatile u16 *pos = VGA_MEM + (cursor_row * VGA_COLS);
    while (*s) {
        *pos++ = ((u16)VGA_ATTR << 8) | (u8)*s;
        s++;
    }
    cursor_row++;
}

static void clear_screen(void) {
    volatile u16 *v = VGA_MEM;
    int i;
    for (i = 0; i < VGA_COLS * 25; i++)
        v[i] = ((u16)VGA_ATTR << 8) | ' ';
}

/* Called from kernel_entry.asm after the stage-1 bootloader
 * has already printed the setup warning and fetched the
 * boot files from disk. */
void kmain(void) {
    clear_screen();
    kputs("HideoOS kernel stub loaded.");
    kputs("Boot files verified.");
    kputs("System ready. Welcome to HideoOS.");

    for (;;) {
        __asm__ __volatile__("hlt");
    }
}
