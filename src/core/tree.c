#include "tree-private.h"

#include <clib/memory.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>

static size_t c_tree_node_height (const CTreeNode* node)
{
    return node == NULL ? 0 : node->height;
}

static void c_tree_node_update_height (CTreeNode* node)
{
    size_t leftHeight = c_tree_node_height (node->left);
    size_t rightHeight = c_tree_node_height (node->right);

    node->height = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
}

static int c_tree_node_balance_factor (const CTreeNode* node)
{
    size_t leftHeight = c_tree_node_height (node->left);
    size_t rightHeight = c_tree_node_height (node->right);

    if (leftHeight > rightHeight) {
        return leftHeight - rightHeight > (size_t)INT_MAX ? INT_MAX : (int)(leftHeight - rightHeight);
    }
    return rightHeight - leftHeight > (size_t)INT_MAX ? INT_MIN : -(int)(rightHeight - leftHeight);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): old and new child form a replacement pair. */
static void c_tree_replace_child (CTree* tree, CTreeNode* parent, const CTreeNode* oldChild, CTreeNode* newChild)
{
    if (parent == NULL) {
        tree->root = newChild;
    } else if (parent->left == oldChild) {
        parent->left = newChild;
    } else {
        parent->right = newChild;
    }
    if (newChild != NULL) {
        newChild->parent = parent;
    }
}

static CTreeNode* c_tree_rotate_left (CTree* tree, CTreeNode* node)
{
    CTreeNode* right = node->right;
    CTreeNode* parent = node->parent;

    node->right = right->left;
    if (node->right != NULL) {
        node->right->parent = node;
    }
    right->left = node;
    node->parent = right;
    c_tree_replace_child (tree, parent, node, right);
    c_tree_node_update_height (node);
    c_tree_node_update_height (right);
    return right;
}

static CTreeNode* c_tree_rotate_right (CTree* tree, CTreeNode* node)
{
    CTreeNode* left = node->left;
    CTreeNode* parent = node->parent;

    node->left = left->right;
    if (node->left != NULL) {
        node->left->parent = node;
    }
    left->right = node;
    node->parent = left;
    c_tree_replace_child (tree, parent, node, left);
    c_tree_node_update_height (node);
    c_tree_node_update_height (left);
    return left;
}

static void c_tree_rebalance_from (CTree* tree, CTreeNode* node)
{
    while (node != NULL) {
        int balance;

        c_tree_node_update_height (node);
        balance = c_tree_node_balance_factor (node);
        if (balance > 1) {
            if (c_tree_node_balance_factor (node->left) < 0) {
                c_tree_rotate_left (tree, node->left);
            }
            node = c_tree_rotate_right (tree, node);
        } else if (balance < -1) {
            if (c_tree_node_balance_factor (node->right) > 0) {
                c_tree_rotate_right (tree, node->right);
            }
            node = c_tree_rotate_left (tree, node);
        }
        node = node->parent;
    }
}

static CTreeNode* c_tree_find_node (const CTree* tree, const void* key, CTreeNode** parent, int* order)
{
    CTreeNode* node = tree->root;
    CTreeNode* previous = NULL;
    int        comparison = 0;

    while (node != NULL) {
        comparison = tree->compare (key, node->key);
        if (comparison == 0) {
            break;
        }
        previous = node;
        node = comparison < 0 ? node->left : node->right;
    }
    if (parent != NULL) {
        *parent = previous;
    }
    if (order != NULL) {
        *order = comparison;
    }
    return node;
}

static void c_tree_destroy_nodes (CTree* tree, CTreeNode* node)
{
    if (node == NULL) {
        return;
    }
    c_tree_destroy_nodes (tree, node->left);
    c_tree_destroy_nodes (tree, node->right);
    if (tree->keyDestroy != NULL) {
        tree->keyDestroy (node->key);
    }
    if (tree->valueDestroy != NULL) {
        tree->valueDestroy (node->value);
    }
    c_free (node);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are an intentional entry tuple. */
static int c_tree_set (CTree* tree, void* key, void* value, bool replaceKey, bool* inserted)
{
    CTreeNode* node;
    CTreeNode* parent;
    int        order;

    if (tree == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_tree_find_node (tree, key, &parent, &order);
    if (node != NULL) {
        void* destroyedKey = replaceKey ? node->key : key;
        void* destroyedValue = node->value;
        if (replaceKey) {
            node->key = key;
        }
        node->value = value;
        ++tree->version;
        if (inserted != NULL) {
            *inserted = false;
        }
        if (tree->keyDestroy != NULL && destroyedKey != node->key) {
            tree->keyDestroy (destroyedKey);
        }
        if (tree->valueDestroy != NULL && destroyedValue != node->value) {
            tree->valueDestroy (destroyedValue);
        }
        return 0;
    }
    if (tree->size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    node = (CTreeNode*)c_malloc (sizeof (*node));
    if (node == NULL) {
        return -1;
    }
    node->key = key;
    node->value = value;
    node->parent = parent;
    node->left = NULL;
    node->right = NULL;
    node->height = 1;
    if (parent == NULL) {
        tree->root = node;
    } else if (order < 0) {
        parent->left = node;
    } else {
        parent->right = node;
    }
    ++tree->size;
    ++tree->version;
    if (inserted != NULL) {
        *inserted = true;
    }
    c_tree_rebalance_from (tree, parent);
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public key/value destructor order. */
CTree* c_tree_new (CCompareFunc compare, CDestroyNotify keyDestroy, CDestroyNotify valueDestroy)
{
    CTree* tree;

    if (compare == NULL) {
        errno = EINVAL;
        return NULL;
    }
    tree = (CTree*)c_calloc (1, sizeof (*tree));
    if (tree == NULL) {
        return NULL;
    }
    tree->compare = compare;
    tree->keyDestroy = keyDestroy;
    tree->valueDestroy = valueDestroy;
    return tree;
}

void c_tree_free (CTree* tree)
{
    if (tree == NULL) {
        return;
    }
    c_tree_destroy_nodes (tree, tree->root);
    c_free (tree);
}

size_t c_tree_size (const CTree* tree)
{
    if (tree == NULL) {
        errno = EINVAL;
        return 0;
    }
    return tree->size;
}

bool c_tree_is_empty (const CTree* tree)
{
    if (tree == NULL) {
        errno = EINVAL;
        return false;
    }
    return tree->size == 0;
}

size_t c_tree_height (const CTree* tree)
{
    if (tree == NULL) {
        errno = EINVAL;
        return 0;
    }
    return c_tree_node_height (tree->root);
}

void c_tree_clear (CTree* tree)
{
    CTreeNode* root;

    if (tree == NULL) {
        errno = EINVAL;
        return;
    }
    root = tree->root;
    tree->root = NULL;
    tree->size = 0;
    ++tree->version;
    c_tree_destroy_nodes (tree, root);
}

int c_tree_insert (CTree* tree, void* key, void* value, bool* inserted)
{
    return c_tree_set (tree, key, value, false, inserted);
}

int c_tree_replace (CTree* tree, void* key, void* value, bool* inserted)
{
    return c_tree_set (tree, key, value, true, inserted);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): key and value are paired lookup outputs. */
bool c_tree_lookup (const CTree* tree, const void* lookupKey, void** storedKey, void** value)
{
    CTreeNode* node;

    if (tree == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_tree_find_node (tree, lookupKey, NULL, NULL);
    if (node == NULL) {
        return false;
    }
    if (storedKey != NULL) {
        *storedKey = node->key;
    }
    if (value != NULL) {
        *value = node->value;
    }
    return true;
}

bool c_tree_contains (const CTree* tree, const void* lookupKey)
{
    return c_tree_lookup (tree, lookupKey, NULL, NULL);
}
