#include "tree-iterator.h"

#include "tree-private.h"

#include <clib/memory.h>

#include <errno.h>

typedef enum
{
    C_TREE_ITERATOR_UNPOSITIONED,
    C_TREE_ITERATOR_CURRENT,
    C_TREE_ITERATOR_BEFORE,
    C_TREE_ITERATOR_AFTER,
    C_TREE_ITERATOR_REMOVED
} CTreeIteratorState;

struct _CTreeIterator
{
    CTree*             tree;
    CTreeNode*         current;
    CTreeNode*         previous;
    CTreeNode*         next;
    size_t             expectedVersion;
    CTreeIteratorState state;
};

static int c_tree_iterator_validate (const CTreeIterator* iterator)
{
    if (iterator == NULL || iterator->tree == NULL || iterator->expectedVersion != iterator->tree->version) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
static void c_tree_iterator_write_entry (const CTreeNode* node, void** key, void** value)
{
    if (key != NULL) {
        *key = node->key;
    }
    if (value != NULL) {
        *value = node->value;
    }
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
static int c_tree_iterator_position (CTreeIterator* iterator, CTreeNode* node, CTreeIteratorState emptyState,
                                     void** key, void** value, bool* hasEntry)
{
    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    iterator->current = node;
    iterator->previous = NULL;
    iterator->next = NULL;
    iterator->state = node == NULL ? emptyState : C_TREE_ITERATOR_CURRENT;
    *hasEntry = node != NULL;
    if (node != NULL) {
        c_tree_iterator_write_entry (node, key, value);
    }
    return 0;
}

static int c_tree_iterator_require_current (const CTreeIterator* iterator)
{
    if (c_tree_iterator_validate (iterator) != 0) {
        return -1;
    }
    if (iterator->state != C_TREE_ITERATOR_CURRENT || iterator->current == NULL) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

CTreeIterator* c_tree_iterator_new (CTree* tree)
{
    CTreeIterator* iterator;

    if (tree == NULL) {
        errno = EINVAL;
        return NULL;
    }
    iterator = (CTreeIterator*)c_calloc (1, sizeof (*iterator));
    if (iterator == NULL) {
        return NULL;
    }
    iterator->tree = tree;
    iterator->expectedVersion = tree->version;
    iterator->state = C_TREE_ITERATOR_UNPOSITIONED;
    return iterator;
}

void c_tree_iterator_free (CTreeIterator* iterator)
{
    c_free (iterator);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_first (CTreeIterator* iterator, void** key, void** value, bool* hasEntry)
{
    CTreeNode* node;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_node_first_internal (iterator->tree);
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_AFTER, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_last (CTreeIterator* iterator, void** key, void** value, bool* hasEntry)
{
    CTreeNode* node;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_node_last_internal (iterator->tree);
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_BEFORE, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_next (CTreeIterator* iterator, void** key, void** value, bool* hasEntry)
{
    CTreeNode* node = NULL;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (iterator->state == C_TREE_ITERATOR_UNPOSITIONED) {
        node = c_tree_node_first_internal (iterator->tree);
    } else if (iterator->state == C_TREE_ITERATOR_CURRENT) {
        node = c_tree_node_next_internal (iterator->current);
    } else if (iterator->state == C_TREE_ITERATOR_REMOVED) {
        node = iterator->next;
    }
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_AFTER, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_previous (CTreeIterator* iterator, void** key, void** value, bool* hasEntry)
{
    CTreeNode* node = NULL;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (iterator->state == C_TREE_ITERATOR_UNPOSITIONED) {
        node = c_tree_node_last_internal (iterator->tree);
    } else if (iterator->state == C_TREE_ITERATOR_CURRENT) {
        node = c_tree_node_previous_internal (iterator->current);
    } else if (iterator->state == C_TREE_ITERATOR_REMOVED) {
        node = iterator->previous;
    }
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_BEFORE, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_seek (CTreeIterator* iterator, const void* lookupKey, void** key, void** value, bool* hasEntry)
{
    CTreeNode* node;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_node_find_internal (iterator->tree, lookupKey);
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_UNPOSITIONED, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_lower_bound (CTreeIterator* iterator, const void* lookupKey, void** key, void** value,
                                 bool* hasEntry)
{
    CTreeNode* node;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_node_lower_bound_internal (iterator->tree, lookupKey);
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_AFTER, key, value, hasEntry);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_upper_bound (CTreeIterator* iterator, const void* lookupKey, void** key, void** value,
                                 bool* hasEntry)
{
    CTreeNode* node;

    if (c_tree_iterator_validate (iterator) != 0 || hasEntry == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_node_upper_bound_internal (iterator->tree, lookupKey);
    return c_tree_iterator_position (iterator, node, C_TREE_ITERATOR_AFTER, key, value, hasEntry);
}

// cppcheck-suppress constParameterPointer
/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired entry outputs. */
int c_tree_iterator_get (CTreeIterator* iterator, void** key, void** value)
{
    if (c_tree_iterator_require_current (iterator) != 0) {
        return -1;
    }
    c_tree_iterator_write_entry (iterator->current, key, value);
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired ownership outputs. */
static int c_tree_iterator_remove_internal (CTreeIterator* iterator, bool destroy, void** key, void** value)
{
    CTreeNode* current;

    if (c_tree_iterator_require_current (iterator) != 0) {
        return -1;
    }
    current = iterator->current;
    iterator->previous = c_tree_node_previous_internal (current);
    iterator->next = c_tree_node_next_internal (current);
    iterator->current = NULL;
    iterator->state = C_TREE_ITERATOR_REMOVED;
    c_tree_remove_node_internal (iterator->tree, current, destroy, key, value);
    iterator->expectedVersion = iterator->tree->version;
    return 0;
}

int c_tree_iterator_remove (CTreeIterator* iterator)
{
    return c_tree_iterator_remove_internal (iterator, true, NULL, NULL);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired ownership outputs. */
int c_tree_iterator_steal (CTreeIterator* iterator, void** key, void** value)
{
    return c_tree_iterator_remove_internal (iterator, false, key, value);
}

int c_tree_iterator_replace (CTreeIterator* iterator, void* value)
{
    void* oldValue;

    if (c_tree_iterator_require_current (iterator) != 0) {
        return -1;
    }
    oldValue = iterator->current->value;
    iterator->current->value = value;
    ++iterator->tree->version;
    iterator->expectedVersion = iterator->tree->version;
    if (iterator->tree->valueDestroy != NULL && oldValue != value) {
        iterator->tree->valueDestroy (oldValue);
    }
    return 0;
}
