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
static int    gsVisitKeys[128];
static size_t gsVisitCount;
static size_t gsVisitLimit;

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

static bool record_visit (void* key, void* value, void* userData)
{
    int* valueSum = (int*)userData;

    gsVisitKeys[gsVisitCount] = ((TestItem*)key)->key;
    ++gsVisitCount;
    *valueSum += value == NULL ? 0 : ((TestItem*)value)->key;
    return gsVisitCount == gsVisitLimit;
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
    CHECK (c_tree_ref (tree) == tree);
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
    c_tree_unref (tree);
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

static int test_remove_and_steal (void)
{
    CTree* tree = c_tree_new (item_compare, key_destroy, value_destroy);
    int    number;
    void*  stolenKey = (void*)(uintptr_t)1;
    void*  stolenValue = (void*)(uintptr_t)2;

    gsKeyDestroyCount = 0;
    gsValueDestroyCount = 0;
    CHECK (tree != NULL);
    for (number = 1; number <= 7; ++number) {
        TestItem* key = item_new (number, number);
        TestItem* value = item_new (number * 10, number);

        CHECK (key != NULL && value != NULL);
        CHECK (c_tree_insert (tree, key, value, NULL) == 0);
    }
    CHECK (!c_tree_remove (tree, &(TestItem){0, 0}));
    CHECK (!c_tree_steal (tree, &(TestItem){0, 0}, &stolenKey, &stolenValue));
    CHECK (stolenKey == (void*)(uintptr_t)1 && stolenValue == (void*)(uintptr_t)2);
    CHECK (c_tree_remove (tree, &(TestItem){1, 0}));
    CHECK (c_tree_remove (tree, &(TestItem){2, 0}));
    CHECK (c_tree_remove (tree, &(TestItem){4, 0}));
    CHECK (gsKeyDestroyCount == 3 && gsValueDestroyCount == 3);
    CHECK (c_tree_steal (tree, &(TestItem){6, 0}, &stolenKey, &stolenValue));
    CHECK (((TestItem*)stolenKey)->key == 6 && ((TestItem*)stolenValue)->key == 60);
    CHECK (gsKeyDestroyCount == 3 && gsValueDestroyCount == 3);
    free (stolenKey);
    free (stolenValue);
    CHECK (c_tree_size (tree) == 3);
    CHECK (c_tree_height (tree) <= 2);
    c_tree_free (tree);
    CHECK (gsKeyDestroyCount == 6 && gsValueDestroyCount == 6);
    return 0;
}

static int test_ordered_visit (void)
{
    CTree* tree = c_tree_new (item_compare, free, free);
    int    order[] = {4, 1, 6, 2, 5, 3};
    size_t index;
    int    valueSum = 0;

    CHECK (tree != NULL);
    for (index = 0; index < sizeof (order) / sizeof (order[0]); ++index) {
        TestItem* key = item_new (order[index], (int)index);
        TestItem* value = item_new (order[index] * 10, (int)index);

        CHECK (key != NULL && value != NULL);
        CHECK (c_tree_insert (tree, key, value, NULL) == 0);
    }
    gsVisitCount = 0;
    gsVisitLimit = SIZE_MAX;
    CHECK (!c_tree_visit (tree, record_visit, &valueSum));
    CHECK (gsVisitCount == 6 && valueSum == 210);
    for (index = 0; index < gsVisitCount; ++index) {
        CHECK (gsVisitKeys[index] == (int)index + 1);
    }
    gsVisitCount = 0;
    gsVisitLimit = 3;
    valueSum = 0;
    CHECK (c_tree_visit (tree, record_visit, &valueSum));
    CHECK (gsVisitCount == 3 && valueSum == 60);
    c_tree_free (tree);
    return 0;
}

static uint32_t model_random (uint32_t* state)
{
    *state = *state * UINT32_C (1664525) + UINT32_C (1013904223);
    return *state;
}

static int test_random_model (void)
{
    CTree*   tree = c_tree_new (item_compare, free, free);
    bool     present[64] = {false};
    int      serials[64] = {0};
    uint32_t state = UINT32_C (0x43A19B27);
    size_t   step;

    CHECK (tree != NULL);
    for (step = 0; step < 5000; ++step) {
        int      keyNumber = (int)(model_random (&state) % 64u);
        uint32_t operation = model_random (&state) % 4u;
        TestItem query = {keyNumber, 0};

        if (operation < 2u) {
            TestItem* key = item_new (keyNumber, (int)step);
            TestItem* value = item_new ((int)step, (int)step);
            bool      inserted;

            CHECK (key != NULL && value != NULL);
            if (operation == 0u) {
                CHECK (c_tree_insert (tree, key, value, &inserted) == 0);
            } else {
                CHECK (c_tree_replace (tree, key, value, &inserted) == 0);
            }
            CHECK (inserted == !present[keyNumber]);
            present[keyNumber] = true;
            serials[keyNumber] = (int)step;
        } else if (operation == 2u) {
            CHECK (c_tree_remove (tree, &query) == present[keyNumber]);
            present[keyNumber] = false;
        } else {
            void* value;

            CHECK (c_tree_lookup (tree, &query, NULL, &value) == present[keyNumber]);
            if (present[keyNumber]) {
                CHECK (((TestItem*)value)->key == serials[keyNumber]);
            }
        }
        if (step % 97u == 0u) {
            size_t expectedCount = 0;
            size_t index;
            int    ignoredSum = 0;

            for (index = 0; index < 64; ++index) {
                expectedCount += present[index] ? 1u : 0u;
            }
            CHECK (c_tree_size (tree) == expectedCount);
            CHECK (c_tree_height (tree) <= 8);
            gsVisitCount = 0;
            gsVisitLimit = SIZE_MAX;
            CHECK (!c_tree_visit (tree, record_visit, &ignoredSum));
            CHECK (gsVisitCount == expectedCount);
            for (index = 1; index < gsVisitCount; ++index) {
                CHECK (gsVisitKeys[index - 1] < gsVisitKeys[index]);
            }
        }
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
    result = check_rotation (1, 3, 2);
    if (result != 0) {
        return result;
    }
    result = test_remove_and_steal ();
    if (result != 0) {
        return result;
    }
    result = test_ordered_visit ();
    if (result != 0) {
        return result;
    }
    return test_random_model ();
}
