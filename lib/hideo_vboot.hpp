#ifndef HIDEO_VBOOT_HPP
#define HIDEO_VBOOT_HPP

#include <stdint.h>
#include <stddef.h>

extern "C" {
#include "hideo_hash.h"
}

namespace hideo {
namespace vboot {

constexpr uint32_t MAGIC_HEADER = 0x4849444F; // "HIDO"
constexpr uint64_t SYSTEM_SEED  = 0x486964656F4F53ULL;

enum class BootState : uint8_t {
    GREEN_VERIFIED = 0, // Locked bootloader, valid signature/hash
    YELLOW_CUSTOM  = 1, // Locked bootloader, custom developer key
    ORANGE_UNLOCKED = 2, // Unlocked bootloader, skip hash enforcement
    RED_CORRUPTED  = 3  // Locked bootloader, hash mismatch or invalid header
};

struct BootImageHeader {
    uint32_t magic;
    uint32_t version;
    uint64_t image_size;
    uint64_t expected_hash;
    uint32_t flags;
    uint32_t reserved;
} __attribute__((packed));

class VerifiedBoot {
public:
    explicit constexpr VerifiedBoot(bool is_unlocked) noexcept
        : unlocked_(is_unlocked) {}

    [[nodiscard]] BootState verify_image(const BootImageHeader* header, const void* payload) const noexcept {
        if (!header || !payload || header->magic != MAGIC_HEADER) {
            return BootState::RED_CORRUPTED;
        }

        if (unlocked_) {
            return BootState::ORANGE_UNLOCKED;
        }

        if (header->image_size == 0) {
            return BootState::RED_CORRUPTED;
        }

        uint64_t computed_hash = hideo_hash_bytes(payload, static_cast<size_t>(header->image_size), SYSTEM_SEED);

        if (!constant_time_equals(computed_hash, header->expected_hash)) {
            return BootState::RED_CORRUPTED;
        }

        return (header->flags & 0x1) ? BootState::YELLOW_CUSTOM : BootState::GREEN_VERIFIED;
    }

    [[nodiscard]] static constexpr bool is_boot_allowed(BootState state) noexcept {
        return state != BootState::RED_CORRUPTED;
    }

    [[nodiscard]] static constexpr const char* state_banner(BootState state) noexcept {
        switch (state) {
            case BootState::GREEN_VERIFIED:  return "[OK] - Verified Boot Passed.";
            case BootState::YELLOW_CUSTOM:   return "[!] - Custom OS Key Loaded.";
            case BootState::ORANGE_UNLOCKED: return "[!] - Bootloader Unlocked. Integrity Unchecked.";
            case BootState::RED_CORRUPTED:   return "[X] - Verification Failed. Halting System.";
            default:                         return "[X] - Unknown Boot State.";
        }
    }

private:
    bool unlocked_;

    [[nodiscard]] static constexpr bool constant_time_equals(uint64_t a, uint64_t b) noexcept {
        return (a ^ b) == 0;
    }
};

} // namespace vboot
} // namespace hideo

#endif // HIDEO_VBOOT_HPP
