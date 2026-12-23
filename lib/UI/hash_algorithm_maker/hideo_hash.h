#ifndef HIDEO_HASH_H
#define HIDEO_HASH_H

#include <stdint.h>
#include <stddef.h>

#define HIDEO_HASH_DIGEST_SIZE 8

typedef struct {
    uint64_t state;
    uint64_t total_bytes;
} hideo_hash_ctx_t;

void hideo_hash_init(hideo_hash_ctx_t *ctx, uint64_t seed);
void hideo_hash_update(hideo_hash_ctx_t *ctx, const void *data, size_t len);
uint64_t hideo_hash_final(hideo_hash_ctx_t *ctx);
uint64_t hideo_hash_bytes(const void *data, size_t len, uint64_t seed);
void hideo_hash_to_hex(uint64_t digest, char out_buf[17]);

#endif
