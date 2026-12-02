#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "mymalloc.h"
#include "heap_check.h"


block_t *heap_head = NULL;

void* initialize_heap(void) {
    heap_head = (block_t*)allocate_heap();
    if (heap_head == NULL) {
        return NULL;
    } 

    heap_head->block_size = INITIAL_HEAP_SIZE;
    heap_head->is_free = 1;
    heap_head->next = NULL;

    assign_bt(heap_head, (boundary_tag) { INITIAL_HEAP_SIZE });

    return heap_head;
}

size_t aligned_size(size_t size, size_t aligntment) {
    size_t mod = size % aligntment;
    if (mod == 0) {
        return size;
    }
    return size + (aligntment - mod);
}

void* allocate_heap(void) {
    void* heap = sbrk(INITIAL_HEAP_SIZE + ALIGNMENT - 1);

    if (heap == (void*)-1) {
        return NULL;
    }

    uintptr_t addr = (uintptr_t)heap;

    uintptr_t mod = addr  % ALIGNMENT;

    if (mod != 0) {
        addr += (ALIGNMENT - mod);
    }

    return (void*)addr;
}

void* myalloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (heap_head == NULL && initialize_heap() == NULL) {
        return NULL;
    }
    heap_check();
    
    size_t required_size = total_block_size(size);
    size_t aligned_required_size = aligned_size(required_size, ALIGNMENT);

    block_t* block = get_best_fit(aligned_required_size);
    if (block == NULL) {
        return NULL;
    }

    if (can_split(block, aligned_required_size)) {
        block = split_block(block, aligned_required_size);
        heap_check();
    }

    block->is_free = 0;
    assign_bt(block, (boundary_tag) { block->block_size });
    heap_check();

    return block->data;
}

bool can_split(block_t *block, size_t required_size) {
    if (block == NULL || block->block_size < required_size) {
        return false;
    }

    size_t remaining_size = block->block_size - required_size;
    return remaining_size >= MIN_FREE_BLOCK_SIZE;
}

size_t total_block_size(size_t size) {
    return sizeof(block_t) + size + sizeof(boundary_tag);
}

block_t* get_best_fit(size_t size) {
    if (size == 0) {
        return NULL;
    }

    block_t* res = NULL;
    block_t* current = heap_head;
    while (current) {
        if (current->is_free == 0 || current->block_size < size) {
            current = current->next;
            continue;
        }

        if (res == NULL || current->block_size < res->block_size) {
            res = current;
        } 

        current = current->next;
    }

    return res;
}

block_t* split_block(block_t *block, size_t required_size) {
    if (block == NULL || block->block_size < required_size) {
        return NULL;
    }

    block_t *first_block = block;

    size_t second_block_size = block->block_size - required_size;

    if (second_block_size < MIN_FREE_BLOCK_SIZE) {
        return NULL;
    }

    first_block->block_size = required_size;
    assign_bt(first_block, (boundary_tag){ required_size });

    block_t* second_block = (block_t*)((char*)first_block + first_block->block_size);
    *second_block = (block_t) { 
        .block_size = second_block_size,
        .is_free = 1,
        .next = first_block->next
    };
    assign_bt(second_block, (boundary_tag) { second_block_size });
    first_block->next = second_block;

    return first_block;
}

void assign_bt(block_t* block, boundary_tag bt) {
    boundary_tag *bt_ptr = (boundary_tag*)((char*)block + block->block_size - sizeof(boundary_tag));
    *bt_ptr = bt;
}

block_t* merge_blocks(block_t* block) {
    if (block == NULL) {
        return NULL;
    }

    block_t* prev = NULL;

    if (block != heap_head) {
        boundary_tag* prev_bt = (boundary_tag*)((char*)block - sizeof(boundary_tag));
        size_t prev_size = prev_bt->block_size;

        prev = (block_t*)((char*)block - prev_size);

        if (prev && prev->next == block && prev->is_free) {
            prev->next = block->next;
            prev->block_size += block->block_size;
            block = prev;
            assign_bt(block, (boundary_tag) { block->block_size });
        } 
    }

    block_t* next = block->next;
    if (next != NULL && next->is_free == 1) {
        block->next = next->next;
        block->block_size += next->block_size ;
        assign_bt(block, (boundary_tag){ block->block_size });
    }

    return block;    
}

void* mycalloc(size_t nmemb, size_t size) {


    if (nmemb == 0 || size == 0 || nmemb > SIZE_MAX / size) {
        return NULL;
    }

    size_t bytes = nmemb * size;

    void* res = myalloc(bytes);

    if (res == NULL) {
        return NULL;
    }

    memset(res, 0, bytes);
    heap_check();

    return res;
}

void myfree(void* ptr) {
    if (ptr == NULL) {
        return;
    }
    
    block_t *block = (block_t*)((char*)ptr - sizeof(block_t));
    block->is_free = 1;
    assign_bt(block, (boundary_tag) { block->block_size });

    merge_blocks(block);
    heap_check();
}

void print_list(void) {
    block_t *block = heap_head;

    while (block) {
        printf("block_size = %zu, isfree: %u\n", block->block_size, block->is_free);
        block = block->next;
    }
    printf("------------------------------------\n");
}