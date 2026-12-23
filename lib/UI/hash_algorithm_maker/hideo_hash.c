#include "hideo_hash.h"

#define HIDEO_PRIME_64  0x100000001b3ULL
#define HIDEO_OFFSET_64 0xcbf29ce484222325ULL

static inline uint64_t rotl64(uint64_t x, int r) {
    return (x << r) | (x >> (64 - r));
}

void hideo_hash_init(hideo_hash_ctx_t *ctx, uint64_t seed) {
    if (!ctx) return;
    ctx->state = HIDEO_OFFSET_64 ^ seed;
    ctx->total_bytes = 0;
}

void hideo_hash_update(hideo_hash_ctx_t *ctx, const void *data, size_t len) {
    if (!ctx || !data) return;
    const uint8_t *bytes = (const uint8_t *)data;

    for (size_t i = 0; i < len; i++) {
        ctx->state ^= (uint64_t)bytes[i];
        ctx->state *= HIDEO_PRIME_64;
        ctx->state = rotl64(ctx->state, 13);
    }
    ctx->total_bytes += len;
}

uint64_t hideo_hash_final(hideo_hash_ctx_t *ctx) {
    if (!ctx) return 0;
    uint64_t h = ctx->state ^ ctx->total_bytes;

    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;

    return h;
}

uint64_t hideo_hash_bytes(const void *data, size_t len, uint64_t seed) {
    hideo_hash_ctx_t ctx;
    hideo_hash_init(&ctx, seed);
    hideo_hash_update(&ctx, data, len);
    return hideo_hash_final(&ctx);
}

void hideo_hash_to_hex(uint64_t digest, char out_buf[17]) {
    static const char hex_chars[] = "0123456789abcdef";
    for (int i = 15; i >= 0; i--) {
        out_buf[i] = hex_chars[digest & 0x0F];
        digest >>= 4;
    }
    out_buf[16] = '\0';
}
