// warning_dismiss.h
// Modal Warning Overlay with Screen Buffer Restoration for hideoOS

import sys.vga;
import sys.kbd;
import sys.mem;

const VGA_WIDTH  = 80;
const VGA_HEIGHT = 25;

// Modal Dimensions (Centered 66x9 box)
const BOX_X = 7;
const BOX_Y = 8;
const BOX_W = 66;
const BOX_H = 9;

// VGA Color Codes
const COLOR_BOX_BG     = 0x4F; // White on Red
const COLOR_BOX_BORDER = 0x4E; // Yellow on Red
const COLOR_BOX_HINT   = 0x47; // Light Grey on Red

// PS/2 Scancodes
const KEY_ENTER = 0x1C;
const KEY_ESC   = 0x01;

// Saves the underlying VGA cells before drawing the warning
fn backup_vga_region(x: u32, y: u32, w: u32, h: u32) -> *u16 {
    let cell_count = w * h;
    let backup_buf = mem.alloc(cell_count * 2); // 2 bytes per VGA character cell

    for (let row: u32 = 0; row < h; row++) {
        for (let col: u32 = 0; col < w; col++) {
            let cell = vga.read_cell(x + col, y + row);
            backup_buf[row * w + col] = cell;
        }
    }
    return backup_buf;
}

// Restores the saved VGA cells so the warning disappears cleanly
fn restore_vga_region(x: u32, y: u32, w: u32, h: u32, backup_buf: *u16) -> void {
    for (let row: u32 = 0; row < h; row++) {
        for (let col: u32 = 0; col < w; col++) {
            let saved_cell = backup_buf[row * w + col];
            vga.write_cell(x + col, y + row, saved_cell);
        }
    }
    mem.free(backup_buf);
}

fn draw_warning_modal() -> void {
    for (let row: u32 = BOX_Y; row < BOX_Y + BOX_H; row++) {
        for (let col: u32 = BOX_X; col < BOX_X + BOX_W; col++) {
            if (row == BOX_Y || row == BOX_Y + BOX_H - 1) {
                vga.put_char_at(col, row, '=', COLOR_BOX_BORDER);
            } else if (col == BOX_X || col == BOX_X + BOX_W - 1) {
                vga.put_char_at(col, row, '|', COLOR_BOX_BORDER);
            } else {
                vga.put_char_at(col, row, ' ', COLOR_BOX_BG);
            }
        }
    }

    vga.print_at(28, 9,  "[!] SYSTEM WARNING [!]", COLOR_BOX_BORDER);
    vga.print_at(10, 11, "cannot do previous operation, your storage may be too low.", COLOR_BOX_BG);
    vga.print_at(16, 13, "File selector background session exceeded 256 KB.", COLOR_BOX_HINT);
    vga.print_at(22, 15, "Press [ENTER] or [ESC] to dismiss", COLOR_BOX_BORDER);
}

// Exported to C/Assembly so trigger_storage_low_warning() can call it directly
export fn show_and_dismiss_storage_warning() -> void {
    // 1. Snapshot the file selector screen behind the box
    let saved_screen = backup_vga_region(BOX_X, BOX_Y, BOX_W, BOX_H);

    // 2. Render the red warning box
    draw_warning_modal();

    // 3. Wait until Enter or ESC is pressed
    while (true) {
        let scancode = kbd.read_scancode();
        if (scancode == KEY_ENTER || scancode == KEY_ESC) {
            break;
        }
    }

    // 4. Erase the warning and restore the underlying UI
    restore_vga_region(BOX_X, BOX_Y, BOX_W, BOX_H, saved_screen);
}
