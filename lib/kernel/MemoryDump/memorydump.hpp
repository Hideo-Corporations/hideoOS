#ifndef HIDEO_OS_MEMORY_DUMP_HPP
#define HIDEO_OS_MEMORY_DUMP_HPP

#include <stdint.h>
#include <stddef.h>

namespace hideoOS {
namespace kernel {

struct CPUState {
    uint32_t eax, ebx, ecx, edx;
    uint32_t esi, edi, ebp, esp;
    uint32_t eip, eflags;
};

class MemoryDump {
public:
    static void enter_mode(const CPUState* state, uintptr_t dump_addr, size_t byte_count);

private:
    static constexpr uintptr_t VGA_BUFFER = 0xB8000;
    static constexpr size_t VGA_WIDTH = 80;
    static constexpr size_t VGA_HEIGHT = 25;

    static void clear_screen(uint8_t color);
    static void print_at(size_t x, size_t y, const char* str, uint8_t color);
    static void print_hex32(size_t x, size_t y, uint32_t val, uint8_t color);
    static void print_hex8(size_t x, size_t y, uint8_t val, uint8_t color);
    static void halt_system();
};

} // namespace kernel
} // namespace hideoOS

#endif // HIDEO_OS_MEMORY_DUMP_HPP
