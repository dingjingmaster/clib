#ifndef CLIB_HASH_TABLE_PRIVATE_H
#define CLIB_HASH_TABLE_PRIVATE_H

#include "hash-table.h"

#include <stdint.h>

enum
{
    C_HASH_SLOT_EMPTY = 0,
    C_HASH_SLOT_OCCUPIED = 1,
    C_HASH_SLOT_TOMBSTONE = 2
};

typedef struct CHashSlot
{
    size_t  hash;
    void*   key;
    void*   value;
    uint8_t state;
} CHashSlot;

struct _CHashTable
{
    CHashSlot*     slots;
    size_t         capacity;
    size_t         size;
    size_t         tombstones;
    size_t         version;
    size_t         refs;
    CHashFunc      hash;
    CEqualFunc     equal;
    CDestroyNotify keyDestroy;
    CDestroyNotify valueDestroy;
};

void c_hash_table_remove_slot_internal (CHashTable* table, CHashSlot* slot, bool destroy, void** key, void** value);

#endif
