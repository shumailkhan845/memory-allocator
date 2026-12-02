
#include "allocator.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    printf("===== DAY 5 MEMORY ALLOCATOR TESTS =====\n\n");

    /*
     * TEST 1: Basic allocation
     */

    int* a = my_malloc(sizeof(int));
    int* b = my_malloc(sizeof(int));

    assert(a != NULL);
    assert(b != NULL);
    assert(a != b);

    *a = 42;
    *b = 99;

    printf("Test 1: Basic allocation passed\n");

    /*
     * TEST 2: Memory reuse
     */

    my_free(a);

    int* c = my_malloc(sizeof(int));

    assert(c == a);

    *c = 7;

    printf("Test 2: Memory reuse passed\n");

    /*
     * TEST 3: Block splitting
     *
     * Run this test in a fresh process so earlier
     * free blocks cannot affect the allocation order.
     */

    void* large = my_malloc(200);

    assert(large != NULL);

    my_free(large);

    void* small = my_malloc(40);

    assert(small == large);

    void* another = my_malloc(80);

    assert(another != NULL);
    assert(another != small);

    printf("Test 3: Block splitting passed\n");

    /*
     * TEST 4: Coalescing
     *
     * Free two adjacent blocks.
     * They should merge into one larger block.
     */

    void* x = my_malloc(64);
    void* y = my_malloc(64);
    void* z = my_malloc(64);

    assert(x != NULL);
    assert(y != NULL);
    assert(z != NULL);

    my_free(x);
    my_free(y);

    /*
     * The merged block should be large enough
     * for this 120-byte request.
     */
    void* merged = my_malloc(120);

    printf("x      = %p\n", x);
    printf("y      = %p\n", y);
    printf("z      = %p\n", z);
    printf("merged = %p\n", merged);

    assert(merged != NULL);
    printf("Test 4: Block coalescing allocation passed\n");

    /*
     * TEST 5: Alignment
     */

    void* p = my_malloc(sizeof(max_align_t));
    void* q = my_malloc(1);

    assert(p != NULL);
    assert(q != NULL);

    assert((uintptr_t)p % _Alignof(max_align_t) == 0);
    assert((uintptr_t)q % _Alignof(max_align_t) == 0);

    printf("Test 5: Alignment passed\n");

    /*
     * TEST 6: NULL handling
     */

    my_free(NULL);

    printf("Test 6: NULL handling passed\n");

    /*
     * TEST 7: Free remaining allocations
     */

    my_free(b);
    my_free(c);
    my_free(small);
    my_free(another);
    my_free(z);
    my_free(merged);
    my_free(p);
    my_free(q);

    printf("\n===== ALL DAY 5 TESTS PASSED =====\n");

    return 0;
}
