#include <clib/tree-iterator.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

static size_t gsKeyDestroyCount;
static size_t gsValueDestroyCount;

static int int_compare (const void* left, const void* right)
{
    int leftValue = *(const int*)left;
    int rightValue = *(const int*)right;

    return (leftValue > rightValue) - (leftValue < rightValue);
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

static int* int_new (int value)
{
    int* result = (int*)malloc (sizeof (*result));

    if (result != NULL) {
        *result = value;
    }
    return result;
}

static int tree_add (CTree* tree, int keyNumber, int valueNumber)
{
    int* key = int_new (keyNumber);
    int* value = int_new (valueNumber);

    if (key == NULL || value == NULL) {
        free (value);
        free (key);
        return -1;
    }
    if (c_tree_insert (tree, key, value, NULL) != 0) {
        free (value);
        free (key);
        return -1;
    }
    return 0;
}

static int check_entry (void* key, void* value, int expectedKey, int expectedValue)
{
    CHECK (*(int*)key == expectedKey);
    CHECK (*(int*)value == expectedValue);
    return 0;
}

static int test_empty_and_boundaries (void)
{
    CTree*         tree = c_tree_new (int_compare, free, free);
    CTreeIterator* iterator = c_tree_iterator_new (tree);
    void*          key = (void*)(uintptr_t)1;
    void*          value = (void*)(uintptr_t)2;
    bool           hasEntry = true;

    CHECK (tree != NULL && iterator != NULL);
    CHECK (c_tree_iterator_first (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    CHECK (key == (void*)(uintptr_t)1 && value == (void*)(uintptr_t)2);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    CHECK (c_tree_iterator_previous (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    errno = 0;
    CHECK (c_tree_iterator_get (iterator, &key, &value) == -1 && errno == EINVAL);
    c_tree_iterator_free (iterator);
    c_tree_free (tree);
    return 0;
}

static int test_navigation_and_bounds (void)
{
    CTree*         tree = c_tree_new (int_compare, free, free);
    CTreeIterator* iterator;
    void*          key;
    void*          value;
    bool           hasEntry;
    int            query;

    CHECK (tree != NULL);
    CHECK (tree_add (tree, 5, 50) == 0 && tree_add (tree, 1, 10) == 0 && tree_add (tree, 3, 30) == 0);
    iterator = c_tree_iterator_new (tree);
    CHECK (iterator != NULL);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 1, 10) == 0);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 3, 30) == 0);
    CHECK (c_tree_iterator_last (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 5, 50) == 0);
    CHECK (c_tree_iterator_previous (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 3, 30) == 0);
    query = 3;
    CHECK (c_tree_iterator_seek (iterator, &query, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 3, 30) == 0);
    query = 2;
    CHECK (c_tree_iterator_lower_bound (iterator, &query, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 3, 30) == 0);
    query = 3;
    CHECK (c_tree_iterator_upper_bound (iterator, &query, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 5, 50) == 0);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && !hasEntry);
    CHECK (c_tree_iterator_first (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 1, 10) == 0);
    c_tree_iterator_free (iterator);
    c_tree_free (tree);
    return 0;
}

static int test_external_invalidation (void)
{
    CTree*         tree = c_tree_new (int_compare, free, free);
    CTreeIterator* iterator;
    void*          key;
    void*          value;
    bool           hasEntry;

    CHECK (tree != NULL && tree_add (tree, 1, 10) == 0);
    iterator = c_tree_iterator_new (tree);
    CHECK (iterator != NULL);
    CHECK (c_tree_iterator_first (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (tree_add (tree, 2, 20) == 0);
    errno = 0;
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == -1 && errno == EINVAL);
    c_tree_iterator_free (iterator);
    c_tree_free (tree);
    return 0;
}

static int test_iterator_mutation (void)
{
    CTree*         tree;
    CTreeIterator* iterator;
    void*          key;
    void*          value;
    void*          stolenKey;
    void*          stolenValue;
    bool           hasEntry;
    int            query = 3;
    int*           replacement = int_new (300);
    int            number;

    gsKeyDestroyCount = 0;
    gsValueDestroyCount = 0;
    tree = c_tree_new (int_compare, key_destroy, value_destroy);
    CHECK (tree != NULL && replacement != NULL);
    for (number = 1; number <= 5; ++number) {
        CHECK (tree_add (tree, number, number * 10) == 0);
    }
    iterator = c_tree_iterator_new (tree);
    CHECK (iterator != NULL);
    CHECK (c_tree_iterator_seek (iterator, &query, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (c_tree_iterator_replace (iterator, replacement) == 0);
    CHECK (gsValueDestroyCount == 1);
    CHECK (c_tree_iterator_get (iterator, &key, &value) == 0);
    CHECK (check_entry (key, value, 3, 300) == 0);
    CHECK (c_tree_iterator_remove (iterator) == 0);
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 2);
    errno = 0;
    CHECK (c_tree_iterator_remove (iterator) == -1 && errno == EINVAL);
    CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 4, 40) == 0);
    CHECK (c_tree_iterator_steal (iterator, &stolenKey, &stolenValue) == 0);
    CHECK (gsKeyDestroyCount == 1 && gsValueDestroyCount == 2);
    CHECK (c_tree_iterator_previous (iterator, &key, &value, &hasEntry) == 0 && hasEntry);
    CHECK (check_entry (key, value, 2, 20) == 0);
    free (stolenKey);
    free (stolenValue);
    c_tree_iterator_free (iterator);
    c_tree_free (tree);
    CHECK (gsKeyDestroyCount == 4 && gsValueDestroyCount == 5);
    return 0;
}

int main (void)
{
    int result = test_empty_and_boundaries ();

    if (result != 0) {
        return result;
    }
    result = test_navigation_and_bounds ();
    if (result != 0) {
        return result;
    }
    result = test_external_invalidation ();
    if (result != 0) {
        return result;
    }
    return test_iterator_mutation ();
}
