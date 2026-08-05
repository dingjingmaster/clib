#include <clib/sequence.h>

#include "core/sequence-private.h"

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            fprintf (stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition);                           \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)

static size_t gsDestroyCount;

static int* new_int (int value)
{
    int* result = (int*)malloc (sizeof (*result));

    if (result != NULL) {
        *result = value;
    }
    return result;
}

static void destroy_int (void* value)
{
    ++gsDestroyCount;
    free (value);
}

static void sum_int (void* value, void* userData)
{
    int* sum = (int*)userData;

    *sum += *(int*)value;
}

static int compare_int (const void* left, const void* right)
{
    int leftValue = *(const int*)left;
    int rightValue = *(const int*)right;

    return (leftValue > rightValue) - (leftValue < rightValue);
}

static int check_values (CSequence* sequence, const int* values, size_t count)
{
    size_t index;

    CHECK (c_sequence_size (sequence) == count);
    for (index = 0; index < count; ++index) {
        void* value = NULL;

        CHECK (c_sequence_get (sequence, index, &value));
        CHECK (*(int*)value == values[index]);
    }
    return 0;
}

static int validate_node (const CSequenceNode* node, const CSequenceNode* parent, size_t* size, size_t* height)
{
    size_t leftSize;
    size_t rightSize;
    size_t leftHeight;
    size_t rightHeight;

    if (node == NULL) {
        *size = 0;
        *height = 0;
        return 0;
    }
    CHECK (node->parent == parent);
    CHECK (validate_node (node->left, node, &leftSize, &leftHeight) == 0);
    CHECK (validate_node (node->right, node, &rightSize, &rightHeight) == 0);
    CHECK (node->subtreeSize == leftSize + rightSize + 1);
    CHECK (node->height == (leftHeight > rightHeight ? leftHeight : rightHeight) + 1);
    CHECK (leftHeight <= rightHeight + 1);
    CHECK (rightHeight <= leftHeight + 1);
    *size = node->subtreeSize;
    *height = node->height;
    return 0;
}

static int validate_sequence (const CSequence* sequence)
{
    size_t size;
    size_t height;

    CHECK (validate_node (sequence->root, NULL, &size, &height) == 0);
    CHECK (size == sequence->size);
    return 0;
}

static int test_basic_operations (void)
{
    const int  expected[] = {0, 1, 2, 3};
    CSequence* sequence = c_sequence_new (destroy_int);
    void*      output = (void*)1;
    int        sum = 0;

    CHECK (sequence != NULL);
    CHECK (c_sequence_is_empty (sequence));
    CHECK (c_sequence_append (sequence, new_int (2)) == 0);
    CHECK (c_sequence_prepend (sequence, new_int (0)) == 0);
    CHECK (c_sequence_insert (sequence, 1, new_int (1)) == 0);
    CHECK (c_sequence_insert (sequence, 3, new_int (3)) == 0);
    CHECK (check_values (sequence, expected, 4) == 0);
    CHECK (!c_sequence_is_empty (sequence));

    errno = 0;
    CHECK (!c_sequence_get (sequence, 4, &output));
    CHECK (output == (void*)1);
    CHECK (errno == 0);

    CHECK (c_sequence_visit (sequence, sum_int, &sum));
    CHECK (sum == 6);
    c_sequence_free (sequence);
    return 0;
}

static int test_ownership (void)
{
    CSequence* sequence = c_sequence_new (destroy_int);
    int*       first = new_int (10);
    int*       replacement = new_int (11);
    void*      stolen = NULL;

    CHECK (sequence != NULL);
    gsDestroyCount = 0;
    CHECK (c_sequence_append (sequence, first) == 0);
    CHECK (c_sequence_replace (sequence, 0, first) == 0);
    CHECK (gsDestroyCount == 0);
    CHECK (c_sequence_replace (sequence, 0, replacement) == 0);
    CHECK (gsDestroyCount == 1);
    CHECK (c_sequence_prepend (sequence, new_int (9)) == 0);
    CHECK (c_sequence_remove (sequence, 0));
    CHECK (gsDestroyCount == 2);
    CHECK (c_sequence_steal (sequence, 0, &stolen));
    CHECK (stolen == replacement);
    CHECK (gsDestroyCount == 2);
    free (stolen);

    CHECK (c_sequence_append (sequence, new_int (1)) == 0);
    CHECK (c_sequence_append (sequence, new_int (2)) == 0);
    c_sequence_clear (sequence);
    CHECK (gsDestroyCount == 4);
    CHECK (c_sequence_is_empty (sequence));
    c_sequence_free (sequence);
    CHECK (gsDestroyCount == 4);
    return 0;
}

static int test_invalid_arguments (void)
{
    CSequence* sequence = c_sequence_new (NULL);
    void*      output = (void*)1;

    CHECK (sequence != NULL);
    errno = 0;
    CHECK (c_sequence_insert (sequence, 1, NULL) == -1);
    CHECK (errno == EINVAL);
    errno = 0;
    CHECK (c_sequence_replace (sequence, 0, NULL) == -1);
    CHECK (errno == EINVAL);
    CHECK (!c_sequence_remove (sequence, 0));
    CHECK (!c_sequence_steal (sequence, 0, &output));
    CHECK (output == (void*)1);
    c_sequence_free (sequence);
    return 0;
}

static int test_deterministic_model (void)
{
    int        model[128];
    size_t     count = 0;
    size_t     step;
    CSequence* sequence = c_sequence_new (destroy_int);

    CHECK (sequence != NULL);
    for (step = 0; step < 1000; ++step) {
        size_t index;

        if (count == 0 || (step % 3) != 2) {
            int    value = (int)(step * 17u % 997u);
            size_t insertIndex = count == 0 ? 0 : (step * 13u) % (count + 1);
            size_t moveIndex;

            if (count == 128) {
                CHECK (c_sequence_remove (sequence, 0));
                for (moveIndex = 1; moveIndex < count; ++moveIndex) {
                    model[moveIndex - 1] = model[moveIndex];
                }
                --count;
                insertIndex %= count + 1;
            }
            CHECK (c_sequence_insert (sequence, insertIndex, new_int (value)) == 0);
            for (moveIndex = count; moveIndex > insertIndex; --moveIndex) {
                model[moveIndex] = model[moveIndex - 1];
            }
            model[insertIndex] = value;
            ++count;
        } else {
            size_t removeIndex = (step * 11u) % count;

            CHECK (c_sequence_remove (sequence, removeIndex));
            for (index = removeIndex + 1; index < count; ++index) {
                model[index - 1] = model[index];
            }
            --count;
        }
        CHECK (check_values (sequence, model, count) == 0);
        CHECK (validate_sequence (sequence) == 0);
    }
    c_sequence_free (sequence);
    return 0;
}

static int test_range_and_ordered_operations (void)
{
    const int  expected[] = {1, 3, 4, 5};
    CSequence* sequence = c_sequence_new (destroy_int);
    CSequence* other = c_sequence_new (destroy_int);
    size_t     index = 0;
    size_t     midpoint = 0;
    bool       found = false;
    int        query = 3;
    void*      moved = NULL;

    CHECK (sequence != NULL && other != NULL);
    for (int value = 0; value < 6; ++value)
        CHECK (c_sequence_append (sequence, new_int (value)) == 0);
    CHECK (c_sequence_remove_range (sequence, 2, 2) == 0);
    CHECK (c_sequence_size (sequence) == 4);
    CHECK (validate_sequence (sequence) == 0);
    CHECK (c_sequence_move_range (sequence, 0, sequence, 2, 2) == 0);
    CHECK (c_sequence_size (sequence) == 4);
    CHECK (validate_sequence (sequence) == 0);
    CHECK (c_sequence_swap (sequence, 0, 3) == 0);
    CHECK (c_sequence_sort (sequence, compare_int) == 0);
    CHECK (c_sequence_insert_sorted (sequence, new_int (3), compare_int, &index) == 0);
    CHECK (index == 2);
    CHECK (c_sequence_lower_bound (sequence, &query, compare_int, &index) == 0 && index == 2);
    CHECK (c_sequence_upper_bound (sequence, &query, compare_int, &index) == 0 && index == 3);
    CHECK (c_sequence_search (sequence, &query, compare_int, &index) == 0 && index == 2);
    CHECK (c_sequence_lookup (sequence, &query, compare_int, &index, &found) == 0 && found && index == 2);
    query = 2;
    CHECK (c_sequence_lookup (sequence, &query, compare_int, &index, &found) == 0 && !found && index == 2);
    CHECK (c_sequence_range_midpoint (sequence, 1, 4, &midpoint) == 0 && midpoint == 2);
    CHECK (c_sequence_move_range (other, 0, sequence, 0, 1) == 0);
    CHECK (c_sequence_get (other, 0, &moved) && *(int*)moved == 0);
    CHECK (check_values (sequence, expected, 4) == 0);
    CHECK (validate_sequence (sequence) == 0);
    CHECK (validate_sequence (other) == 0);
    c_sequence_free (sequence);
    c_sequence_free (other);
    return 0;
}

int main (void)
{
    CHECK (test_basic_operations () == 0);
    CHECK (test_ownership () == 0);
    CHECK (test_invalid_arguments () == 0);
    CHECK (test_deterministic_model () == 0);
    CHECK (test_range_and_ordered_operations () == 0);
    return 0;
}
