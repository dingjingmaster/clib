#include <clib/hash-table.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

typedef struct _TestItem
{
    int key;
    int serial;
} TestItem;

static size_t gsKeyDestroyCount;
static size_t gsValueDestroyCount;
static size_t gsVisitCount;
static size_t gsCopyCount;
static size_t gsCopyFailAt = SIZE_MAX;

static TestItem* item_new (int key, int serial)
{
    TestItem* item = (TestItem*)malloc (sizeof (*item));

    if (item != NULL) {
        item->key = key;
        item->serial = serial;
    }
    return item;
}

static size_t collision_hash (const void* value)
{
    (void)value;
    return 1;
}

static bool item_equal (const void* left, const void* right)
{
    return ((const TestItem*)left)->key == ((const TestItem*)right)->key;
}

static void key_destroy (void* value)
{
    ++gsKeyDestroyCount;
    free (value);
}

static void value_destroy (void* value)
{
    ++gsValueDestroyCount;
    free (value);
}

static size_t nullable_hash (const void* value)
{
    return value == NULL ? 0 : (size_t)*(const int*)value;
}

static bool nullable_equal (const void* left, const void* right)
{
    if (left == NULL || right == NULL) {
        return left == right;
    }
    return *(const int*)left == *(const int*)right;
}

static void visit_entry (void* key, void* value, void* userData)
{
    int* sum = (int*)userData;

    ++gsVisitCount;
    *sum += ((TestItem*)key)->key + ((TestItem*)value)->key;
}

static bool match_even_key (const void* key, const void* value, void* userData)
{
    (void)value;
    (void)userData;
    return ((const TestItem*)key)->key % 2 == 0;
}

static bool match_key (const void* key, const void* value, void* userData)
{
    (void)value;
    return ((const TestItem*)key)->key == *(const int*)userData;
}

static bool take_entry (const void* key, const void* value, void* userData)
{
    size_t* count = (size_t*)userData;

    ++*count;
    free ((void*)key);
    free ((void*)value);
    return true;
}

static int copy_item (const void* source, void** result, void* userData)
{
    const TestItem* item = (const TestItem*)source;

    (void)userData;
    if (gsCopyCount++ == gsCopyFailAt) {
        errno = EIO;
        return -1;
    }
    *result = item_new (item->key, item->serial);
    if (*result == NULL) {
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

static int test_null_entry (void)
{
    CHashTable* table = c_hash_table_new (nullable_hash, nullable_equal, NULL, NULL);
    void*       storedKey = (void*)(uintptr_t)1;
    void*       value = (void*)(uintptr_t)2;
    bool        inserted = false;
    int         missing = 7;

    CHECK (table != NULL);
    CHECK (c_hash_table_is_empty (table));
    CHECK (c_hash_table_insert (table, NULL, NULL, &inserted) == 0);
    CHECK (inserted);
    CHECK (c_hash_table_lookup (table, NULL, &storedKey, &value));
    CHECK (storedKey == NULL);
    CHECK (value == NULL);
    storedKey = (void*)(uintptr_t)1;
    value = (void*)(uintptr_t)2;
    CHECK (!c_hash_table_lookup (table, &missing, &storedKey, &value));
    CHECK (storedKey == (void*)(uintptr_t)1);
    CHECK (value == (void*)(uintptr_t)2);
    c_hash_table_free (table);
    return 0;
}

static int test_ownership (void)
{
    CHashTable* table = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    TestItem*   key1 = item_new (5, 1);
    TestItem*   key2 = item_new (5, 2);
    TestItem*   key3 = item_new (5, 3);
    TestItem*   value1 = item_new (10, 1);
    TestItem*   value2 = item_new (20, 2);
    TestItem*   value3 = item_new (30, 3);
    void*       storedKey;
    void*       storedValue;
    bool        inserted;

    CHECK (table != NULL && key1 != NULL && key2 != NULL && key3 != NULL);
    CHECK (value1 != NULL && value2 != NULL && value3 != NULL);
    CHECK (c_hash_table_insert (table, key1, value1, &inserted) == 0 && inserted);
    CHECK (c_hash_table_insert (table, key2, value2, &inserted) == 0 && !inserted);
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 1);
    CHECK (c_hash_table_lookup (table, key1, &storedKey, &storedValue));
    CHECK (storedKey == key1 && storedValue == value2);
    CHECK (c_hash_table_replace (table, key3, value3, &inserted) == 0 && !inserted);
    CHECK (gsKeyDestroyCount == 2 && gsValueDestroyCount == 2);
    CHECK (c_hash_table_lookup (table, key3, &storedKey, &storedValue));
    CHECK (storedKey == key3 && storedValue == value3);
    CHECK (c_hash_table_replace (table, key3, value3, NULL) == 0);
    CHECK (gsKeyDestroyCount == 2 && gsValueDestroyCount == 2);
    CHECK (c_hash_table_steal (table, key3, &storedKey, &storedValue));
    CHECK (storedKey == key3 && storedValue == value3);
    CHECK (c_hash_table_is_empty (table));
    free (storedKey);
    free (storedValue);
    c_hash_table_free (table);
    return 0;
}

static int test_random_model (void)
{
    CHashTable* table = c_hash_table_new (collision_hash, item_equal, NULL, NULL);
    TestItem    keys[64];
    TestItem    values[5000];
    TestItem*   model[64] = {NULL};
    uint32_t    state = 0x9e3779b9u;
    size_t      modelSize = 0;
    size_t      iteration;

    CHECK (table != NULL);
    for (iteration = 0; iteration < 64; ++iteration) {
        keys[iteration].key = (int)iteration;
        keys[iteration].serial = 0;
    }
    for (iteration = 0; iteration < 5000; ++iteration) {
        size_t index;
        size_t action;
        bool   inserted;
        void*  value;

        state = state * 1664525u + 1013904223u;
        index = state % 64u;
        action = (state >> 8) % 3u;
        values[iteration].key = (int)iteration;
        values[iteration].serial = (int)state;
        if (action != 0) {
            bool expectedInserted = model[index] == NULL;
            CHECK (c_hash_table_replace (table, &keys[index], &values[iteration], &inserted) == 0);
            CHECK (inserted == expectedInserted);
            if (expectedInserted) {
                ++modelSize;
            }
            model[index] = &values[iteration];
        } else {
            bool expectedRemoved = model[index] != NULL;
            CHECK (c_hash_table_remove (table, &keys[index]) == expectedRemoved);
            if (expectedRemoved) {
                model[index] = NULL;
                --modelSize;
            }
        }
        CHECK (c_hash_table_size (table) == modelSize);
        for (index = 0; index < 64; ++index) {
            value = (void*)(uintptr_t)1;
            CHECK (c_hash_table_lookup (table, &keys[index], NULL, &value) == (model[index] != NULL));
            CHECK (model[index] == NULL || value == model[index]);
        }
    }
    c_hash_table_free (table);
    return 0;
}

static int test_bulk_and_set (void)
{
    CHashTable* table;
    TestItem*   key1 = item_new (1, 1);
    TestItem*   key2 = item_new (2, 2);
    TestItem*   value1 = item_new (10, 1);
    TestItem*   value2 = item_new (20, 2);
    size_t      keyDestroyBefore = gsKeyDestroyCount;
    size_t      valueDestroyBefore = gsValueDestroyCount;
    bool        inserted;

    CHECK (key1 != NULL && key2 != NULL && value1 != NULL && value2 != NULL);
    table = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    CHECK (table != NULL);
    CHECK (c_hash_table_insert (table, key1, value1, NULL) == 0);
    CHECK (c_hash_table_insert (table, key2, value2, NULL) == 0);
    c_hash_table_steal_all (table);
    CHECK (c_hash_table_is_empty (table));
    CHECK (gsKeyDestroyCount == keyDestroyBefore && gsValueDestroyCount == valueDestroyBefore);
    free (key1);
    free (key2);
    free (value1);
    free (value2);
    key1 = item_new (1, 1);
    key2 = item_new (2, 2);
    value1 = item_new (10, 1);
    value2 = item_new (20, 2);
    CHECK (key1 != NULL && key2 != NULL && value1 != NULL && value2 != NULL);
    CHECK (c_hash_table_insert (table, key1, value1, NULL) == 0);
    CHECK (c_hash_table_insert (table, key2, value2, NULL) == 0);
    c_hash_table_remove_all (table);
    CHECK (gsKeyDestroyCount == keyDestroyBefore + 2 && gsValueDestroyCount == valueDestroyBefore + 2);
    c_hash_table_free (table);

    table = c_hash_table_new (collision_hash, item_equal, key_destroy, NULL);
    CHECK (table != NULL);
    key1 = item_new (3, 1);
    key2 = item_new (3, 2);
    CHECK (key1 != NULL && key2 != NULL);
    CHECK (c_hash_table_add (table, key1, &inserted) == 0 && inserted);
    CHECK (c_hash_table_add (table, key2, &inserted) == 0 && !inserted);
    CHECK (c_hash_table_contains (table, key2));
    CHECK (c_hash_table_remove (table, key2));
    CHECK (gsKeyDestroyCount == keyDestroyBefore + 4);
    c_hash_table_free (table);
    return 0;
}

static int test_traversal_and_copy (void)
{
    CHashTable* table = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    CHashTable* copy;
    void*       foundKey = NULL;
    void*       foundValue = NULL;
    int         sum = 0;
    int         wanted = 3;
    size_t      destroyBefore;
    size_t      index;
    size_t      stolen = 0;

    CHECK (table != NULL);
    for (index = 0; index < 6; ++index) {
        CHECK (c_hash_table_insert (table, item_new ((int)index, (int)index), item_new ((int)index + 10, (int)index),
                                    NULL) == 0);
    }
    gsVisitCount = 0;
    c_hash_table_visit (table, visit_entry, &sum);
    CHECK (gsVisitCount == 6 && sum == 90);
    CHECK (c_hash_table_find (table, match_key, &wanted, &foundKey, &foundValue));
    CHECK (((TestItem*)foundKey)->key == 3 && ((TestItem*)foundValue)->key == 13);
    gsCopyCount = 0;
    gsCopyFailAt = 2;
    destroyBefore = gsKeyDestroyCount;
    errno = 0;
    copy = c_hash_table_copy (table, copy_item, copy_item, NULL, key_destroy, value_destroy);
    CHECK (copy == NULL && errno == EIO);
    CHECK (gsKeyDestroyCount == destroyBefore + 1);
    gsCopyCount = 0;
    gsCopyFailAt = SIZE_MAX;
    copy = c_hash_table_copy (table, copy_item, copy_item, NULL, key_destroy, value_destroy);
    CHECK (copy != NULL && c_hash_table_size (copy) == c_hash_table_size (table));
    c_hash_table_free (copy);
    destroyBefore = gsKeyDestroyCount;
    CHECK (c_hash_table_remove_if (table, match_even_key, NULL) == 3);
    CHECK (gsKeyDestroyCount == destroyBefore + 3 && c_hash_table_size (table) == 3);
    CHECK (c_hash_table_steal_if (table, take_entry, &stolen) == 3);
    CHECK (stolen == 3 && c_hash_table_is_empty (table));
    c_hash_table_free (table);
    CHECK (c_direct_equal ((const void*)(uintptr_t)7, (const void*)(uintptr_t)7));
    CHECK (!c_direct_equal ((const void*)(uintptr_t)7, (const void*)(uintptr_t)8));
    CHECK (c_direct_hash ((const void*)(uintptr_t)7) == 7);
    CHECK (c_str_equal ("alpha", "alpha"));
    CHECK (!c_str_equal ("alpha", "beta"));
    CHECK (c_str_hash ("alpha") == c_str_hash ("alpha"));
    return 0;
}

int main (void)
{
    CHashTable* invalidSet;
    TestItem*   key;
    bool        inserted = false;
    size_t      destroyBefore;

    CHECK (test_null_entry () == 0);
    CHECK (test_ownership () == 0);
    CHECK (test_bulk_and_set () == 0);
    CHECK (test_traversal_and_copy () == 0);
    invalidSet = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    CHECK (invalidSet != NULL);
    key = item_new (1, 1);
    CHECK (key != NULL);
    destroyBefore = gsKeyDestroyCount;
    errno = 0;
    CHECK (c_hash_table_add (invalidSet, key, &inserted) == -1);
    CHECK (errno == EINVAL && gsKeyDestroyCount == destroyBefore);
    free (key);
    c_hash_table_free (invalidSet);
    CHECK (test_random_model () == 0);
    return 0;
}
