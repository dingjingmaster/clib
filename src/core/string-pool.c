#include "string-pool.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct CStringPoolBlock CStringPoolBlock;
typedef struct CStringPoolEntry CStringPoolEntry;

struct CStringPoolBlock
{
    CStringPoolBlock* next;
    size_t            capacity;
    size_t            used;
    char              data[1];
};

struct CStringPoolEntry
{
    const char* data;
    size_t      size;
    size_t      hash;
    bool        occupied;
};

struct _CStringPool
{
    CStringPoolBlock* blocks;
    CStringPoolEntry* entries;
    size_t            entryCount;
    size_t            entryCapacity;
    size_t            blockSize;
};

static size_t c_string_pool_hash (const char* data, size_t size)
{
    size_t index;
    size_t hash = (size_t)2166136261u;

    for (index = 0; index < size; ++index) {
        hash ^= (unsigned char)data[index];
        hash *= (size_t)16777619u;
    }
    return hash == 0 ? 1 : hash;
}

CStringPool* c_string_pool_new (size_t blockSize)
{
    CStringPool* pool = (CStringPool*)c_calloc (1, sizeof (*pool));

    if (pool == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    pool->blockSize = blockSize == 0 ? 4096 : blockSize;
    return pool;
}

void c_string_pool_clear (CStringPool* pool)
{
    CStringPoolBlock* block;

    if (pool == NULL) {
        errno = EINVAL;
        return;
    }
    block = pool->blocks;
    while (block != NULL) {
        CStringPoolBlock* next = block->next;
        c_free (block);
        block = next;
    }
    c_free (pool->entries);
    pool->blocks = NULL;
    pool->entries = NULL;
    pool->entryCount = 0;
    pool->entryCapacity = 0;
}

void c_string_pool_free (CStringPool* pool)
{
    if (pool == NULL) {
        return;
    }
    c_string_pool_clear (pool);
    c_free (pool);
}

static CStringPoolBlock* c_string_pool_block_new (size_t capacity)
{
    size_t            allocationSize;
    CStringPoolBlock* block;

    if (c_size_add_checked (offsetof (CStringPoolBlock, data), capacity, &allocationSize) != 0) {
        return NULL;
    }
    block = (CStringPoolBlock*)c_malloc (allocationSize);
    if (block == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    block->next = NULL;
    block->capacity = capacity;
    block->used = 0;
    return block;
}

const char* c_string_pool_insert_length (CStringPool* pool, const char* data, size_t size)
{
    size_t            required;
    CStringPoolBlock* block;
    char*             result;

    if (pool == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (size, 1, &required) != 0) {
        return NULL;
    }
    block = pool->blocks;
    if (block == NULL || block->capacity - block->used < required) {
        size_t capacity = required > pool->blockSize ? required : pool->blockSize;
        block = c_string_pool_block_new (capacity);
        if (block == NULL) {
            return NULL;
        }
        block->next = pool->blocks;
        pool->blocks = block;
    }
    result = block->data + block->used;
    if (size != 0) {
        memcpy (result, data, size);
    }
    result[size] = '\0';
    block->used += required;
    return result;
}

const char* c_string_pool_insert (CStringPool* pool, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_string_pool_insert_length (pool, text, strlen (text));
}

static size_t c_string_pool_find_slot (const CStringPoolEntry* entries, size_t capacity, const char* data, size_t size,
                                       size_t hash, bool* found)
{
    size_t index = hash & (capacity - 1);

    for (;;) {
        const CStringPoolEntry* entry = &entries[index];

        if (!entry->occupied) {
            *found = false;
            return index;
        }
        if (entry->hash == hash && entry->size == size && (size == 0 || memcmp (entry->data, data, size) == 0)) {
            *found = true;
            return index;
        }
        index = (index + 1) & (capacity - 1);
    }
}

static int c_string_pool_ensure_index (CStringPool* pool, size_t needed)
{
    size_t            capacity;
    CStringPoolEntry* entries;
    size_t            index;

    if (pool->entryCapacity != 0 && needed <= pool->entryCapacity / 2) {
        return 0;
    }
    capacity = pool->entryCapacity == 0 ? 16 : pool->entryCapacity;
    while (needed > capacity / 2) {
        if (c_size_multiply_checked (capacity, 2, &capacity) != 0) {
            return -1;
        }
    }
    entries = (CStringPoolEntry*)c_calloc_array (capacity, sizeof (*entries));
    if (entries == NULL) {
        errno = ENOMEM;
        return -1;
    }
    for (index = 0; index < pool->entryCapacity; ++index) {
        if (pool->entries[index].occupied) {
            bool   found;
            size_t slot = c_string_pool_find_slot (entries, capacity, pool->entries[index].data,
                                                   pool->entries[index].size, pool->entries[index].hash, &found);
            entries[slot] = pool->entries[index];
        }
    }
    c_free (pool->entries);
    pool->entries = entries;
    pool->entryCapacity = capacity;
    return 0;
}

const char* c_string_pool_intern_length (CStringPool* pool, const char* data, size_t size)
{
    size_t      hash;
    size_t      slot;
    size_t      needed;
    bool        found;
    const char* stored;

    if (pool == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    hash = c_string_pool_hash (data, size);
    if (pool->entryCapacity != 0) {
        slot = c_string_pool_find_slot (pool->entries, pool->entryCapacity, data, size, hash, &found);
        if (found) {
            return pool->entries[slot].data;
        }
    }
    if (c_size_add_checked (pool->entryCount, 1, &needed) != 0 || c_string_pool_ensure_index (pool, needed) != 0) {
        return NULL;
    }
    slot = c_string_pool_find_slot (pool->entries, pool->entryCapacity, data, size, hash, &found);
    stored = c_string_pool_insert_length (pool, data, size);
    if (stored == NULL) {
        return NULL;
    }
    pool->entries[slot].data = stored;
    pool->entries[slot].size = size;
    pool->entries[slot].hash = hash;
    pool->entries[slot].occupied = true;
    pool->entryCount = needed;
    return stored;
}

const char* c_string_pool_intern (CStringPool* pool, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_string_pool_intern_length (pool, text, strlen (text));
}
