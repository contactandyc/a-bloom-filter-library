// SPDX-FileCopyrightText: 2026 Andy Curtis <contactandyc@gmail.com>
// SPDX-License-Identifier: Apache-2.0
//
// Maintainer: Andy Curtis <contactandyc@gmail.com>

#ifndef _bloom_impl_H
#define _bloom_impl_H

#include "the-lz4-library/xxhash.h"
#include <math.h>


#ifdef __cplusplus
extern "C" {
#endif

struct bloom_s {
    uint8_t *bits;
    size_t num_bits;
    size_t num_hashes;
    aml_pool_t *pool;
};

static inline void _bloom_calculate_params(size_t expected_elements, double fp_rate, size_t *out_bits, size_t *out_hashes) {
    if (fp_rate <= 0.0) fp_rate = 0.01;
    if (fp_rate >= 1.0) fp_rate = 0.99;
    if (expected_elements == 0) expected_elements = 1;

    // m = ceil((n * log(p)) / log(1 / pow(2, log(2))));
    double m = ceil((expected_elements * log(fp_rate)) / log(1.0 / (pow(2.0, log(2.0)))));
    // k = round((m / n) * log(2));
    double k = round((m / expected_elements) * log(2.0));

    *out_bits = (size_t)m;
    *out_hashes = (size_t)k;
}

static inline bloom_t *_bloom_init_core(aml_pool_t *pool, size_t expected_elements, double false_positive_rate) {
    size_t num_bits, num_hashes;
    _bloom_calculate_params(expected_elements, false_positive_rate, &num_bits, &num_hashes);

    size_t num_bytes = (num_bits + 7) / 8;

    bloom_t *h;
    if (pool) {
        h = (bloom_t *)aml_pool_zalloc(pool, sizeof(bloom_t));
        h->bits = (uint8_t *)aml_pool_zalloc(pool, num_bytes);
    } else {
        h = (bloom_t *)aml_zalloc(sizeof(bloom_t));
        h->bits = (uint8_t *)aml_zalloc(num_bytes);
    }

    h->num_bits = num_bits;
    h->num_hashes = num_hashes;
    h->pool = pool;

    return h;
}

static inline bloom_t *bloom_init(size_t expected_elements, double false_positive_rate) {
    return _bloom_init_core(NULL, expected_elements, false_positive_rate);
}

static inline bloom_t *bloom_pool_init(aml_pool_t *pool, size_t expected_elements, double false_positive_rate) {
    return _bloom_init_core(pool, expected_elements, false_positive_rate);
}

static inline void bloom_destroy(bloom_t *h) {
    if (h && !h->pool) {
        aml_free(h->bits);
        aml_free(h);
    }
}

static inline void bloom_add(bloom_t *h, const void *data, size_t len) {
    // Single 64-bit hash pass
    uint64_t hash = XXH64(data, len, 0);

    // Split into two 32-bit hashes for double-hashing
    uint32_t h1 = (uint32_t)hash;
    uint32_t h2 = (uint32_t)(hash >> 32);

    for (size_t i = 0; i < h->num_hashes; i++) {
        uint64_t bit_idx = (h1 + i * h2) % h->num_bits;
        h->bits[bit_idx / 8] |= (1 << (bit_idx % 8));
    }
}

static inline void bloom_adds(bloom_t *h, const char *str) {
    bloom_add(h, str, strlen(str));
}

static inline bool bloom_check(const bloom_t *h, const void *data, size_t len) {
    uint64_t hash = XXH64(data, len, 0);

    uint32_t h1 = (uint32_t)hash;
    uint32_t h2 = (uint32_t)(hash >> 32);

    for (size_t i = 0; i < h->num_hashes; i++) {
        uint64_t bit_idx = (h1 + i * h2) % h->num_bits;
        if ((h->bits[bit_idx / 8] & (1 << (bit_idx % 8))) == 0) {
            return false; // DEFINITELY NOT present
        }
    }
    return true; // POSSIBLY present
}

static inline bool bloom_checks(const bloom_t *h, const char *str) {
    return bloom_check(h, str, strlen(str));
}

static inline void bloom_clear(bloom_t *h) {
    size_t num_bytes = (h->num_bits + 7) / 8;
    memset(h->bits, 0, num_bytes);
}

static inline size_t bloom_byte_size(const bloom_t *h) {
    return (h->num_bits + 7) / 8;
}

#ifdef __cplusplus
}
#endif

#endif /* _bloom_impl_H */
