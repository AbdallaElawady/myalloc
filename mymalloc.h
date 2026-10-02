#include <stdlib.h>

#define BIT 1
#define KBYTES (1024 * BIT)
#define BSIZE_INCREASE_THRESHOLD 64

// coalesce the blocks into a single large block.

typedef struct Block {
    size_t block_size;
    size_t is_free;
    struct Block *next;
    char data[];
} block_t;

typedef struct {
    size_t block_size;
    size_t is_free;
} boundary_tag;


extern block_t *free_list;

void *myalloc(size_t);
void *allocate_block(block_t *);
void *init_alloc();
void *get_best_fit(size_t);
void *split_block(block_t *, size_t);
void myfree(void*);
void* merge_blocks(block_t*);
void assign_bt(block_t*, boundary_tag);
void print_list();

