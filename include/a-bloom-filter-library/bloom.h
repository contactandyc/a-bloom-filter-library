// SPDX-FileCopyrightText: 2026 Andy Curtis <contactandyc@gmail.com>
// SPDX-License-Identifier: Apache-2.0
//
// Maintainer: Andy Curtis <contactandyc@gmail.com>

#ifndef _bloom_H
#define _bloom_H

#include "a-memory-library/aml_pool.h"
#include "a-memory-library/aml_alloc.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

struct bloom_s;
typedef struct bloom_s bloom_t;

/**
 * Initializes a new Bloom filter using standard heap allocation.
 *
 * @param expected_elements The maximum number of items you expect to insert.
 * @param false_positive_rate The acceptable FP rate (e.g., 0.01 for 1%).
 */
static inline bloom_t *bloom_init(size_t expected_elements, double false_positive_rate);

/**
 * Initializes a new Bloom filter using a memory pool.
 * The filter and its bit array will be bound to the pool's lifecycle.
 */
static inline bloom_t *bloom_pool_init(aml_pool_t *pool, size_t expected_elements, double false_positive_rate);

/**
 * Destroys a Bloom filter.
 * If the filter was allocated via a pool, this is a no-op as the pool manages the memory.
 */
static inline void bloom_destroy(bloom_t *h);

/**
 * Adds raw byte data into the Bloom filter.
 */
static inline void bloom_add(bloom_t *h, const void *data, size_t len);

/**
 * Adds a null-terminated string into the Bloom filter.
 */
static inline void bloom_adds(bloom_t *h, const char *str);

/**
 * Checks if raw byte data is in the Bloom filter.
 * Returns true if possibly present, false if DEFINITELY NOT present.
 */
static inline bool bloom_check(const bloom_t *h, const void *data, size_t len);

/**
 * Checks if a null-terminated string is in the Bloom filter.
 */
static inline bool bloom_checks(const bloom_t *h, const char *str);

/**
 * Clears the Bloom filter, resetting all bits to 0.
 */
static inline void bloom_clear(bloom_t *h);

/**
 * Returns the raw byte size of the underlying bit array.
 * Highly useful for allocating space in an SSTable footer.
 */
static inline size_t bloom_byte_size(const bloom_t *h);

#include "a-bloom-filter-library/impl/bloom.h"

#ifdef __cplusplus
}
#endif

#endif /* _bloom_H */
