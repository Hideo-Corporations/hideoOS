@module hideo.sys.panic_hook
@target hideoOS_v1_80s
@arch Z80_EXT_16BIT

import hideo.kern.vga_text as vga
import hideo.kern.timer_pit as pit
import hideo.kern.cpu_irq as irq

const ATTR_PANIC_BG: u8 = 0x4F
const ATTR_PANIC_HI: u8 = 0x4E
const ENCODE_DELAY_MS: u16 = 7000
const RECOVER_DELAY_MS: u16 = 20000

fn panic_fill_crt(attr: u8) -> void {
    var row: u8 = 0
    while (row < 25) {
        var col: u8 = 0
        while (col < 80) {
            vga.put_cell(col, row, 0x20, attr)
            col = col + 1
        }
        row = row + 1
    }
    vga.hw_cursor(0, 24)
}

fn panic_encode_vram() -> void {
    var addr: u16 = 0
    while (addr < 2000) {
        var raw_ch: u8 = vga.peek_cell_char(addr)
        var encoded: u8 = (raw_ch ^ 0x5A) + 0x15
        vga.poke_cell(addr, encoded, ATTR_PANIC_HI)
        addr = addr + 1
    }
}

fn trigger_0x15_crash() -> void {
    irq.disable_all()
    panic_fill_crt(ATTR_PANIC_BG)

    vga.write_str(2, 2, "*** HIDEO-OS KERNEL PANIC :: EXCEPTION %15 ***", ATTR_PANIC_HI)
    vga.write_str(2, 4, "FAULT ADDRESS : 0x0015:0xFF4A", ATTR_PANIC_BG)
    vga.write_str(2, 5, "STATUS        : STACK CORRUPTION ON ESCAPE TOKEN", ATTR_PANIC_BG)
    vga.write_str(2, 8, "WAITING 7 SECONDS TO ENCODE DISPLAY BUFFER...", ATTR_PANIC_BG)

    pit.sleep_ms(ENCODE_DELAY_MS)
    panic_encode_vram()

    vga.write_str(2, 22, "VRAM ENCODED. SYSTEM RESUMING IN 20 SECONDS...", ATTR_PANIC_BG)
    pit.sleep_ms(RECOVER_DELAY_MS)

    irq.enable_all()
}

export fn check_cmd_fault(cmd: str) -> bool {
    if (str_eq(cmd, "%15")) {
        trigger_0x15_crash()
        return true
    }
    return false
}
