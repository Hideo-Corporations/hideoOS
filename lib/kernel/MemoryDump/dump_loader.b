/* dump_loader.b - hideoOS MemoryDump DumpLoader in B */

/* Global state words for MemoryDump attributes */
vga_buf      0xB8000;
vga_width    80;
vga_height   25;
dump_start   0x00100000;
dump_end     0x001FFFFF;
fault_code   0;
reg_eip      0;
reg_esp      0;
reg_cr2      0;
valid_hdr    0;

/* Snapshot ring buffer (16 entries * 3 words: addr, len, fault) */
snap_ring[48];
snap_count   0;
snap_head    0;

/* Read little-endian 32-bit word from byte buffer 'buf' at byte index 'off' */
read_u32(buf, off) {
    auto b0, b1, b2, b3;
    b0 = char(buf, off);
    b1 = char(buf, off + 1);
    b2 = char(buf, off + 2);
    b3 = char(buf, off + 3);
    return (b0 | (b1 << 8) | (b2 << 16) | (b3 << 24));
}

/* Verify hideoOS magic header 'HDMP' (0x48, 0x44, 0x4D, 0x50) */
validate_magic(buf, len) {
    if (len < 4) {
        valid_hdr = 0;
        return (0);
    }
    if (char(buf, 0) == 0x48 &
        char(buf, 1) == 0x44 &
        char(buf, 2) == 0x4D &
        char(buf, 3) == 0x50) {
        valid_hdr = 1;
        return (1);
    }
    valid_hdr = 0;
    return (0);
}

/* Record snapshot metadata into the 16-slot ring buffer */
record_snapshot(addr, payload_len) {
    auto idx;
    idx = snap_head * 3;
    snap_ring[idx]     = addr;
    snap_ring[idx + 1] = payload_len;
    snap_ring[idx + 2] = fault_code;

    snap_head = (snap_head + 1) % 16;
    if (snap_count < 16)
        snap_count++;
}

/* Write a single character with VGA attribute byte directly to 0xB8000 */
vga_putc(x, y, ch, attr) {
    auto offset, cell;
    offset = (y * vga_width + x) * 2;
    cell = ch | (attr << 8);
    lchar(vga_buf, offset, ch);
    lchar(vga_buf, offset + 1, attr);
}

/* Print null-terminated B string to VGA row 'y' */
vga_prints(x, y, str, attr) {
    auto i, c;
    i = 0;
    while ((c = char(str, i)) != '*e') {
        vga_putc(x + i, y, c, attr);
        i++;
    }
}

/* Print 32-bit value as 8 uppercase hex digits on VGA */
vga_print_hex(x, y, val, attr) {
    auto i, nib, ch;
    vga_prints(x, y, "0x", attr);
    i = 0;
    while (i < 8) {
        nib = (val >> ((7 - i) * 4)) & 0xF;
        if (nib < 10)
            ch = '0' + nib;
        else
            ch = 'A' + (nib - 10);
        vga_putc(x + 2 + i, y, ch, attr);
        i++;
    }
}

/* Parse MemoryDump header and payload from raw buffer */
load_dump(buf, len) {
    extrn vga_prints, vga_print_hex;
    auto payload_len;

    if (!validate_magic(buf, len)) {
        vga_prints(0, 0, "[DumpLoader] Invalid HDMP magic header.", 0x0C);
        return (0);
    }

    if (len >= 28) {
        fault_code = read_u32(buf, 4);
        dump_start = read_u32(buf, 8);
        dump_end   = read_u32(buf, 12);
        reg_eip    = read_u32(buf, 16);
        reg_esp    = read_u32(buf, 20);
        reg_cr2    = read_u32(buf, 24);
    }

    if (len > 28) {
        payload_len = len - 28;
        record_snapshot(dump_start, payload_len);
    }

    vga_prints(0, 0, "[DumpLoader] MemoryDump Loaded.", 0x0A);
    vga_prints(0, 1, "FAULT: ", 0x0F);
    vga_print_hex(7, 1, fault_code, 0x0E);
    vga_prints(0, 2, "EIP:   ", 0x0F);
    vga_print_hex(7, 2, reg_eip, 0x0B);
    vga_prints(0, 3, "CR2:   ", 0x0F);
    vga_print_hex(7, 3, reg_cr2, 0x0B);

    return (1);
}

/* Entry point with sample in-memory HDMP test buffer */
main() {
    extrn load_dump;
    auto sample[8]; /* 32 bytes packed into 8 32-bit words */

    /* 'HDMP' (little-endian 0x504D4448) */
    sample[0] = 0x504D4448;
    /* Fault 0x0E (Page Fault) */
    sample[1] = 0x0000000E;
    /* dump_start = 0x00100000 */
    sample[2] = 0x00100000;
    /* dump_end = 0x001FFFFF */
    sample[3] = 0x001FFFFF;
    /* EIP = 0x00104A20 */
    sample[4] = 0x00104A20;
    /* ESP = 0x001FF000 */
    sample[5] = 0x001FF000;
    /* CR2 = 0x00000000 */
    sample[6] = 0x00000000;
    /* 4 payload bytes: 0x55, 0x89, 0xE5, 0x83 */
    sample[7] = 0x83E58955;

    load_dump(sample, 32);
    return (0);
}
