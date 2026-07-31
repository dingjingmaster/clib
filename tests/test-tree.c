#include <clib/tree.h>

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

static TestItem* item_new (int key, int serial)
{
    TestItem* item = (TestItem*)malloc (sizeof (*item));

    if (item != NULL) {
        item->key = key;
        item->serial = serial;
    }
    return item;
}

static int item_compare (const void* left, const void* right)
{
    int leftKey = ((const TestItem*)left)->key;
    int rightKey = ((const TestItem*)right)->key;

    return (leftKey > rightKey) - (leftKey < rightKey);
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

static int test_empty_and_null_value (void)
{
    CTree*    tree = c_tree_new (item_compare, key_destroy, value_destroy);
    TestItem  query = {7, 0};
    TestItem* key = item_new (7, 1);
    void*     storedKey = (void*)(uintptr_t)1;
    void*     value = (void*)(uintptr_t)2;
    bool      inserted = false;

    gsKeyDestroyCount = 0;
    gsValueDestroyCount = 0;
    CHECK (tree != NULL && key != NULL);
    CHECK (c_tree_is_empty (tree));
    CHECK (c_tree_size (tree) == 0);
    CHECK (c_tree_height (tree) == 0);
    CHECK (!c_tree_lookup (tree, &query, &storedKey, &value));
    CHECK (storedKey == (void*)(uintptr_t)1 && value == (void*)(uintptr_t)2);
    CHECK (c_tree_insert (tree, key, NULL, &inserted) == 0 && inserted);
    CHECK (c_tree_contains (tree, &query));
    CHECK (c_tree_lookup (tree, &query, &storedKey, &value));
    CHECK (storedKey == key && value == NULL);
    c_tree_clear (tree);
    CHECK (c_tree_is_empty (tree));
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 1);
    c_tree_free (tree);
    return 0;
}

static int test_duplicate_ownership (void)
{
    CTree*    tree = c_tree_new (item_compare, key_destroy, value_destroy);
    TestItem* key1 = item_new (5, 1);
    TestItem* key2 = item_new (5, 2);
    TestItem* key3 = item_new (5, 3);
    TestItem* value1 = item_new (10, 1);
    TestItem* value2 = item_new (20, 2);
    TestItem* value3 = item_new (30, 3);
    void*     storedKey;
    void*     storedValue;
    bool      inserted;

    gsKeyDestroyCount = 0;
    gsValueDestroyCount = 0;
    CHECK (tree != NULL && key1 != NULL && key2 != NULL && key3 != NULL);
    CHECK (value1 != NULL && value2 != NULL && value3 != NULL);
    CHECK (c_tree_insert (tree, key1, value1, &inserted) == 0 && inserted);
    CHECK (c_tree_insert (tree, key2, value2, &inserted) == 0 && !inserted);
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 1);
    CHECK (c_tree_lookup (tree, key1, &storedKey, &storedValue));
    CHECK (storedKey == key1 && storedValue == value2);
    CHECK (c_tree_replace (tree, key3, value3, &inserted) == 0 && !inserted);
    CHECK (gsKeyDestroyCount == 2 && gsValueDestroyCount == 2);
    CHECK (c_tree_lookup (tree, key3, &storedKey, &storedValue));
    CHECK (storedKey == key3 && storedValue == value3);
    CHECK (c_tree_replace (tree, key3, value3, NULL) == 0);
    CHECK (gsKeyDestroyCount == 2 && gsValueDestroyCount == 2);
    c_tree_free (tree);
    CHECK (gsKeyDestroyCount == 3 && gsValueDestroyCount == 3);
    return 0;
}

static int check_rotation (int first, int second, int third)
{
    CTree* tree = c_tree_new (item_compare, free, free);
    int    keys[] = {first, second, third};
    size_t index;

    CHECK (tree != NULL);
    for (index = 0; index < 3; ++index) {
        TestItem* key = item_new (keys[index], (int)index);
        TestItem* value = item_new (keys[index] * 10, (int)index);

        CHECK (key != NULL && value != NULL);
        CHECK (c_tree_insert (tree, key, value, NULL) == 0);
    }
    CHECK (c_tree_size (tree) == 3);
    CHECK (c_tree_height (tree) == 2);
    for (index = 0; index < 3; ++index) {
        TestItem query = {(int)index + 1, 0};

        CHECK (c_tree_contains (tree, &query));
    }
    c_tree_free (tree);
    return 0;
}

int main (void)
{
    int result;

    result = test_empty_and_null_value ();
    if (result != 0) {
        return result;
    }
    result = test_duplicate_ownership ();
    if (result != 0) {
        return result;
    }
    result = check_rotation (3, 2, 1);
    if (result != 0) {
        return result;
    }
    result = check_rotation (1, 2, 3);
    if (result != 0) {
        return result;
    }
    result = check_rotation (3, 1, 2);
    if (result != 0) {
        return result;
    }
    return check_rotation (1, 3, 2);
}
