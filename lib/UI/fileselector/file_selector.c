// file_selector.c
// Freestanding Interactive VGA File Selector for hideoOS & Hideo App Labs

#include <stdint.h>
#include <stdbool.h>

#define VGA_MEMORY      ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH       80
#define VGA_HEIGHT      25

// VGA Color Attributes
#define COLOR_DEFAULT   0x0F // White on Black
#define COLOR_HEADER    0x0B // Cyan on Black
#define COLOR_HIGHLIGHT 0x70 // Black on Light Grey (Selection bar)
#define COLOR_DIR       0x0E // Yellow on Black
#define COLOR_HINT      0x08 // Dark Grey on Black

// PS/2 Keyboard Scancodes
#define KEY_UP          0x48
#define KEY_DOWN        0x50
#define KEY_ENTER       0x1C
#define KEY_ESC         0x01

#define MAX_ENTRIES     64
#define MAX_NAME_LEN    64

typedef struct {
    char name[MAX_NAME_LEN];
    bool is_directory;
    uint32_t size_bytes;
} HideoFileEntry;

// External hideoOS Kernel & Hardware Hooks
extern uint8_t kbd_read_scancode(void);
extern int     hfs_list_dir(const char* path, HideoFileEntry* out_entries, int max_count);
extern void    str_copy(char* dst, const char* src, int max_len);
extern void    str_append(char* dst, const char* src, int max_len);

static inline uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

static void vga_clear_screen(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEMORY[i] = vga_entry(' ', COLOR_DEFAULT);
    }
}

static void vga_print_at(int x, int y, const char* str, uint8_t color) {
    int i = 0;
    while (str[i] != '\0' && (x + i) < VGA_WIDTH) {
        VGA_MEMORY[y * VGA_WIDTH + (x + i)] = vga_entry(str[i], color);
        i++;
    }
}

static void vga_fill_row(int y, uint8_t color) {
    for (int x = 0; x < VGA_WIDTH; x++) {
        VGA_MEMORY[y * VGA_WIDTH + x] = vga_entry(' ', color);
    }
}

static void render_selector_ui(const char* current_path, HideoFileEntry* entries, int count, int selected_idx) {
    vga_clear_screen();

    // Top Header Banner
    vga_print_at(2, 1, "HIDEO OS // FILE SELECTOR", COLOR_HEADER);
    vga_print_at(2, 2, "Path: ", COLOR_DEFAULT);
    vga_print_at(8, 2, current_path, COLOR_DIR);
    vga_print_at(2, 3, "----------------------------------------------------------------------------", COLOR_HINT);

    // File List (Rows 4 to 21)
    int visible_rows = 18;
    int scroll_offset = 0;
    if (selected_idx >= visible_rows) {
        scroll_offset = selected_idx - visible_rows + 1;
    }

    for (int i = 0; i < visible_rows && (i + scroll_offset) < count; i++) {
        int entry_idx = i + scroll_offset;
        int row = 4 + i;
        bool is_selected = (entry_idx == selected_idx);

        uint8_t row_color = is_selected ? COLOR_HIGHLIGHT : 
                            (entries[entry_idx].is_directory ? COLOR_DIR : COLOR_DEFAULT);

        if (is_selected) {
            vga_fill_row(row, COLOR_HIGHLIGHT);
            vga_print_at(2, row, "> ", row_color);
        } else {
            vga_print_at(2, row, "  ", row_color);
        }

        if (entries[entry_idx].is_directory) {
            vga_print_at(4, row, "[DIR] ", row_color);
            vga_print_at(10, row, entries[entry_idx].name, row_color);
        } else {
            vga_print_at(4, row, entries[entry_idx].name, row_color);
        }
    }

    if (count == 0) {
        vga_print_at(4, 5, "(Directory is empty)", COLOR_HINT);
    }

    // Bottom Controls Bar
    vga_print_at(2, 22, "----------------------------------------------------------------------------", COLOR_HINT);
    vga_print_at(2, 23, "[UP/DOWN] Navigate   [ENTER] Select / Open Dir   [ESC] Cancel", COLOR_HEADER);
}

// Opens the interactive selector and writes the chosen file path to `out_selected_path`.
// Returns true if a file was picked, false if cancelled with ESC.
bool hideo_select_file(const char* start_dir, char* out_selected_path, int max_path_len) {
    char current_path[256];
    HideoFileEntry entries[MAX_ENTRIES];
    int selected_idx = 0;

    str_copy(current_path, start_dir, sizeof(current_path));

    while (true) {
        int count = hfs_list_dir(current_path, entries, MAX_ENTRIES);
        if (selected_idx >= count) {
            selected_idx = (count > 0) ? count - 1 : 0;
        }

        render_selector_ui(current_path, entries, count, selected_idx);

        uint8_t scancode = kbd_read_scancode();

        if (scancode == KEY_UP) {
            if (selected_idx > 0) {
                selected_idx--;
            }
        } else if (scancode == KEY_DOWN) {
            if (selected_idx < count - 1) {
                selected_idx++;
            }
        } else if (scancode == KEY_ENTER && count > 0) {
            HideoFileEntry* chosen = &entries[selected_idx];

            if (chosen->is_directory) {
                // Enter subdirectory
                str_append(current_path, chosen->name, sizeof(current_path));
                str_append(current_path, "/", sizeof(current_path));
                selected_idx = 0;
            } else {
                // Build full path and return selected file
                str_copy(out_selected_path, current_path, max_path_len);
                str_append(out_selected_path, chosen->name, max_path_len);
                return true;
            }
        } else if (scancode == KEY_ESC) {
            out_selected_path[0] = '\0';
            return false;
        }
    }
}
