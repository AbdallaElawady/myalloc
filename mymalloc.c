#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include "mymalloc.h"

// memory allocator need to track which bytes are currently allocated and which are availble for use.

block_t *flist_head = NULL;

void* init_alloc(void) {
    void* alloc_mem = sbrk(KBYTES);

    if (alloc_mem == (void*)-1) {
        return NULL;
    }

    return alloc_mem;
}

void* myalloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (flist_head == NULL) {
        flist_head = (block_t*)init_alloc();
        if (flist_head == NULL) {
            return NULL;
        } 

        // Init the first block info.
        flist_head->block_size = KBYTES;
        flist_head->is_free = 1;
        flist_head->next = NULL;

        boundary_tag* btag = (boundary_tag*) ((char*) flist_head + KBYTES - sizeof(boundary_tag));
        *btag = (boundary_tag){ KBYTES, 1 };
    }

    block_t* best_fit = get_best_fit(size);
    if (best_fit == NULL) {
        return NULL;
    }

    if (best_fit->block_size < size + BSIZE_INCREASE_THRESHOLD) {
        best_fit->is_free = 0;
        return best_fit;
        // return allocate_block(best_fit);
    }

    best_fit = split_block(best_fit, (size + BSIZE_INCREASE_THRESHOLD / 2));


    best_fit->is_free = 0;
    // allocate_block(best_fit);
    // printf("%zu\n", *(size_t*)myblock);
    // printf("%p\n", flist_head);

    // return myblock;
    return best_fit;
}

void* allocate_block(block_t* block) {
    if (block == NULL) {
        return NULL;
    }

    block_t *next = block->next;
    size_t last_block_size;

    block->is_free = 0;
    if (block == flist_head) {
        flist_head = flist_head->next;
        block->next = NULL;
        return block;
    }
    block->next = NULL;

    last_block_size = *(size_t*)((char*)block - sizeof(boundary_tag));
    block_t *last_block = (block_t*)((char*)block - last_block_size);
    last_block->next = next;

    return block;
}

void* get_best_fit(size_t size) {
    if (size == 0) {
        return NULL;
    }

    block_t* res = NULL;
    block_t* flist_cpy = flist_head;
    while (flist_cpy) {
        size_t block_size = flist_cpy->block_size;
        if (flist_cpy->is_free == 0 || flist_cpy->block_size < size) {
            flist_cpy = flist_cpy->next;
            continue;
        }

        if (res == NULL || flist_cpy->block_size < res->block_size) {
            res = flist_cpy;
        } 

        flist_cpy = flist_cpy->next;
    }

    return res;
}

void* split_block(block_t *block, size_t size) {
    if (block == NULL) {
        return NULL;
    }

    block_t *first_block = block;

    // the new boundary tag location
    size_t first_block_size = sizeof(block_t) + size + sizeof(boundary_tag);
    size_t second_block_size = block->block_size - first_block_size;

    // construct the first block
    first_block->block_size = first_block_size;
    block = (block_t*)((char*)block + sizeof(block_t) + size);
    *(boundary_tag*) block = (boundary_tag){ first_block_size, 1 };

    // construct second block, make frist one point to second.
    block_t* second_block = (block_t*)((char*)block + sizeof(boundary_tag));
    *second_block = (block_t) { 
        .block_size = second_block_size,
        .is_free = 1,
        .next = first_block->next
    };
    first_block->next = second_block;

    return first_block;
}

void assign_bt(block_t* block, boundary_tag bt) {
    boundary_tag *bt_ptr = (boundary_tag*)((char*)block + block->block_size - sizeof(boundary_tag));
    *bt_ptr = bt;
}

void* merge_blocks(block_t* block) {
    if (block == NULL) {
        return NULL;
    }


    block_t* next = (block_t*)((char*)block + block->block_size);
    block_t* prev = NULL;

    if (block != flist_head) {
        boundary_tag* prev_bt = (boundary_tag*)((char*)block - sizeof(boundary_tag));
        size_t prev_size = prev_bt->block_size;
        size_t new_size;
        prev = (block_t*)((char*)block - prev_size);

        new_size = prev_size + block->block_size;
        if (prev->is_free) {
            prev->next = block->next;
            prev->block_size = new_size;
            assign_bt(block, (boundary_tag) { new_size, 1 });
        }
    }

    if (prev != NULL) {
        block = prev;
    }

    if (next != NULL && next->is_free == 1) {
        size_t new_size = block->block_size + next->block_size;
        block->next = next->next;
        block->block_size = new_size;
        assign_bt(next, (boundary_tag){ new_size, 1 });
    }

    return (prev != NULL) ? prev : block;
}

void myfree(void* ptr) {
    block_t *to_free_blcok = (block_t*)ptr;
    to_free_blcok->is_free = 1;

    merge_blocks(to_free_blcok);
}

void print_list() {
    block_t *block = flist_head;

    while (block) {
        printf("block_size = %zu, isfree: %zu\n", block->block_size, block->is_free);
        block = block->next;
    }
    printf("------------------------------------\n");
}