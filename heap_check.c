#include <stdint.h>
#include <assert.h>
#include "heap_check.h"
#include "mymalloc.h"


void heap_check(void) {

    assert((uintptr_t)heap_head % ALIGNMENT == 0);

    block_t *current = heap_head;
    while (current) {
        assert((uintptr_t)current % ALIGNMENT == 0);

        assert(current->block_size % ALIGNMENT == 0);

        assert(current->block_size >= sizeof(block_t) + sizeof(boundary_tag));

        
        boundary_tag* bt = (boundary_tag*)((char*)current + current->block_size - sizeof(boundary_tag));
        assert(current->block_size == bt->block_size);

        if (current->next != NULL) 
            assert(current->next == (block_t*)((char*)current + current->block_size));

        current = current->next;
    }

}