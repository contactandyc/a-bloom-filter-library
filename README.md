# a-bloom-filter-library

A header-only C implementation of a Bloom filter.

A Bloom filter is a space-efficient probabilistic data structure used to test whether an element is a member of a set. False positive matches are possible, but false negatives are not; a query returns either "possibly in set" or "definitely not in set". Common use cases include caching, network routing, and reducing disk I/O in storage layers by checking for data existence before performing expensive reads.

## Implementation Details

* **Hashing:** Uses `XXH64` from the xxHash algorithm. It computes a single 64-bit hash per input and splits it into two 32-bit integers. These integers are used in a double-hashing scheme to generate the required $k$ hash indices, avoiding the need to perform multiple hash passes over the data.
* **Sizing:** The library calculates the required bit array size ($m$) and number of hash functions ($k$) internally based on the user-provided expected capacity ($n$) and target false-positive rate ($p$).
* **Memory Management:** Supports both standard heap allocation (`calloc`/`free`) and arena allocation via `aml_pool_t`.

## Dependencies

This library depends on the following repositories in this ecosystem:

* `a-memory-library` (Provides `aml_pool.h` and `aml_alloc.h`)
* `the-lz4-library` (Provides `xxhash.h`)

## Integration

If you are using CMake, link the library to your target:

```cmake
find_package(a_bloom_filter_library REQUIRED)
target_link_libraries(my_target PRIVATE a_bloom_filter_library::a_bloom_filter_library)

```

*Note: The implementation uses `<math.h>` to calculate the optimal filter dimensions. Depending on your compiler and platform (e.g., Linux), you may need to ensure your target links against the math library (`-lm`).*

## Usage

### Standard Allocation

Using standard heap allocation and manual lifecycle management:

```c
#include "a-bloom-filter-library/bloom.h"
#include <stdio.h>

int main(void) {
    // Initialize for 10,000 expected items with a 1% (0.01) false positive rate
    bloom_t *b = bloom_init(10000, 0.01);

    // Add string data
    bloom_adds(b, "apple");
    bloom_adds(b, "orange");

    // Check membership
    if (bloom_checks(b, "apple")) {
        printf("'apple' is possibly present.\n");
    }

    if (!bloom_checks(b, "banana")) {
        printf("'banana' is definitely not present.\n"); 
    }

    // Clean up
    bloom_destroy(b);
    return 0;
}

```

### Arena Allocation

Using `aml_pool_t` for request-scoped or block-scoped lifecycles:

```c
#include "a-bloom-filter-library/bloom.h"
#include "a-memory-library/aml_pool.h"

void process_data() {
    aml_pool_t *pool = aml_pool_init(8192);
    
    // The filter struct and its bit array are allocated within the pool
    bloom_t *b = bloom_pool_init(pool, 500, 0.05);

    bloom_adds(b, "session_token_123");

    // Memory is reclaimed when the pool is cleared or destroyed.
    // Calling bloom_destroy(b) is safe but acts as a no-op when pool-backed.
    aml_pool_destroy(pool);
}

```

## API Reference

### Initialization & Destruction

* `bloom_t *bloom_init(size_t expected_elements, double false_positive_rate);`
  Allocates and initializes a new Bloom filter using standard memory allocation.
* `bloom_t *bloom_pool_init(aml_pool_t *pool, size_t expected_elements, double false_positive_rate);`
  Allocates and initializes a new Bloom filter bound to the provided memory pool.
* `void bloom_destroy(bloom_t *h);`
  Frees the filter memory.

### Modifying the Filter

* `void bloom_add(bloom_t *h, const void *data, size_t len);`
  Hashes and adds a raw byte array to the filter.
* `void bloom_adds(bloom_t *h, const char *str);`
  Hashes and adds a null-terminated string to the filter.
* `void bloom_clear(bloom_t *h);`
  Resets all bits in the filter to `0`.

### Querying the Filter

* `bool bloom_check(const bloom_t *h, const void *data, size_t len);`
  Checks for the presence of a raw byte array. Returns `false` if definitely not present, `true` if possibly present.
* `bool bloom_checks(const bloom_t *h, const char *str);`
  Checks for the presence of a null-terminated string.

### Utilities

* `size_t bloom_byte_size(const bloom_t *h);`
  Returns the size in bytes of the underlying bit array. Useful when serializing the filter structure to disk or a network buffer.
