/* hideoOS Kernel - Deep Level Fastboot Protocol Handler (B Language) */

/* Hardware & Memory Map Constants */
VGA_BASE    01340000;   /* 0xB8000 in octal */
USB_STAT    01770000;   /* Memory-mapped USB controller status */
USB_DATA    01770004;   /* Memory-mapped USB FIFO buffer */
FLASH_BASE  02000000;   /* Raw NAND/Flash write window */
SYS_CTRL    01777770;   /* System reset / power control register */

/* Fastboot Protocol Opcodes (Packed ASCII words) */
CMD_GETV    'getv';
CMD_DOWN    'down';
CMD_FLSH    'flsh';
CMD_REBT    'rebt';
CMD_OEM     'oem ';

/* Global Kernel State */
fb_buf[2048];           /* 8KB staging buffer (2048 32-bit words) */
dl_size;                /* Active payload size in words */
lock_state;             /* 0 = unlocked, 1 = locked */

/* Entry point called by kernel trap when fastboot mode is triggered */
fb_main() {
    auto cmd, running;
    extrn lock_state, dl_size;

    lock_state = 1;     /* Default to locked bootloader */
    dl_size = 0;
    running = 1;

    fb_vga_print("hideoOS KERNEL: FASTBOOT MODE ACTIVE*n", 017);

    while (running) {
        cmd = fb_usb_read_word();
        
        if (cmd == CMD_GETV) {
            fb_send_resp("OKAYhideoOS-0.9-deep");
        } else if (cmd == CMD_DOWN) {
            fb_handle_download();
        } else if (cmd == CMD_FLSH) {
            fb_handle_flash();
        } else if (cmd == CMD_OEM) {
            fb_handle_oem();
        } else if (cmd == CMD_REBT) {
            fb_send_resp("OKAY");
            fb_hw_reset();
            running = 0;
        } else {
            fb_send_resp("FAILunknown command");
        }
    }
}

/* Receive raw payload into kernel staging buffer */
fb_handle_download() {
    auto i, size;
    extrn fb_buf, dl_size;

    size = fb_usb_read_word();
    if (size > 2048) {
        fb_send_resp("FAILbuffer overflow");
        return;
    }

    dl_size = size;
    fb_send_resp("DATA");

    i = 0;
    while (i < size) {
        fb_buf[i] = fb_usb_read_word();
        i++;
    }

    fb_vga_print("[FB] Payload staged in kernel RAM.*n", 012);
    fb_send_resp("OKAY");
}

/* Commit staged buffer directly to raw flash sectors */
fb_handle_flash() {
    auto part_id, i, flash_ptr;
    extrn fb_buf, dl_size, lock_state;

    part_id = fb_usb_read_word();

    if (lock_state) {
        fb_vga_print("[!] BLOCKED: Bootloader locked.*n", 014);
        fb_send_resp("FAILdevice is locked");
        return;
    }

    if (dl_size == 0) {
        fb_send_resp("FAILno data staged");
        return;
    }

    /* Calculate target flash offset from partition ID */
    flash_ptr = FLASH_BASE + (part_id * 010000);

    i = 0;
    while (i < dl_size) {
        *(flash_ptr + i) = fb_buf[i];
        i++;
    }

    dl_size = 0;
    fb_vga_print("[FB] Partition write complete.*n", 012);
    fb_send_resp("OKAY");
}

/* Handle OEM unlock/lock subcommands */
fb_handle_oem() {
    auto sub;
    extrn lock_state;

    sub = fb_usb_read_word();
    if (sub == 'unlk') {
        lock_state = 0;
        fb_vga_print("[!] WARNING: Bootloader unlocked.*n", 015);
        fb_send_resp("OKAY");
    } else if (sub == 'lock') {
        lock_state = 1;
        fb_vga_print("[FB] Bootloader locked.*n", 017);
        fb_send_resp("OKAY");
    } else {
        fb_send_resp("FAILinvalid oem flag");
    }
}

/* Poll USB controller FIFO for incoming 32-bit word */
fb_usb_read_word() {
    /* Bit 0 of USB_STAT indicates RX FIFO ready */
    while ((*USB_STAT & 01) == 0) {
        /* Spin-wait at kernel level */
    }
    return (*USB_DATA);
}

/* Push null-terminated response string to USB TX FIFO */
fb_send_resp(str) {
    auto i, c;
    i = 0;
    while ((c = char(str, i)) != '*e') {
        while ((*USB_STAT & 02) == 0) {
            /* Wait for TX buffer empty */
        }
        *USB_DATA = c;
        i++;
    }
}

/* Direct VGA text-mode output (row 0) */
fb_vga_print(str, attr) {
    auto i, c, vga;
    vga = VGA_BASE;
    i = 0;
    while ((c = char(str, i)) != '*e') {
        if (c == '*n') break;
        *(vga + i) = (attr << 8) | c;
        i++;
    }
}

/* Trigger cold hardware reboot via system control register */
fb_hw_reset() {
    *SYS_CTRL = 01;
    while (1) { }
}
