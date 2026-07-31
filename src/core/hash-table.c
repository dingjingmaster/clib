#include "hash-table.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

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
    CHashFunc      hash;
    CEqualFunc     equal;
    CDestroyNotify keyDestroy;
    CDestroyNotify valueDestroy;
};

static size_t c_hash_table_normalize_hash (size_t hash)
{
    return hash < 2 ? hash + 2 : hash;
}

static size_t c_hash_table_probe (const CHashTable* table, const void* key, size_t hash, bool* found)
{
    size_t index;
    size_t firstTombstone = SIZE_MAX;
    size_t count;

    *found = false;
    if (table->capacity == 0) {
        return 0;
    }
    index = hash & (table->capacity - 1);
    for (count = 0; count < table->capacity; ++count) {
        const CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_EMPTY) {
            return firstTombstone == SIZE_MAX ? index : firstTombstone;
        }
        if (slot->state == C_HASH_SLOT_TOMBSTONE) {
            if (firstTombstone == SIZE_MAX) {
                firstTombstone = index;
            }
        } else if (slot->hash == hash && table->equal (slot->key, key)) {
            *found = true;
            return index;
        }
        index = (index + 1) & (table->capacity - 1);
    }
    return firstTombstone;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are an intentional entry tuple. */
static void c_hash_table_place (CHashSlot* slots, size_t capacity, size_t hash, void* key, void* value)
{
    size_t index = hash & (capacity - 1);

    while (slots[index].state == C_HASH_SLOT_OCCUPIED) {
        index = (index + 1) & (capacity - 1);
    }
    slots[index].hash = hash;
    slots[index].key = key;
    slots[index].value = value;
    slots[index].state = C_HASH_SLOT_OCCUPIED;
}

static int c_hash_table_rebuild (CHashTable* table, size_t capacity)
{
    CHashSlot* slots;
    size_t     index;

    slots = (CHashSlot*)c_calloc_array (capacity, sizeof (*slots));
    if (slots == NULL) {
        errno = ENOMEM;
        return -1;
    }
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* oldSlot = &table->slots[index];

        if (oldSlot->state == C_HASH_SLOT_OCCUPIED) {
            c_hash_table_place (slots, capacity, oldSlot->hash, oldSlot->key, oldSlot->value);
        }
    }
    c_free (table->slots);
    table->slots = slots;
    table->capacity = capacity;
    table->tombstones = 0;
    return 0;
}

static int c_hash_table_prepare_insert (CHashTable* table)
{
    size_t used;
    size_t capacity;

    if (table->capacity == 0) {
        return c_hash_table_rebuild (table, 8);
    }
    used = table->size + table->tombstones;
    if (used + 1 <= table->capacity - table->capacity / 3) {
        return 0;
    }
    capacity = table->capacity;
    if (table->size + 1 > table->capacity / 2) {
        if (table->capacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        capacity = table->capacity * 2;
    }
    return c_hash_table_rebuild (table, capacity);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are an intentional entry tuple. */
static int c_hash_table_set (CHashTable* table, void* key, void* value, bool replaceKey, bool* inserted)
{
    size_t     hash;
    size_t     index;
    bool       found;
    CHashSlot* slot;
    void*      destroyedKey = NULL;
    void*      destroyedValue = NULL;

    if (table == NULL) {
        errno = EINVAL;
        return -1;
    }
    hash = c_hash_table_normalize_hash (table->hash (key));
    index = c_hash_table_probe (table, key, hash, &found);
    if (!found) {
        if (c_hash_table_prepare_insert (table) != 0) {
            return -1;
        }
        index = c_hash_table_probe (table, key, hash, &found);
    }
    slot = &table->slots[index];
    if (found) {
        destroyedKey = replaceKey ? slot->key : key;
        destroyedValue = slot->value;
        if (replaceKey) {
            slot->key = key;
            slot->hash = hash;
        }
        slot->value = value;
    } else {
        if (slot->state == C_HASH_SLOT_TOMBSTONE) {
            --table->tombstones;
        }
        slot->hash = hash;
        slot->key = key;
        slot->value = value;
        slot->state = C_HASH_SLOT_OCCUPIED;
        ++table->size;
        ++table->version;
    }
    if (inserted != NULL) {
        *inserted = !found;
    }
    if (found && table->keyDestroy != NULL && destroyedKey != slot->key) {
        table->keyDestroy (destroyedKey);
    }
    if (found && table->valueDestroy != NULL && destroyedValue != slot->value) {
        table->valueDestroy (destroyedValue);
    }
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired ownership outputs. */
static bool c_hash_table_remove_internal (CHashTable* table, const void* lookupKey, bool destroy, void** key,
                                          void** value)
{
    size_t     hash;
    size_t     index;
    bool       found;
    CHashSlot* slot;
    void*      oldKey;
    void*      oldValue;

    if (table == NULL) {
        errno = EINVAL;
        return false;
    }
    hash = c_hash_table_normalize_hash (table->hash (lookupKey));
    index = c_hash_table_probe (table, lookupKey, hash, &found);
    if (!found) {
        return false;
    }
    slot = &table->slots[index];
    oldKey = slot->key;
    oldValue = slot->value;
    slot->state = C_HASH_SLOT_TOMBSTONE;
    slot->key = NULL;
    slot->value = NULL;
    --table->size;
    ++table->tombstones;
    ++table->version;
    if (destroy) {
        if (table->keyDestroy != NULL) {
            table->keyDestroy (oldKey);
        }
        if (table->valueDestroy != NULL) {
            table->valueDestroy (oldValue);
        }
    } else {
        if (key != NULL) {
            *key = oldKey;
        }
        if (value != NULL) {
            *value = oldValue;
        }
    }
    return true;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public key/value destructor order. */
CHashTable* c_hash_table_new (CHashFunc hash, CEqualFunc equal, CDestroyNotify keyDestroy, CDestroyNotify valueDestroy)
{
    CHashTable* table;

    if (hash == NULL || equal == NULL) {
        errno = EINVAL;
        return NULL;
    }
    table = (CHashTable*)c_calloc (1, sizeof (*table));
    if (table == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    table->hash = hash;
    table->equal = equal;
    table->keyDestroy = keyDestroy;
    table->valueDestroy = valueDestroy;
    return table;
}

void c_hash_table_free (CHashTable* table)
{
    if (table == NULL) {
        return;
    }
    c_hash_table_clear (table);
    c_free (table->slots);
    c_free (table);
}

size_t c_hash_table_size (const CHashTable* table)
{
    if (table == NULL) {
        errno = EINVAL;
        return 0;
    }
    return table->size;
}

bool c_hash_table_is_empty (const CHashTable* table)
{
    if (table == NULL) {
        errno = EINVAL;
        return false;
    }
    return table->size == 0;
}

void c_hash_table_clear (CHashTable* table)
{
    size_t index;

    if (table == NULL) {
        errno = EINVAL;
        return;
    }
    if (table->size == 0 && table->tombstones == 0) {
        return;
    }
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_TOMBSTONE) {
            slot->state = C_HASH_SLOT_EMPTY;
        } else if (slot->state == C_HASH_SLOT_OCCUPIED) {
            slot->state = C_HASH_SLOT_TOMBSTONE;
        }
    }
    table->size = 0;
    table->tombstones = 0;
    ++table->version;
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* slot = &table->slots[index];

        if (slot->state != C_HASH_SLOT_TOMBSTONE) {
            continue;
        }
        if (table->keyDestroy != NULL) {
            table->keyDestroy (slot->key);
        }
        if (table->valueDestroy != NULL) {
            table->valueDestroy (slot->value);
        }
    }
    memset (table->slots, 0, table->capacity * sizeof (*table->slots));
}

int c_hash_table_insert (CHashTable* table, void* key, void* value, bool* inserted)
{
    return c_hash_table_set (table, key, value, false, inserted);
}

int c_hash_table_replace (CHashTable* table, void* key, void* value, bool* inserted)
{
    return c_hash_table_set (table, key, value, true, inserted);
}

int c_hash_table_add (CHashTable* table, void* key, bool* inserted)
{
    if (table == NULL || table->valueDestroy != NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_hash_table_set (table, key, NULL, true, inserted);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired lookup outputs. */
bool c_hash_table_lookup (const CHashTable* table, const void* lookupKey, void** storedKey, void** value)
{
    size_t index;
    bool   found;

    if (table == NULL) {
        errno = EINVAL;
        return false;
    }
    index = c_hash_table_probe (table, lookupKey, c_hash_table_normalize_hash (table->hash (lookupKey)), &found);
    if (!found) {
        return false;
    }
    if (storedKey != NULL) {
        *storedKey = table->slots[index].key;
    }
    if (value != NULL) {
        *value = table->slots[index].value;
    }
    return true;
}

bool c_hash_table_contains (const CHashTable* table, const void* lookupKey)
{
    return c_hash_table_lookup (table, lookupKey, NULL, NULL);
}

bool c_hash_table_remove (CHashTable* table, const void* lookupKey)
{
    return c_hash_table_remove_internal (table, lookupKey, true, NULL, NULL);
}

bool c_hash_table_steal (CHashTable* table, const void* lookupKey, void** key, void** value)
{
    return c_hash_table_remove_internal (table, lookupKey, false, key, value);
}

void c_hash_table_remove_all (CHashTable* table)
{
    c_hash_table_clear (table);
}

void c_hash_table_steal_all (CHashTable* table)
{
    if (table == NULL) {
        errno = EINVAL;
        return;
    }
    if (table->size != 0 || table->tombstones != 0) {
        memset (table->slots, 0, table->capacity * sizeof (*table->slots));
        table->size = 0;
        table->tombstones = 0;
        ++table->version;
    }
}
