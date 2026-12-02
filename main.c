#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "mymalloc.h"

int main(void)
{
    printf("========== TEST 1: BASIC ALLOCATION ==========\n");
    int *a = myalloc(sizeof(int));
    heap_check();

    assert(a != NULL);

    *a = 42;

    printf("a address : %p\n", (void *)a);

    assert(*a == 42);

    print_list();

    printf("\n========== TEST 2: MULTIPLE ALLOCATIONS ==========\n");

    int *b = myalloc(sizeof(int));
    int *c = myalloc(sizeof(int));

    assert(b != NULL);
    assert(c != NULL);

    *b = 100;
    *c = 200;

    printf("b address : %p, value = %d\n", (void *)b, *b);
    printf("c address : %p, value = %d\n", (void *)c, *c);

    print_list();

    printf("\n========== TEST 3: FREE ONE BLOCK ==========\n");

    myfree(b);

    print_list();

    printf("\n========== TEST 4: FREE ADJACENT BLOCKS ==========\n");

    myfree(a);
    myfree(c);

    print_list();

    printf("\n========== TEST 5: FREE(NULL) ==========\n");

    myfree(NULL);

    printf("free(NULL) completed successfully.\n");

    printf("\n========== TEST 6: BEST FIT ==========\n");

    void *x = myalloc(50);
    void *y = myalloc(100);
    void *z = myalloc(150);

    assert(x != NULL);
    assert(y != NULL);
    assert(z != NULL);

    printf("\nAfter allocating x, y, z:\n");
    print_list();

    myfree(x);
    myfree(z);

    printf("\nAfter freeing x and z:\n");
    print_list();

    // /*
    //  * 40 should fit in x's block.
    //  * A correct best-fit implementation should reuse
    //  * the smaller suitable free block.
    //  */
    void *w = myalloc(40);

    assert(w != NULL);

    printf("\nw address = %p\n", w);

    print_list();

    printf("\n========== TEST 7: WRITE TO ALLOCATED MEMORY ==========\n");

    int *numbers = myalloc(5 * sizeof(int));

    assert(numbers != NULL);

    for (int i = 0; i < 5; i++) {
        numbers[i] = i * 10;
    }

    for (int i = 0; i < 5; i++) {
        printf("numbers[%d] = %d\n", i, numbers[i]);
    }

    for (int i = 0; i < 5; i++) {
        assert(numbers[i] == i * 10);
    }

    printf("\n========== CLEANUP ==========\n");

    myfree(w);
    myfree(y);
    myfree(numbers);

    print_list();

    printf("\n========== ALL TESTS PASSED ==========\n");

    int *arr = (int*)mycalloc(5, sizeof(int));
    print_list();
    for (int i = 0; i < 5; i++) {
        printf("arr[%d]: %d\n", i, arr[i]);
    }

    return 0;
}