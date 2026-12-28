#include "memorydump.hpp"

namespace hideoOS {
namespace kernel {

void MemoryDump::enter_mode(const CPUState* state, uintptr_t dump_addr, size_t byte_count) {
    // White text (0xF) on Blue background (0x1)
    const uint8_t bg_attr = 0x1F;
    const uint8_t highlight_attr = 0x1E; // Yellow on Blue

    clear_screen(bg_attr);

    print_at(2, 1, "=== hideoOS KERNEL MEMORY DUMP MODE ===", highlight_attr);

    if (state != nullptr) {
        print_at(2, 3, "EAX:", bg_attr); print_hex32(7, 3, state->eax, highlight_attr);
        print_at(18, 3, "EBX:", bg_attr); print_hex32(23, 3, state->ebx, highlight_attr);
        print_at(34, 3, "ECX:", bg_attr); print_hex32(39, 3, state->ecx, highlight_attr);
        print_at(50, 3, "EDX:", bg_attr); print_hex32(55, 3, state->edx, highlight_attr);

        print_at(2, 4, "ESI:", bg_attr); print_hex32(7, 4, state->esi, highlight_attr);
        print_at(18, 4, "EDI:", bg_attr); print_hex32(23, 4, state->edi, highlight_attr);
        print_at(34, 4, "EBP:", bg_attr); print_hex32(39, 4, state->ebp, highlight_attr);
        print_at(50, 4, "ESP:", bg_attr); print_hex32(55, 4, state->esp, highlight_attr);

        print_at(2, 5, "EIP:", bg_attr); print_hex32(7, 5, state->eip, highlight_attr);
        print_at(18, 5, "FLG:", bg_attr); print_hex32(23, 5, state->eflags, highlight_attr);
    }

    print_at(2, 7, "ADDRESS    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F  ASCII", highlight_attr);

    const volatile uint8_t* mem = reinterpret_cast<const volatile uint8_t*>(dump_addr);
    size_t max_rows = 14;
    size_t rows = (byte_count + 15) / 16;
    if (rows > max_rows) rows = max_rows;

    for (size_t row = 0; row < rows; ++row) {
        size_t y = 8 + row;
        uintptr_t row_addr = dump_addr + (row * 16);
        print_hex32(2, y, static_cast<uint32_t>(row_addr), bg_attr);

        char ascii_buf[17];
        for (size_t col = 0; col < 16; ++col) {
            size_t offset = (row * 16) + col;
            size_t x_pos = 13 + (col * 3) + (col >= 8 ? 1 : 0);

            if (offset < byte_count) {
                uint8_t byte_val = mem[offset];
                print_hex8(x_pos, y, byte_val, bg_attr);
                ascii_buf[col] = (byte_val >= 32 && byte_val <= 126) ? static_cast<char>(byte_val) : '.';
            } else {
                print_at(x_pos, y, "  ", bg_attr);
                ascii_buf[col] = ' ';
            }
        }
        ascii_buf[16] = '\0';
        print_at(63, y, ascii_buf, highlight_attr);
    }

    print_at(2, 23, "SYSTEM HALTED. POWER CYCLE OR RESET TO EXIT MEMORY DUMP.", highlight_attr);
    halt_system();
}

void MemoryDump::clear_screen(uint8_t color) {
    volatile uint16_t* vga = reinterpret_cast<volatile uint16_t*>(VGA_BUFFER);
    uint16_t blank = static_cast<uint16_t>(' ') | (static_cast<uint16_t>(color) << 8);
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; ++i) {
        vga[i] = blank;
    }
}

void MemoryDump::print_at(size_t x, size_t y, const char* str, uint8_t color) {
    volatile uint16_t* vga = reinterpret_cast<volatile uint16_t*>(VGA_BUFFER);
    size_t idx = y * VGA_WIDTH + x;
    for (size_t i = 0; str[i] != '\0' && (x + i) < VGA_WIDTH; ++i) {
        vga[idx + i] = static_cast<uint16_t>(str[i]) | (static_cast<uint16_t>(color) << 8);
    }
}

void MemoryDump::print_hex32(size_t x, size_t y, uint32_t val, uint8_t color) {
    const char hex_chars[] = "0123456789ABCDEF";
    char buf[9];
    for (int i = 7; i >= 0; --i) {
        buf[i] = hex_chars[val & 0xF];
        val >>= 4;
    }
    buf[8] = '\0';
    print_at(x, y, buf, color);
}

void MemoryDump::print_hex8(size_t x, size_t y, uint8_t val, uint8_t color) {
    const char hex_chars[] = "0123456789ABCDEF";
    char buf[3];
    buf[0] = hex_chars[(val >> 4) & 0xF];
    buf[1] = hex_chars[val & 0xF];
    buf[2] = '\0';
    print_at(x, y, buf, color);
}

void MemoryDump::halt_system() {
    asm volatile ("cli");
    while (true) {
        asm volatile ("hlt");
    }
}

} // namespace kernel
} // namespace hideoOS
