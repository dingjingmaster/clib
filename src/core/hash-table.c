#include "hash-table-private.h"

#include <clib/list.h>
#include <clib/memory.h>

#include <errno.h>
#include <string.h>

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
    c_hash_table_remove_slot_internal (table, slot, destroy, key, value);
    return true;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired ownership outputs. */
void c_hash_table_remove_slot_internal (CHashTable* table, CHashSlot* slot, bool destroy, void** key, void** value)
{
    void* oldKey = slot->key;
    void* oldValue = slot->value;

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
    table->refs = 1;
    return table;
}

static void c_hash_table_destroy (CHashTable* table)
{
    c_hash_table_clear (table);
    c_free (table->slots);
    c_free (table);
}

CHashTable* c_hash_table_ref (CHashTable* table)
{
    if (table == NULL) {
        errno = EINVAL;
        return NULL;
    }
    ++table->refs;
    return table;
}

void c_hash_table_unref (CHashTable* table)
{
    if (table == NULL)
        return;
    if (table->refs == 0)
        return;
    --table->refs;
    if (table->refs == 0)
        c_hash_table_destroy (table);
}

void c_hash_table_free (CHashTable* table)
{
    c_hash_table_unref (table);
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

bool c_hash_table_lookup_extended (const CHashTable* table, const void* lookupKey, void** storedKey, void** value)
{
    return c_hash_table_lookup (table, lookupKey, storedKey, value);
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

bool c_hash_table_steal_extended (CHashTable* table, const void* lookupKey, void** key, void** value)
{
    return c_hash_table_steal (table, lookupKey, key, value);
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

void c_hash_table_visit (CHashTable* table, CHashVisitFunc visit, void* userData)
{
    size_t index;

    if (table == NULL || visit == NULL) {
        errno = EINVAL;
        return;
    }
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED) {
            visit (slot->key, slot->value, userData);
        }
    }
}

void c_hash_table_foreach (CHashTable* table, CHashVisitFunc visit, void* userData)
{
    c_hash_table_visit (table, visit, userData);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired lookup outputs. */
bool c_hash_table_find (CHashTable* table, CHashPredicateFunc predicate, void* userData, void** key, void** value)
{
    size_t index;

    if (table == NULL || predicate == NULL) {
        errno = EINVAL;
        return false;
    }
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED && predicate (slot->key, slot->value, userData)) {
            if (key != NULL) {
                *key = slot->key;
            }
            if (value != NULL) {
                *value = slot->value;
            }
            return true;
        }
    }
    return false;
}

static size_t c_hash_table_filter (CHashTable* table, CHashPredicateFunc predicate, void* userData, bool destroy)
{
    size_t index;
    size_t removed = 0;

    if (table == NULL || predicate == NULL) {
        errno = EINVAL;
        return 0;
    }
    for (index = 0; index < table->capacity; ++index) {
        CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED && predicate (slot->key, slot->value, userData)) {
            c_hash_table_remove_slot_internal (table, slot, destroy, NULL, NULL);
            ++removed;
        }
    }
    return removed;
}

size_t c_hash_table_remove_if (CHashTable* table, CHashPredicateFunc predicate, void* userData)
{
    return c_hash_table_filter (table, predicate, userData, true);
}

size_t c_hash_table_foreach_remove (CHashTable* table, CHashPredicateFunc predicate, void* userData)
{
    return c_hash_table_remove_if (table, predicate, userData);
}

size_t c_hash_table_steal_if (CHashTable* table, CHashPredicateFunc predicate, void* userData)
{
    return c_hash_table_filter (table, predicate, userData, false);
}

size_t c_hash_table_foreach_steal (CHashTable* table, CHashPredicateFunc predicate, void* userData)
{
    return c_hash_table_steal_if (table, predicate, userData);
}

CList* c_hash_table_get_keys (const CHashTable* table)
{
    CList* list;
    size_t index;

    if (table == NULL) {
        errno = EINVAL;
        return NULL;
    }
    list = c_list_new (NULL);
    if (list == NULL)
        return NULL;
    for (index = 0; index < table->capacity; ++index) {
        const CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED && c_list_push_back (list, slot->key) != 0) {
            c_list_free (list);
            return NULL;
        }
    }
    return list;
}

CList* c_hash_table_get_values (const CHashTable* table)
{
    CList* list;
    size_t index;

    if (table == NULL) {
        errno = EINVAL;
        return NULL;
    }
    list = c_list_new (NULL);
    if (list == NULL)
        return NULL;
    for (index = 0; index < table->capacity; ++index) {
        const CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED && c_list_push_back (list, slot->value) != 0) {
            c_list_free (list);
            return NULL;
        }
    }
    return list;
}

void** c_hash_table_get_keys_as_array (const CHashTable* table, size_t* length)
{
    void** keys;
    size_t index;
    size_t count = 0;

    if (table == NULL || length == NULL) {
        errno = EINVAL;
        return NULL;
    }
    keys = c_malloc_array (table->size + 1, sizeof (*keys));
    if (keys == NULL)
        return NULL;
    for (index = 0; index < table->capacity; ++index) {
        const CHashSlot* slot = &table->slots[index];

        if (slot->state == C_HASH_SLOT_OCCUPIED)
            keys[count++] = slot->key;
    }
    keys[count] = NULL;
    *length = count;
    return keys;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key/value callbacks mirror the public entry tuple. */
CHashTable* c_hash_table_copy (const CHashTable* table, CCopyFunc keyCopy, CCopyFunc valueCopy, void* userData,
                               CDestroyNotify keyDestroy, CDestroyNotify valueDestroy)
{
    CHashTable* copy;
    size_t      index;

    if (table == NULL || (table->keyDestroy != NULL && keyCopy == NULL) ||
        (table->valueDestroy != NULL && valueCopy == NULL) || ((keyCopy == NULL) != (keyDestroy == NULL)) ||
        ((valueCopy == NULL) != (valueDestroy == NULL))) {
        errno = EINVAL;
        return NULL;
    }
    copy = c_hash_table_new (table->hash, table->equal, keyDestroy, valueDestroy);
    if (copy == NULL) {
        return NULL;
    }
    for (index = 0; index < table->capacity; ++index) {
        const CHashSlot* slot = &table->slots[index];
        void*            key = slot->key;
        void*            value = slot->value;

        if (slot->state != C_HASH_SLOT_OCCUPIED) {
            continue;
        }
        if (keyCopy != NULL && keyCopy (slot->key, &key, userData) != 0) {
            int savedErrno = errno;

            c_hash_table_free (copy);
            errno = savedErrno;
            return NULL;
        }
        if (valueCopy != NULL && valueCopy (slot->value, &value, userData) != 0) {
            int savedErrno = errno;

            if (keyCopy != NULL && keyDestroy != NULL) {
                keyDestroy (key);
            }
            c_hash_table_free (copy);
            errno = savedErrno;
            return NULL;
        }
        if (c_hash_table_insert (copy, key, value, NULL) != 0) {
            int savedErrno = errno;

            if (keyCopy != NULL && keyDestroy != NULL) {
                keyDestroy (key);
            }
            if (valueCopy != NULL && valueDestroy != NULL) {
                valueDestroy (value);
            }
            c_hash_table_free (copy);
            errno = savedErrno;
            return NULL;
        }
    }
    return copy;
}

size_t c_direct_hash (const void* value)
{
    return (size_t)(uintptr_t)value;
}

bool c_direct_equal (const void* left, const void* right)
{
    return left == right;
}
