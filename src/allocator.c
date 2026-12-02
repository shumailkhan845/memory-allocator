
#define _DEFAULT_SOURCE

#include "allocator.h"

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <stdio.h>

typedef union block block_t;

union block
{
    struct
    {
        size_t size;
        int free;
        block_t* next;
    } meta;

    max_align_t alignment;
};

#define ALIGNMENT _Alignof(max_align_t)

static block_t* head = NULL;
static block_t* tail = NULL;

/* Round allocation size up to the required alignment. */
static size_t align_size(size_t size)
{
    size_t remainder = size % ALIGNMENT;

    if (remainder == 0)
        return size;

    return size + (ALIGNMENT - remainder);
}

/* Split a large free block into two blocks. */
static void split_block(block_t* block, size_t requested_size)
{
    if (block->meta.size - requested_size <
        sizeof(block_t) + ALIGNMENT)
    {
        return;
    }

    /* Calculate the address of the new header. */
    block_t* new_block =
        (block_t*)((char*)(block + 1) + requested_size);

    /* Initialize the remaining free block. */
    new_block->meta.size =
        block->meta.size - requested_size - sizeof(block_t);

    new_block->meta.free = 1;
    new_block->meta.next = block->meta.next;

    /* Update the original block. */
    block->meta.size = requested_size;
    block->meta.next = new_block;

    /* Update tail if necessary. */
    if (tail == block)
    {
        tail = new_block;
    }
}

/* Merge physically adjacent free blocks. */
static void coalesce_blocks(void)
{
    block_t* current = head;

    while (current != NULL && current->meta.next != NULL)
    {
        block_t* next = current->meta.next;

        /* Check whether both blocks are free and adjacent. */
        void* current_end =
            (char*)(current + 1) + current->meta.size;
        
        if (current->meta.free &&
            next->meta.free &&
            current_end == (void*)next)
        {
            /* Merge the next block into the current block. */
            current->meta.size +=
                sizeof(block_t) + next->meta.size;

            current->meta.next = next->meta.next;

            if (tail == next)
            {
                tail = current;
            }

            /* Check again in case another free block follows. */
        }
        else
        {
            current = current->meta.next;
        }
    }
}

/* Allocate memory using first-fit. */
void* my_malloc(size_t size)
{
    if (size == 0)
        return NULL;

    /* Prevent overflow during alignment. */
    if (size > SIZE_MAX - (ALIGNMENT - 1))
        return NULL;

    size_t aligned_size = align_size(size);

    /* Search existing blocks. */
    block_t* current = head;

    while (current != NULL)
    {
        if (current->meta.free &&
            current->meta.size >= aligned_size)
        {
            /* Split if enough space is available. */
            split_block(current, aligned_size);

            current->meta.free = 0;

            return (void*)(current + 1);
        }

        current = current->meta.next;
    }

    /* Prevent overflow during total-size calculation. */
    if (aligned_size >
        SIZE_MAX - sizeof(block_t) - (ALIGNMENT - 1))
    {
        return NULL;
    }

    /* Find an aligned starting address. */
    void* program_break = sbrk(0);

    if (program_break == (void*)-1)
        return NULL;

    uintptr_t address = (uintptr_t)program_break;

    size_t remainder = address % ALIGNMENT;

    size_t padding = 0;

    if (remainder != 0)
    {
        padding = ALIGNMENT - remainder;
    }

    size_t total_size =
        padding + sizeof(block_t) + aligned_size;

    /* Request memory from the operating system. */
    void* allocation = sbrk(total_size);

    if (allocation == (void*)-1)
        return NULL;

    block_t* block =
        (block_t*)((char*)allocation + padding);

    block->meta.size = aligned_size;
    block->meta.free = 0;
    block->meta.next = NULL;

    /* Add the new block to our linked list. */
    if (head == NULL)
    {
        head = block;
        tail = block;
    }
    else
    {
        tail->meta.next = block;
        tail = block;
    }

    return (void*)(block + 1);
}

/* Release a block and merge adjacent free blocks. */
void my_free(void* ptr)
{
    if (ptr == NULL)
        return;

    block_t* block = (block_t*)ptr - 1;

    block->meta.free = 1;

    coalesce_blocks();
}
