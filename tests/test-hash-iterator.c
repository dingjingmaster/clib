#include <clib/hash-iterator.h>
#include <clib/hash-table.h>

#include <errno.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

typedef struct _TestItem
{
    int value;
} TestItem;

static size_t gsKeyDestroyCount;
static size_t gsValueDestroyCount;

static TestItem* item_new (int value)
{
    TestItem* item = (TestItem*)malloc (sizeof (*item));

    if (item != NULL) {
        item->value = value;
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
    return ((const TestItem*)left)->value == ((const TestItem*)right)->value;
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

static int test_empty (void)
{
    CHashTable*    table = c_hash_table_new (collision_hash, item_equal, NULL, NULL);
    CHashIterator* iterator;
    void*          key = (void*)1;
    void*          value = (void*)2;
    bool           hasEntry = true;

    CHECK (table != NULL);
    iterator = c_hash_iterator_new (table);
    CHECK (iterator != NULL);
    CHECK (c_hash_iterator_next (iterator, &key, &value, &hasEntry) == 0);
    CHECK (!hasEntry && key == (void*)1 && value == (void*)2);
    CHECK (c_hash_iterator_next (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    errno = 0;
    CHECK (c_hash_iterator_remove (iterator) == -1 && errno == EINVAL);
    c_hash_iterator_free (iterator);
    c_hash_table_free (table);
    return 0;
}

static int test_invalidation (void)
{
    CHashTable*    table = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    CHashIterator* iterator;
    bool           hasEntry;

    CHECK (table != NULL);
    CHECK (c_hash_table_insert (table, item_new (1), item_new (11), NULL) == 0);
    iterator = c_hash_iterator_new (table);
    CHECK (iterator != NULL);
    CHECK (c_hash_iterator_next (iterator, NULL, NULL, &hasEntry) == 0 && hasEntry);
    CHECK (c_hash_table_insert (table, item_new (2), item_new (12), NULL) == 0);
    errno = 0;
    CHECK (c_hash_iterator_next (iterator, NULL, NULL, &hasEntry) == -1);
    CHECK (errno == EINVAL);
    c_hash_iterator_free (iterator);
    c_hash_table_free (table);
    return 0;
}

static int test_mutation (void)
{
    CHashTable*    table = c_hash_table_new (collision_hash, item_equal, key_destroy, value_destroy);
    CHashIterator* iterator;
    TestItem*      replacement = item_new (99);
    void*          key;
    void*          value;
    bool           hasEntry;
    size_t         visited = 0;
    size_t         removed = 0;
    size_t         stolen = 0;

    CHECK (table != NULL && replacement != NULL);
    CHECK (c_hash_table_insert (table, item_new (1), item_new (11), NULL) == 0);
    CHECK (c_hash_table_insert (table, item_new (2), item_new (12), NULL) == 0);
    CHECK (c_hash_table_insert (table, item_new (3), item_new (13), NULL) == 0);
    iterator = c_hash_iterator_new (table);
    CHECK (iterator != NULL);
    CHECK (c_hash_iterator_next (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (c_hash_iterator_replace (iterator, replacement) == 0);
    CHECK (gsValueDestroyCount == 1);
    c_hash_iterator_free (iterator);

    iterator = c_hash_iterator_new (table);
    CHECK (iterator != NULL);
    for (;;) {
        CHECK (c_hash_iterator_next (iterator, &key, &value, &hasEntry) == 0);
        if (!hasEntry) {
            break;
        }
        ++visited;
        if (((TestItem*)key)->value % 2 == 0) {
            CHECK (c_hash_iterator_remove (iterator) == 0);
            ++removed;
        } else {
            CHECK (c_hash_iterator_steal (iterator, &key, &value) == 0);
            free (key);
            free (value);
            ++stolen;
        }
        errno = 0;
        CHECK (c_hash_iterator_remove (iterator) == -1 && errno == EINVAL);
    }
    CHECK (visited == 3 && removed == 1 && stolen == 2);
    CHECK (c_hash_table_is_empty (table));
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 2);
    c_hash_iterator_free (iterator);
    c_hash_table_free (table);
    return 0;
}

int main (void)
{
    CHECK (test_empty () == 0);
    CHECK (test_invalidation () == 0);
    gsKeyDestroyCount = 0;
    gsValueDestroyCount = 0;
    CHECK (test_mutation () == 0);
    return 0;
}
