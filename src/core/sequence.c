#include "sequence-private.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>

static size_t c_sequence_node_height (const CSequenceNode* node)
{
    return node == NULL ? 0 : node->height;
}

static size_t c_sequence_node_size (const CSequenceNode* node)
{
    return node == NULL ? 0 : node->subtreeSize;
}

static void c_sequence_node_update (CSequenceNode* node)
{
    size_t leftHeight = c_sequence_node_height (node->left);
    size_t rightHeight = c_sequence_node_height (node->right);

    node->height = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
    node->subtreeSize = c_sequence_node_size (node->left) + c_sequence_node_size (node->right) + 1;
}

static int c_sequence_node_balance_factor (const CSequenceNode* node)
{
    size_t leftHeight = c_sequence_node_height (node->left);
    size_t rightHeight = c_sequence_node_height (node->right);

    if (leftHeight > rightHeight) {
        return leftHeight - rightHeight > (size_t)INT_MAX ? INT_MAX : (int)(leftHeight - rightHeight);
    }
    return rightHeight - leftHeight > (size_t)INT_MAX ? INT_MIN : -(int)(rightHeight - leftHeight);
}

static CSequenceNode* c_sequence_rotate_left (CSequenceNode* node)
{
    CSequenceNode* parent = node->parent;
    CSequenceNode* right = node->right;

    node->right = right->left;
    if (node->right != NULL) {
        node->right->parent = node;
    }
    right->left = node;
    node->parent = right;
    right->parent = parent;
    c_sequence_node_update (node);
    c_sequence_node_update (right);
    return right;
}

static CSequenceNode* c_sequence_rotate_right (CSequenceNode* node)
{
    CSequenceNode* parent = node->parent;
    CSequenceNode* left = node->left;

    node->left = left->right;
    if (node->left != NULL) {
        node->left->parent = node;
    }
    left->right = node;
    node->parent = left;
    left->parent = parent;
    c_sequence_node_update (node);
    c_sequence_node_update (left);
    return left;
}

static CSequenceNode* c_sequence_rebalance (CSequenceNode* node)
{
    int balance;

    c_sequence_node_update (node);
    balance = c_sequence_node_balance_factor (node);
    if (balance > 1) {
        if (c_sequence_node_balance_factor (node->left) < 0) {
            node->left = c_sequence_rotate_left (node->left);
            node->left->parent = node;
        }
        return c_sequence_rotate_right (node);
    }
    if (balance < -1) {
        if (c_sequence_node_balance_factor (node->right) > 0) {
            node->right = c_sequence_rotate_right (node->right);
            node->right->parent = node;
        }
        return c_sequence_rotate_left (node);
    }
    return node;
}

static CSequenceNode* c_sequence_insert_node (CSequenceNode* root, CSequenceNode* parent, size_t index,
                                              CSequenceNode* inserted)
{
    size_t leftSize;

    if (root == NULL) {
        inserted->parent = parent;
        return inserted;
    }
    leftSize = c_sequence_node_size (root->left);
    if (index <= leftSize) {
        root->left = c_sequence_insert_node (root->left, root, index, inserted);
    } else {
        root->right = c_sequence_insert_node (root->right, root, index - leftSize - 1, inserted);
    }
    root = c_sequence_rebalance (root);
    root->parent = parent;
    return root;
}

static CSequenceNode* c_sequence_join_nodes (CSequenceNode* left, CSequenceNode* right, CSequenceNode* parent)
{
    if (left == NULL) {
        if (right != NULL) {
            right->parent = parent;
        }
        return right;
    }
    if (right == NULL) {
        left->parent = parent;
        return left;
    }
    if (c_sequence_node_height (left) > c_sequence_node_height (right)) {
        left->right = c_sequence_join_nodes (left->right, right, left);
        left = c_sequence_rebalance (left);
        left->parent = parent;
        return left;
    }
    right->left = c_sequence_join_nodes (left, right->left, right);
    right = c_sequence_rebalance (right);
    right->parent = parent;
    return right;
}

static void c_sequence_split_nodes (CSequenceNode* root, size_t index, CSequenceNode** left, CSequenceNode** right)
{
    size_t         leftSize;
    CSequenceNode *partLeft, *partRight, *oldLeft, *oldRight;

    if (root == NULL) {
        *left = NULL;
        *right = NULL;
        return;
    }
    leftSize = c_sequence_node_size (root->left);
    oldLeft = root->left;
    oldRight = root->right;
    root->left = NULL;
    root->right = NULL;
    root->parent = NULL;
    c_sequence_node_update (root);
    if (index <= leftSize) {
        c_sequence_split_nodes (oldLeft, index, &partLeft, &partRight);
        *left = partLeft;
        *right = c_sequence_join_nodes (partRight, c_sequence_join_nodes (root, oldRight, NULL), NULL);
    } else {
        c_sequence_split_nodes (oldRight, index - leftSize - 1, &partLeft, &partRight);
        *left = c_sequence_join_nodes (c_sequence_join_nodes (oldLeft, root, NULL), partLeft, NULL);
        *right = partRight;
    }
    if (*left != NULL)
        (*left)->parent = NULL;
    if (*right != NULL)
        (*right)->parent = NULL;
}

static CSequenceNode* c_sequence_remove_at (CSequenceNode* root, CSequenceNode* parent, size_t index,
                                            CSequenceNode** removed)
{
    size_t leftSize = c_sequence_node_size (root->left);

    if (index < leftSize) {
        root->left = c_sequence_remove_at (root->left, root, index, removed);
    } else if (index > leftSize) {
        root->right = c_sequence_remove_at (root->right, root, index - leftSize - 1, removed);
    } else {
        *removed = root;
        return c_sequence_join_nodes (root->left, root->right, parent);
    }
    root = c_sequence_rebalance (root);
    root->parent = parent;
    return root;
}

static void c_sequence_destroy_nodes (CSequence* sequence, CSequenceNode* node)
{
    if (node == NULL) {
        return;
    }
    c_sequence_destroy_nodes (sequence, node->left);
    c_sequence_destroy_nodes (sequence, node->right);
    if (sequence->destroy != NULL) {
        sequence->destroy (node->value);
    }
    c_free (node);
}

CSequence* c_sequence_new (CDestroyNotify destroy)
{
    CSequence* sequence = (CSequence*)c_calloc (1, sizeof (*sequence));

    if (sequence != NULL) {
        sequence->destroy = destroy;
    }
    return sequence;
}

void c_sequence_free (CSequence* sequence)
{
    if (sequence == NULL) {
        return;
    }
    c_sequence_destroy_nodes (sequence, sequence->root);
    c_free (sequence);
}

size_t c_sequence_size (const CSequence* sequence)
{
    if (sequence == NULL) {
        errno = EINVAL;
        return 0;
    }
    return sequence->size;
}

bool c_sequence_is_empty (const CSequence* sequence)
{
    if (sequence == NULL) {
        errno = EINVAL;
        return false;
    }
    return sequence->size == 0;
}

void c_sequence_clear (CSequence* sequence)
{
    CSequenceNode* root;

    if (sequence == NULL) {
        errno = EINVAL;
        return;
    }
    root = sequence->root;
    sequence->root = NULL;
    sequence->size = 0;
    ++sequence->version;
    c_sequence_destroy_nodes (sequence, root);
}

int c_sequence_insert_internal (CSequence* sequence, size_t index, void* value, CSequenceNode** inserted)
{
    CSequenceNode* node;

    if (sequence == NULL || index > sequence->size) {
        errno = EINVAL;
        return -1;
    }
    if (sequence->size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    node = (CSequenceNode*)c_malloc (sizeof (*node));
    if (node == NULL) {
        return -1;
    }
    node->value = value;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;
    node->height = 1;
    node->subtreeSize = 1;
    sequence->root = c_sequence_insert_node (sequence->root, NULL, index, node);
    ++sequence->size;
    ++sequence->version;
    if (inserted != NULL) {
        *inserted = node;
    }
    return 0;
}

int c_sequence_append (CSequence* sequence, void* value)
{
    if (sequence == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_sequence_insert_internal (sequence, sequence->size, value, NULL);
}

int c_sequence_prepend (CSequence* sequence, void* value)
{
    return c_sequence_insert_internal (sequence, 0, value, NULL);
}

int c_sequence_insert (CSequence* sequence, size_t index, void* value)
{
    return c_sequence_insert_internal (sequence, index, value, NULL);
}

CSequenceNode* c_sequence_node_at_internal (const CSequence* sequence, size_t index)
{
    CSequenceNode* node;

    if (sequence == NULL || index >= sequence->size) {
        return NULL;
    }
    node = sequence->root;
    while (node != NULL) {
        size_t leftSize = c_sequence_node_size (node->left);

        if (index < leftSize) {
            node = node->left;
        } else if (index > leftSize) {
            index -= leftSize + 1;
            node = node->right;
        } else {
            return node;
        }
    }
    return NULL;
}

bool c_sequence_get (const CSequence* sequence, size_t index, void** value)
{
    CSequenceNode* node;

    if (sequence == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_sequence_node_at_internal (sequence, index);
    if (node == NULL) {
        return false;
    }
    if (value != NULL) {
        *value = node->value;
    }
    return true;
}

int c_sequence_replace (CSequence* sequence, size_t index, void* value)
{
    CSequenceNode* node;
    void*          oldValue;

    if (sequence == NULL || index >= sequence->size) {
        errno = EINVAL;
        return -1;
    }
    node = c_sequence_node_at_internal (sequence, index);
    oldValue = node->value;
    node->value = value;
    ++sequence->version;
    if (sequence->destroy != NULL && oldValue != value) {
        sequence->destroy (oldValue);
    }
    return 0;
}

void c_sequence_remove_node_internal (CSequence* sequence, CSequenceNode* node, bool destroy, void** value)
{
    size_t index = c_sequence_node_position_internal (node);

    sequence->root = c_sequence_remove_at (sequence->root, NULL, index, &node);
    --sequence->size;
    ++sequence->version;
    if (value != NULL) {
        *value = node->value;
    }
    if (destroy && sequence->destroy != NULL) {
        sequence->destroy (node->value);
    }
    c_free (node);
}

static void c_sequence_node_reset_detached (CSequenceNode* node)
{
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;
    node->height = 1;
    node->subtreeSize = 1;
}

int c_sequence_move_node_internal (CSequence* destination, size_t destinationIndex, CSequence* source,
                                   CSequenceNode* node, CSequenceNode** moved)
{
    CSequenceNode* detached = NULL;
    size_t         sourceIndex;

    if (destination == NULL || source == NULL || node == NULL || destination->destroy != source->destroy ||
        destinationIndex > destination->size) {
        errno = EINVAL;
        return -1;
    }
    sourceIndex = c_sequence_node_position_internal (node);
    if (destination == source) {
        if (destinationIndex == sourceIndex || destinationIndex == sourceIndex + 1u) {
            if (moved != NULL) {
                *moved = node;
            }
            return 0;
        }
        source->root = c_sequence_remove_at (source->root, NULL, sourceIndex, &detached);
        if (destinationIndex > sourceIndex) {
            --destinationIndex;
        }
        c_sequence_node_reset_detached (detached);
        source->root = c_sequence_insert_node (source->root, NULL, destinationIndex, detached);
        ++source->version;
        if (moved != NULL) {
            *moved = detached;
        }
        return 0;
    }
    source->root = c_sequence_remove_at (source->root, NULL, sourceIndex, &detached);
    --source->size;
    ++source->version;
    c_sequence_node_reset_detached (detached);
    destination->root = c_sequence_insert_node (destination->root, NULL, destinationIndex, detached);
    ++destination->size;
    ++destination->version;
    if (moved != NULL) {
        *moved = detached;
    }
    return 0;
}

bool c_sequence_remove (CSequence* sequence, size_t index)
{
    CSequenceNode* node;

    if (sequence == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_sequence_node_at_internal (sequence, index);
    if (node == NULL) {
        return false;
    }
    c_sequence_remove_node_internal (sequence, node, true, NULL);
    return true;
}

bool c_sequence_steal (CSequence* sequence, size_t index, void** value)
{
    CSequenceNode* node;

    if (sequence == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_sequence_node_at_internal (sequence, index);
    if (node == NULL) {
        return false;
    }
    c_sequence_remove_node_internal (sequence, node, false, value);
    return true;
}

bool c_sequence_visit (const CSequence* sequence, CVisitFunc visit, void* userData)
{
    CSequenceNode* node;

    if (sequence == NULL || visit == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_sequence_node_first_internal (sequence);
    while (node != NULL) {
        visit (node->value, userData);
        node = c_sequence_node_next_internal (node);
    }
    return true;
}

static bool c_sequence_valid_range (const CSequence* sequence, size_t index, size_t count)
{
    return sequence != NULL && index <= sequence->size && count <= sequence->size - index;
}

static void c_sequence_destroy_detached (CSequence* sequence, CSequenceNode* root)
{
    c_sequence_destroy_nodes (sequence, root);
}

int c_sequence_remove_range (CSequence* sequence, size_t index, size_t count)
{
    CSequenceNode *left, *middle, *right;

    if (!c_sequence_valid_range (sequence, index, count)) {
        errno = EINVAL;
        return -1;
    }
    if (count == 0)
        return 0;
    c_sequence_split_nodes (sequence->root, index, &left, &right);
    c_sequence_split_nodes (right, count, &middle, &right);
    sequence->root = c_sequence_join_nodes (left, right, NULL);
    sequence->size -= count;
    ++sequence->version;
    c_sequence_destroy_detached (sequence, middle);
    return 0;
}

int c_sequence_move_range (CSequence* destination, size_t destinationIndex, CSequence* source, size_t sourceIndex,
                           size_t count)
{
    CSequenceNode *left, *middle, *right, *before, *after;

    if (!c_sequence_valid_range (source, sourceIndex, count) || destination == NULL ||
        destinationIndex > destination->size || destination->destroy != source->destroy) {
        errno = EINVAL;
        return -1;
    }
    if (count == 0)
        return 0;
    if (destination == source) {
        if (destinationIndex > source->size - count) {
            errno = EINVAL;
            return -1;
        }
        c_sequence_split_nodes (source->root, sourceIndex, &left, &right);
        c_sequence_split_nodes (right, count, &middle, &right);
        source->root = c_sequence_join_nodes (left, right, NULL);
        c_sequence_split_nodes (source->root, destinationIndex, &before, &after);
        source->root = c_sequence_join_nodes (c_sequence_join_nodes (before, middle, NULL), after, NULL);
        ++source->version;
        return 0;
    }
    c_sequence_split_nodes (source->root, sourceIndex, &left, &right);
    c_sequence_split_nodes (right, count, &middle, &right);
    source->root = c_sequence_join_nodes (left, right, NULL);
    source->size -= count;
    ++source->version;
    c_sequence_split_nodes (destination->root, destinationIndex, &before, &after);
    destination->root = c_sequence_join_nodes (c_sequence_join_nodes (before, middle, NULL), after, NULL);
    destination->size += count;
    ++destination->version;
    return 0;
}

int c_sequence_swap (CSequence* sequence, size_t leftIndex, size_t rightIndex)
{
    CSequenceNode *left, *right;
    void*          value;

    if (sequence == NULL || leftIndex >= sequence->size || rightIndex >= sequence->size) {
        errno = EINVAL;
        return -1;
    }
    if (leftIndex == rightIndex)
        return 0;
    left = c_sequence_node_at_internal (sequence, leftIndex);
    right = c_sequence_node_at_internal (sequence, rightIndex);
    value = left->value;
    left->value = right->value;
    right->value = value;
    ++sequence->version;
    return 0;
}

static void c_sequence_inorder_values (CSequenceNode* node, void** values, size_t* index)
{
    if (node == NULL)
        return;
    c_sequence_inorder_values (node->left, values, index);
    values[(*index)++] = node->value;
    c_sequence_inorder_values (node->right, values, index);
}

static void c_sequence_assign_inorder (CSequenceNode* node, void** values, size_t* index)
{
    if (node == NULL)
        return;
    c_sequence_assign_inorder (node->left, values, index);
    node->value = values[(*index)++];
    c_sequence_assign_inorder (node->right, values, index);
}

int c_sequence_sort (CSequence* sequence, CCompareFunc compare)
{
    void **source, **work, **swap;
    size_t bytes, index, width;

    if (sequence == NULL || compare == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (sequence->size < 2)
        return 0;
    if (c_size_multiply_checked (sequence->size, sizeof (*source), &bytes) != 0)
        return -1;
    source = (void**)c_malloc (bytes);
    work = (void**)c_malloc (bytes);
    if (source == NULL || work == NULL) {
        c_free (source);
        c_free (work);
        return -1;
    }
    index = 0;
    c_sequence_inorder_values (sequence->root, source, &index);
    for (width = 1; width < sequence->size; width *= 2u) {
        size_t start;

        for (start = 0; start < sequence->size; start += width * 2u) {
            size_t middle = start + (width < sequence->size - start ? width : sequence->size - start);
            size_t end = start + (width * 2u < sequence->size - start ? width * 2u : sequence->size - start);
            size_t left = start, right = middle, output = start;

            while (left < middle && right < end)
                work[output++] = compare (source[left], source[right]) <= 0 ? source[left++] : source[right++];
            while (left < middle)
                work[output++] = source[left++];
            while (right < end)
                work[output++] = source[right++];
        }
        swap = source;
        source = work;
        work = swap;
        if (width > sequence->size / 2u)
            break;
    }
    index = 0;
    c_sequence_assign_inorder (sequence->root, source, &index);
    ++sequence->version;
    c_free (source);
    c_free (work);
    return 0;
}

static int c_sequence_bound (const CSequence* sequence, const void* lookupValue, CCompareFunc compare, size_t* index,
                             bool upper)
{
    size_t low = 0;
    size_t high;

    if (sequence == NULL || compare == NULL || index == NULL) {
        errno = EINVAL;
        return -1;
    }
    high = sequence->size;
    while (low < high) {
        size_t middle = low + (high - low) / 2u;
        void*  value = NULL;

        (void)c_sequence_get (sequence, middle, &value);
        if (compare (value, lookupValue) < 0 || (upper && compare (value, lookupValue) == 0))
            low = middle + 1u;
        else
            high = middle;
    }
    *index = low;
    return 0;
}

int c_sequence_lower_bound (const CSequence* sequence, const void* lookupValue, CCompareFunc compare, size_t* index)
{
    return c_sequence_bound (sequence, lookupValue, compare, index, false);
}

int c_sequence_upper_bound (const CSequence* sequence, const void* lookupValue, CCompareFunc compare, size_t* index)
{
    return c_sequence_bound (sequence, lookupValue, compare, index, true);
}

int c_sequence_search (const CSequence* sequence, const void* lookupValue, CCompareFunc compare, size_t* index)
{
    return c_sequence_lower_bound (sequence, lookupValue, compare, index);
}

int c_sequence_lookup (const CSequence* sequence, const void* lookupValue, CCompareFunc compare, size_t* index,
                       bool* found)
{
    size_t position;

    if (found == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_sequence_lower_bound (sequence, lookupValue, compare, &position) != 0)
        return -1;
    *found = false;
    if (position < sequence->size) {
        void* value = NULL;

        (void)c_sequence_get (sequence, position, &value);
        if (compare (value, lookupValue) == 0)
            *found = true;
    }
    if (index != NULL)
        *index = position;
    return 0;
}

int c_sequence_range_midpoint (const CSequence* sequence, size_t begin, size_t end, size_t* midpoint)
{
    if (sequence == NULL || midpoint == NULL || begin > end || end > sequence->size) {
        errno = EINVAL;
        return -1;
    }
    *midpoint = begin + (end - begin) / 2u;
    return 0;
}

int c_sequence_insert_sorted (CSequence* sequence, void* value, CCompareFunc compare, size_t* index)
{
    size_t position;

    if (sequence == NULL || compare == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_sequence_upper_bound (sequence, value, compare, &position) != 0)
        return -1;
    if (c_sequence_insert_internal (sequence, position, value, NULL) != 0)
        return -1;
    if (index != NULL)
        *index = position;
    return 0;
}

CSequenceNode* c_sequence_node_first_internal (const CSequence* sequence)
{
    CSequenceNode* node = sequence->root;

    while (node != NULL && node->left != NULL) {
        node = node->left;
    }
    return node;
}

CSequenceNode* c_sequence_node_last_internal (const CSequence* sequence)
{
    CSequenceNode* node = sequence->root;

    while (node != NULL && node->right != NULL) {
        node = node->right;
    }
    return node;
}

CSequenceNode* c_sequence_node_next_internal (const CSequenceNode* node)
{
    const CSequenceNode* child;

    if (node == NULL) {
        return NULL;
    }
    if (node->right != NULL) {
        CSequenceNode* next = node->right;

        while (next->left != NULL) {
            next = next->left;
        }
        return next;
    }
    child = node;
    node = node->parent;
    while (node != NULL && node->right == child) {
        child = node;
        node = node->parent;
    }
    return (CSequenceNode*)node;
}

CSequenceNode* c_sequence_node_previous_internal (const CSequenceNode* node)
{
    const CSequenceNode* child;

    if (node == NULL) {
        return NULL;
    }
    if (node->left != NULL) {
        CSequenceNode* previous = node->left;

        while (previous->right != NULL) {
            previous = previous->right;
        }
        return previous;
    }
    child = node;
    node = node->parent;
    while (node != NULL && node->left == child) {
        child = node;
        node = node->parent;
    }
    return (CSequenceNode*)node;
}

size_t c_sequence_node_position_internal (const CSequenceNode* node)
{
    size_t position = c_sequence_node_size (node->left);

    while (node->parent != NULL) {
        if (node == node->parent->right) {
            position += c_sequence_node_size (node->parent->left) + 1;
        }
        node = node->parent;
    }
    return position;
}
