#include "sequence-private.h"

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
