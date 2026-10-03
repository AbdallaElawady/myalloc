#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include "mymalloc.h"


block_t *heap_head = NULL;

void* initialize_heap(void) {
    heap_head = (block_t*)allocate_heap();
    if (heap_head == NULL) {
        return NULL;
    } 

    heap_head->block_size = INITIAL_HEAP_SIZE;
    heap_head->is_free = 1;
    heap_head->next = NULL;

    boundary_tag* btag = (boundary_tag*) ((char*) heap_head + INITIAL_HEAP_SIZE - sizeof(boundary_tag));
    *btag = (boundary_tag){ INITIAL_HEAP_SIZE, 1 };

    return heap_head;
}

void* allocate_heap(void) {
    void* heap = sbrk(INITIAL_HEAP_SIZE);

    if (heap == (void*)-1) {
        return NULL;
    }

    return heap;
}

void* myalloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (heap_head == NULL && initialize_heap() == NULL) {
        return NULL;
    }

    block_t* block = get_best_fit(size);
    if (block == NULL) {
        return NULL;
    }

    if (can_split(block, size)) {
        block = split_block(block, size);
    }

    block->is_free = 0;

    return block->data;
}

bool can_split(block_t *block, size_t required_size) {
    size_t required_block_size = sizeof(block_t) + required_size + sizeof(boundary_tag);    
    size_t remaining_size = block->block_size - required_block_size;
    return remaining_size >= MIN_BLOCK_SIZE;
}

block_t* get_best_fit(size_t size) {
    if (size == 0) {
        return NULL;
    }

    block_t* res = NULL;
    block_t* current = heap_head;
    while (current) {
        size_t actual_size = payload_size(current);
        if (current->is_free == 0 || actual_size < size) {
            current = current->next;
            continue;
        }

        if (res == NULL || actual_size < payload_size(res)) {
            res = current;
        } 

        current = current->next;
    }

    return res;
}

block_t* split_block(block_t *block, size_t size) {
    if (block == NULL || payload_size(block) < size) {
        return NULL;
    }

    block_t *first_block = block;

    size_t first_block_size = sizeof(block_t) + size + sizeof(boundary_tag);
    size_t second_block_size = block->block_size - first_block_size;

    if (second_block_size < MIN_BLOCK_SIZE) {
        return NULL;
    }

    first_block->block_size = first_block_size;
    assign_bt(first_block, (boundary_tag){ first_block_size, 1 });

    block_t* second_block = (block_t*)((char*)first_block + first_block->block_size);
    *second_block = (block_t) { 
        .block_size = second_block_size,
        .is_free = 1,
        .next = first_block->next
    };
    assign_bt(second_block, (boundary_tag) { second_block_size, 1 });
    first_block->next = second_block;

    return first_block;
}

size_t payload_size(block_t * block) {
    return block->block_size - sizeof(block_t) - sizeof(boundary_tag);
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
            assign_bt(block, (boundary_tag) { block->block_size, 1 });
        } 
    }

    block_t* next = block->next;
    if (next != NULL && next->is_free == 1) {
        block->next = next->next;
        block->block_size += next->block_size ;
        assign_bt(block, (boundary_tag){ block->block_size, 1 });
    }

    return block;    
}

void myfree(void* ptr) {
    if (ptr == NULL) {
        return;
    }
    
    block_t *block = (block_t*)((char*)ptr - sizeof(block_t));
    block->is_free = 1;

    merge_blocks(block);
}

void print_list(void) {
    block_t *block = heap_head;

    while (block) {
        printf("block_size = %zu, isfree: %u\n", block->block_size, block->is_free);
        block = block->next;
    }
    printf("------------------------------------\n");
}