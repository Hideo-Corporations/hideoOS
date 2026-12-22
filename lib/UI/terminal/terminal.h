@module hideo.sys.terminal
@target hideoOS_v1_80s
@arch Z80_EXT_16BIT

import hideo.kern.vga_text as vga
import hideo.kern.kbd_irq as kbd
import hideo.kern.fs_rom as fs
import hideo.kern.mem_pool as mem

const TERM_COLS: u8 = 80
const TERM_ROWS: u8 = 25
const CMD_MAX_LEN: u16 = 128
const HIST_SLOTS: u8 = 8
const ATTR_DEFAULT: u8 = 0x0A
const ATTR_HEADER: u8 = 0x70
const ATTR_ERR: u8 = 0x0C

struct TermState {
    cursor_x: u8,
    cursor_y: u8,
    cmd_len: u16,
    cmd_buf: [u8; 128],
    hist_idx: u8,
    hist_ring: [[u8; 128]; 8],
    running: bool,
    current_drive: u8
}

var sys_term: TermState

fn term_clear() -> void {
    var row: u8 = 0
    while (row < TERM_ROWS) {
        var col: u8 = 0
        while (col < TERM_COLS) {
            vga.put_cell(col, row, 0x20, ATTR_DEFAULT)
            col = col + 1
        }
        row = row + 1
    }
    sys_term.cursor_x = 0
    sys_term.cursor_y = 2
}

fn term_draw_banner() -> void {
    var col: u8 = 0
    while (col < TERM_COLS) {
        vga.put_cell(col, 0, 0x20, ATTR_HEADER)
        col = col + 1
    }
    vga.write_str(1, 0, "HIDEO-OS TERMINAL [REV 1.04] :: 64KB OK", ATTR_HEADER)
    vga.write_str(58, 0, "CASCADES-H KERNEL", ATTR_HEADER)
}

fn term_scroll_up() -> void {
    var r: u8 = 2
    while (r < TERM_ROWS - 1) {
        vga.copy_row(r + 1, r)
        r = r + 1
    }
    var c: u8 = 0
    while (c < TERM_COLS) {
        vga.put_cell(c, TERM_ROWS - 1, 0x20, ATTR_DEFAULT)
        c = c + 1
    }
    sys_term.cursor_y = TERM_ROWS - 1
}

fn term_newline() -> void {
    sys_term.cursor_x = 0
    sys_term.cursor_y = sys_term.cursor_y + 1
    if (sys_term.cursor_y >= TERM_ROWS) {
        term_scroll_up()
    }
    vga.hw_cursor(sys_term.cursor_x, sys_term.cursor_y)
}

fn term_print(msg: str, attr: u8) -> void {
    var i: u16 = 0
    var len: u16 = str_len(msg)
    while (i < len) {
        var ch: u8 = str_at(msg, i)
        if (ch == 0x0A) {
            term_newline()
        } else {
            vga.put_cell(sys_term.cursor_x, sys_term.cursor_y, ch, attr)
            sys_term.cursor_x = sys_term.cursor_x + 1
            if (sys_term.cursor_x >= TERM_COLS) {
                term_newline()
            }
        }
        i = i + 1
    }
    vga.hw_cursor(sys_term.cursor_x, sys_term.cursor_y)
}

fn term_prompt() -> void {
    term_print("H:", ATTR_DEFAULT)
    vga.put_cell(sys_term.cursor_x, sys_term.cursor_y, sys_term.current_drive, ATTR_DEFAULT)
    sys_term.cursor_x = sys_term.cursor_x + 1
    term_print("> ", ATTR_DEFAULT)
    sys_term.cmd_len = 0
}

fn hist_push() -> void {
    if (sys_term.cmd_len == 0) {
        return
    }
    var i: u16 = 0
    while (i < CMD_MAX_LEN) {
        sys_term.hist_ring[sys_term.hist_idx][i] = sys_term.cmd_buf[i]
        i = i + 1
    }
    sys_term.hist_idx = (sys_term.hist_idx + 1) % HIST_SLOTS
}

fn cmd_exec_dir() -> void {
    term_print("VOLUME IN DRIVE ", ATTR_DEFAULT)
    vga.put_cell(sys_term.cursor_x, sys_term.cursor_y, sys_term.current_drive, ATTR_DEFAULT)
    term_newline()
    var count: u16 = fs.entry_count(sys_term.current_drive)
    var idx: u16 = 0
    while (idx < count) {
        var entry: fs.DirEntry = fs.read_entry(sys_term.current_drive, idx)
        term_print("  ", ATTR_DEFAULT)
        term_print(entry.name, ATTR_DEFAULT)
        term_print("   ", ATTR_DEFAULT)
        term_print(u16_to_str(entry.bytes), ATTR_DEFAULT)
        term_print(" B\n", ATTR_DEFAULT)
        idx = idx + 1
    }
}

fn cmd_exec_mem() -> void {
    var free_b: u16 = mem.get_free_bytes()
    term_print("FREE SYSTEM RAM: ", ATTR_DEFAULT)
    term_print(u16_to_str(free_b), ATTR_DEFAULT)
    term_print(" BYTES\n", ATTR_DEFAULT)
}

fn cmd_exec_help() -> void {
    term_print("HIDEO-OS COMMANDS:\n", ATTR_DEFAULT)
    term_print("  CLS   - CLEAR CRT DISPLAY\n", ATTR_DEFAULT)
    term_print("  DIR   - LIST VOLUME FILES\n", ATTR_DEFAULT)
    term_print("  MEM   - CHECK FREE RAM\n", ATTR_DEFAULT)
    term_print("  VER   - KERNEL REVISION\n", ATTR_DEFAULT)
    term_print("  HALT  - PARK HEADS & EXIT\n", ATTR_DEFAULT)
}

fn term_dispatch() -> void {
    term_newline()
    if (sys_term.cmd_len == 0) {
        return
    }
    hist_push()
    var cmd: str = buf_to_str(sys_term.cmd_buf, sys_term.cmd_len)
    if (str_eq(cmd, "CLS")) {
        term_clear()
        term_draw_banner()
    } else if (str_eq(cmd, "DIR")) {
        cmd_exec_dir()
    } else if (str_eq(cmd, "MEM")) {
        cmd_exec_mem()
    } else if (str_eq(cmd, "VER")) {
        term_print("HIDEO-OS 1.04 (C) 1983 HIDEO LTD\n", ATTR_DEFAULT)
    } else if (str_eq(cmd, "HELP")) {
        cmd_exec_help()
    } else if (str_eq(cmd, "HALT")) {
        term_print("SYSTEM HALTED. SAFE TO POWER OFF.\n", ATTR_ERR)
        sys_term.running = false
    } else {
        term_print("BAD COMMAND OR FILE NAME\n", ATTR_ERR)
    }
}

fn term_handle_key(scancode: u8, ascii: u8) -> void {
    if (ascii == 0x0D) {
        term_dispatch()
        if (sys_term.running) {
            term_prompt()
        }
        return
    }
    if (ascii == 0x08) {
        if (sys_term.cmd_len > 0) {
            sys_term.cmd_len = sys_term.cmd_len - 1
            sys_term.cursor_x = sys_term.cursor_x - 1
            vga.put_cell(sys_term.cursor_x, sys_term.cursor_y, 0x20, ATTR_DEFAULT)
            vga.hw_cursor(sys_term.cursor_x, sys_term.cursor_y)
        }
        return
    }
    if (ascii >= 0x20 && ascii <= 0x7E) {
        if (sys_term.cmd_len < CMD_MAX_LEN - 1) {
            var upper: u8 = ascii
            if (upper >= 0x61 && upper <= 0x7A) {
                upper = upper - 0x20
            }
            sys_term.cmd_buf[sys_term.cmd_len] = upper
            sys_term.cmd_len = sys_term.cmd_len + 1
            vga.put_cell(sys_term.cursor_x, sys_term.cursor_y, upper, ATTR_DEFAULT)
            sys_term.cursor_x = sys_term.cursor_x + 1
            vga.hw_cursor(sys_term.cursor_x, sys_term.cursor_y)
        }
    }
}

export fn main() -> u8 {
    sys_term.running = true
    sys_term.current_drive = 0x41
    sys_term.hist_idx = 0
    term_clear()
    term_draw_banner()
    term_print("READY.\n", ATTR_DEFAULT)
    term_prompt()

    while (sys_term.running) {
        if (kbd.has_event()) {
            var ev: kbd.KeyEvent = kbd.pop_event()
            term_handle_key(ev.scancode, ev.ascii)
        }
    }
    return 0
}
