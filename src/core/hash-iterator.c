#include "hash-iterator.h"

#include "hash-table-private.h"

#include <clib/memory.h>

#include <errno.h>

struct _CHashIterator
{
    CHashTable* table;
    size_t      position;
    size_t      version;
    bool        current;
};

static int c_hash_iterator_validate (const CHashIterator* iterator, bool requireCurrent)
{
    if (iterator == NULL || iterator->table == NULL || iterator->version != iterator->table->version ||
        (requireCurrent && !iterator->current)) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

CHashIterator* c_hash_iterator_new (CHashTable* table)
{
    CHashIterator* iterator;

    if (table == NULL) {
        errno = EINVAL;
        return NULL;
    }
    iterator = (CHashIterator*)c_calloc (1, sizeof (*iterator));
    if (iterator == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    iterator->table = table;
    iterator->version = table->version;
    return iterator;
}

void c_hash_iterator_free (CHashIterator* iterator)
{
    c_free (iterator);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired iteration outputs. */
int c_hash_iterator_next (CHashIterator* iterator, void** key, void** value, bool* hasEntry)
{
    if (hasEntry == NULL || c_hash_iterator_validate (iterator, false) != 0) {
        errno = EINVAL;
        return -1;
    }
    iterator->current = false;
    while (iterator->position < iterator->table->capacity) {
        CHashSlot* slot = &iterator->table->slots[iterator->position++];

        if (slot->state == C_HASH_SLOT_OCCUPIED) {
            if (key != NULL) {
                *key = slot->key;
            }
            if (value != NULL) {
                *value = slot->value;
            }
            iterator->current = true;
            *hasEntry = true;
            return 0;
        }
    }
    *hasEntry = false;
    return 0;
}

static int c_hash_iterator_remove_internal (CHashIterator* iterator, bool destroy, void** key, void** value)
{
    CHashSlot* slot;

    if (c_hash_iterator_validate (iterator, true) != 0) {
        return -1;
    }
    slot = &iterator->table->slots[iterator->position - 1];
    c_hash_table_remove_slot_internal (iterator->table, slot, destroy, key, value);
    iterator->version = iterator->table->version;
    iterator->current = false;
    return 0;
}

int c_hash_iterator_remove (CHashIterator* iterator)
{
    return c_hash_iterator_remove_internal (iterator, true, NULL, NULL);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired ownership outputs. */
int c_hash_iterator_steal (CHashIterator* iterator, void** key, void** value)
{
    return c_hash_iterator_remove_internal (iterator, false, key, value);
}

int c_hash_iterator_replace (CHashIterator* iterator, void* value)
{
    CHashSlot* slot;
    void*      oldValue;

    if (c_hash_iterator_validate (iterator, true) != 0) {
        return -1;
    }
    slot = &iterator->table->slots[iterator->position - 1];
    oldValue = slot->value;
    slot->value = value;
    if (iterator->table->valueDestroy != NULL && oldValue != value) {
        iterator->table->valueDestroy (oldValue);
    }
    return 0;
}
