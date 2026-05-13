// SPDX-FileCopyrightText: 2026 Andy Curtis <contactandyc@gmail.com>
// SPDX-License-Identifier: Apache-2.0
//
// Maintainer: Andy Curtis <contactandyc@gmail.com>

#include "the-macro-library/macro_test.h"
#include "a-memory-library/aml_pool.h"

#include "a-bloom-filter-library/bloom.h"

#include <string.h>
#include <stdio.h>

MACRO_TEST(bloom_basic_add_and_check) {
    // Initialize a standard heap-allocated Bloom filter (100 items, 1% FP rate)
    bloom_t *b = bloom_init(100, 0.01);

    bloom_adds(b, "hello");
    bloom_adds(b, "world");
    bloom_adds(b, "database");

    // Positive checks (should definitely be true)
    MACRO_ASSERT_TRUE(bloom_checks(b, "hello"));
    MACRO_ASSERT_TRUE(bloom_checks(b, "world"));
    MACRO_ASSERT_TRUE(bloom_checks(b, "database"));

    // Negative checks (should be false)
    MACRO_ASSERT_FALSE(bloom_checks(b, "foo"));
    MACRO_ASSERT_FALSE(bloom_checks(b, "bar"));
    MACRO_ASSERT_FALSE(bloom_checks(b, "hello world"));

    bloom_destroy(b);
}

MACRO_TEST(bloom_pool_allocation) {
    aml_pool_t *p = aml_pool_init(4096);

    // Initialize using the arena allocator
    bloom_t *b = bloom_pool_init(p, 500, 0.05);

    const char *test_str = "pool_test_string";
    bloom_add(b, test_str, strlen(test_str));

    MACRO_ASSERT_TRUE(bloom_check(b, test_str, strlen(test_str)));
    MACRO_ASSERT_FALSE(bloom_checks(b, "not_in_pool"));

    // Destroying a pool-allocated bloom filter should be a safe no-op
    bloom_destroy(b);

    // Memory is actually reclaimed here
    aml_pool_destroy(p);
}

MACRO_TEST(bloom_clear_state) {
    bloom_t *b = bloom_init(100, 0.01);

    bloom_adds(b, "data");
    MACRO_ASSERT_TRUE(bloom_checks(b, "data"));

    // Wipe the bit array
    bloom_clear(b);

    // It should now register as definitively not present
    MACRO_ASSERT_FALSE(bloom_checks(b, "data"));

    bloom_destroy(b);
}

MACRO_TEST(bloom_byte_size_calc) {
    // A 1000 element filter at 1% FP rate should take around 1.2 KB
    bloom_t *b = bloom_init(1000, 0.01);

    size_t bytes = bloom_byte_size(b);
    MACRO_ASSERT_TRUE(bytes > 0);
    MACRO_ASSERT_TRUE(bytes < 2000); // Sanity check the math

    bloom_destroy(b);
}

MACRO_TEST(bloom_false_positive_rate_validation) {
    size_t target_elements = 10000;
    double target_fp_rate = 0.05; // 5% false positive rate

    bloom_t *b = bloom_init(target_elements, target_fp_rate);

    char buf[32];

    // 1. Fill the filter to its maximum expected capacity
    for (size_t i = 0; i < target_elements; i++) {
        snprintf(buf, sizeof(buf), "valid_key_%zu", i);
        bloom_adds(b, buf);
    }

    // 2. Query 10,000 completely different keys to test collisions
    size_t false_positives = 0;
    for (size_t i = 0; i < target_elements; i++) {
        snprintf(buf, sizeof(buf), "missing_key_%zu", i);
        if (bloom_checks(b, buf)) {
            false_positives++;
        }
    }

    // 3. Verify the FP rate holds up in reality.
    // We expect ~500 false positives (5%).
    // We assert that it's strictly less than 10% to prevent test flakiness while ensuring math integrity.
    MACRO_ASSERT_TRUE(false_positives < 1000);

    bloom_destroy(b);
}

/* --- runner --- */
int main(void) {
    macro_test_case tests[128];
    size_t test_count = 0;

    MACRO_ADD(tests, bloom_basic_add_and_check);
    MACRO_ADD(tests, bloom_pool_allocation);
    MACRO_ADD(tests, bloom_clear_state);
    MACRO_ADD(tests, bloom_byte_size_calc);
    MACRO_ADD(tests, bloom_false_positive_rate_validation);

    macro_run_all("bloom", tests, test_count);
    return 0;
}
