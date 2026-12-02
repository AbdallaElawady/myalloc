#ifndef MYALLOC_H
#define MYALLOC_H

#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>


#define INITIAL_HEAP_SIZE 4096
#define MIN_PAYLOAD_SIZE 16
#define MIN_FREE_BLOCK_SIZE sizeof(block_t) + MIN_PAYLOAD_SIZE + sizeof(boundary_tag)
#define ALIGNMENT _Alignof(max_align_t)

typedef struct Block {
    size_t block_size;
    bool is_free;
    struct Block *next;

    _Alignas(ALIGNMENT) char data[];
} block_t;

typedef struct {
    size_t block_size;
} boundary_tag;


extern block_t *heap_head;

void* initialize_heap(void);
void *allocate_heap(void);
void *myalloc(size_t);
void myfree(void*);
block_t *get_best_fit(size_t);
block_t *split_block(block_t *, size_t);
block_t* merge_blocks(block_t*);
size_t payload_size(block_t*);
size_t aligned_size(size_t, size_t);
size_t total_block_size(size_t);
bool can_split(block_t*, size_t);
void assign_bt(block_t*, boundary_tag);
void print_list(void);
void heap_check(void);
void* mycalloc(size_t nmemb, size_t size);

#endif