#include "string-chunk.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <string.h>

#define C_STRING_CHUNK_DEFAULT_BLOCK_SIZE 1024

typedef struct _CStringChunkBlock CStringChunkBlock;

struct _CStringChunkBlock
{
    CStringChunkBlock* next;
    char*              data;
    size_t             size;
    size_t             capacity;
};

struct _CStringChunk
{
    size_t             blockSize;
    CStringChunkBlock* first;
    CStringChunkBlock* last;
};

static CStringChunkBlock* c_string_chunk_block_new (size_t capacity)
{
    CStringChunkBlock* block;

    block = (CStringChunkBlock*)c_malloc (sizeof (*block));
    if (block == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    block->data = (char*)c_malloc (capacity);
    if (block->data == NULL) {
        c_free (block);
        errno = ENOMEM;
        return NULL;
    }
    block->next = NULL;
    block->size = 0;
    block->capacity = capacity;
    return block;
}

CStringChunk* c_string_chunk_new (size_t blockSize)
{
    CStringChunk* chunk;

    chunk = (CStringChunk*)c_calloc (1, sizeof (*chunk));
    if (chunk == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    chunk->blockSize = blockSize == 0 ? C_STRING_CHUNK_DEFAULT_BLOCK_SIZE : blockSize;
    return chunk;
}

void c_string_chunk_free (CStringChunk* chunk)
{
    CStringChunkBlock* block;
    CStringChunkBlock* next;

    if (chunk == NULL) {
        return;
    }
    for (block = chunk->first; block != NULL; block = next) {
        next = block->next;
        c_free (block->data);
        c_free (block);
    }
    c_free (chunk);
}

const char* c_string_chunk_insert_length (CStringChunk* chunk, const char* data, size_t size)
{
    CStringChunkBlock* block;
    size_t             required;
    size_t             capacity;
    char*              result;

    if (chunk == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (size, 1, &required) != 0) {
        return NULL;
    }
    block = chunk->last;
    if (block == NULL || required > block->capacity - block->size) {
        capacity = chunk->blockSize > required ? chunk->blockSize : required;
        block = c_string_chunk_block_new (capacity);
        if (block == NULL) {
            return NULL;
        }
        if (chunk->last == NULL) {
            chunk->first = block;
        } else {
            chunk->last->next = block;
        }
        chunk->last = block;
    }
    result = block->data + block->size;
    if (size != 0) {
        memcpy (result, data, size);
    }
    result[size] = '\0';
    block->size += required;
    return result;
}

const char* c_string_chunk_insert (CStringChunk* chunk, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_string_chunk_insert_length (chunk, text, strlen (text));
}
