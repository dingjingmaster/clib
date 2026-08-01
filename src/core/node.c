#include "node-private.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>

static bool c_node_is_detached (const CNode* node)
{
    return node->parent == NULL && node->previous == NULL && node->next == NULL;
}

static bool c_node_selected (const CNode* node, CNodeTraverseFlags flags)
{
    bool isLeaf = node->firstChild == NULL;

    return (isLeaf && (flags & C_NODE_TRAVERSE_LEAVES) != 0) || (!isLeaf && (flags & C_NODE_TRAVERSE_NON_LEAVES) != 0);
}

static void c_node_destroy_children (CNode* node)
{
    CNode* child = node->firstChild;

    while (child != NULL) {
        CNode* next = child->next;

        c_node_free (child);
        child = next;
    }
    node->firstChild = NULL;
    node->lastChild = NULL;
}

CNode* c_node_new (void* data, CDestroyNotify destroy)
{
    CNode* node = (CNode*)c_calloc (1, sizeof (*node));

    if (node != NULL) {
        node->data = data;
        node->destroy = destroy;
    }
    return node;
}

void c_node_free (CNode* node)
{
    if (node == NULL)
        return;
    c_node_unlink (node);
    c_node_destroy_children (node);
    if (node->destroy != NULL)
        node->destroy (node->data);
    c_free (node);
}

bool c_node_data (const CNode* node, void** data)
{
    if (node == NULL || data == NULL) {
        errno = EINVAL;
        return false;
    }
    *data = node->data;
    return true;
}

int c_node_set_data (CNode* node, void* data, CDestroyNotify destroy)
{
    void*          oldData;
    CDestroyNotify oldDestroy;

    if (node == NULL) {
        errno = EINVAL;
        return -1;
    }
    oldData = node->data;
    oldDestroy = node->destroy;
    node->data = data;
    node->destroy = destroy;
    if (oldDestroy != NULL && oldData != data)
        oldDestroy (oldData);
    return 0;
}

CNode* c_node_parent (const CNode* node)
{
    if (node == NULL)
        errno = EINVAL;
    return node == NULL ? NULL : node->parent;
}

CNode* c_node_root (CNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    while (node->parent != NULL)
        node = node->parent;
    return node;
}

CNode* c_node_first_child (CNode* node)
{
    if (node == NULL)
        errno = EINVAL;
    return node == NULL ? NULL : node->firstChild;
}

CNode* c_node_next (CNode* node)
{
    if (node == NULL)
        errno = EINVAL;
    return node == NULL ? NULL : node->next;
}

CNode* c_node_previous (CNode* node)
{
    if (node == NULL)
        errno = EINVAL;
    return node == NULL ? NULL : node->previous;
}

static CNode* c_node_child_at (CNode* parent, size_t position)
{
    CNode* child = parent->firstChild;

    while (child != NULL && position != 0) {
        child = child->next;
        --position;
    }
    return child;
}

int c_node_insert (CNode* parent, size_t position, CNode* node)
{
    CNode* sibling;
    size_t childCount;

    if (parent == NULL || node == NULL || parent == node || !c_node_is_detached (node) ||
        c_node_is_ancestor (node, parent)) {
        errno = EINVAL;
        return -1;
    }
    childCount = c_node_n_children (parent);
    if (position > childCount) {
        errno = EINVAL;
        return -1;
    }
    sibling = c_node_child_at (parent, position);
    if (sibling == NULL) {
        node->previous = parent->lastChild;
        if (parent->lastChild != NULL)
            parent->lastChild->next = node;
        else
            parent->firstChild = node;
        parent->lastChild = node;
    } else {
        node->next = sibling;
        node->previous = sibling->previous;
        if (sibling->previous != NULL)
            sibling->previous->next = node;
        else
            parent->firstChild = node;
        sibling->previous = node;
    }
    node->parent = parent;
    return 0;
}

int c_node_append (CNode* parent, CNode* node)
{
    if (parent == NULL || node == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_node_insert (parent, c_node_n_children (parent), node);
}

int c_node_prepend (CNode* parent, CNode* node)
{
    return c_node_insert (parent, 0, node);
}

int c_node_unlink (CNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (node->parent == NULL)
        return 0;
    if (node->previous != NULL)
        node->previous->next = node->next;
    else
        node->parent->firstChild = node->next;
    if (node->next != NULL)
        node->next->previous = node->previous;
    else
        node->parent->lastChild = node->previous;
    node->parent = NULL;
    node->previous = NULL;
    node->next = NULL;
    return 0;
}

size_t c_node_n_children (const CNode* node)
{
    const CNode* child;
    size_t       count = 0;

    if (node == NULL) {
        errno = EINVAL;
        return 0;
    }
    child = node->firstChild;
    while (child != NULL) {
        ++count;
        child = child->next;
    }
    return count;
}

CNode* c_node_nth_child (CNode* node, size_t index)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_node_child_at (node, index);
}

size_t c_node_child_position (const CNode* node)
{
    size_t position = 0;

    if (node == NULL) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    while (node->previous != NULL) {
        ++position;
        node = node->previous;
    }
    return position;
}

bool c_node_is_ancestor (const CNode* ancestor, const CNode* node)
{
    if (ancestor == NULL || node == NULL) {
        errno = EINVAL;
        return false;
    }
    node = node->parent;
    while (node != NULL) {
        if (node == ancestor)
            return true;
        node = node->parent;
    }
    return false;
}

size_t c_node_depth (const CNode* node)
{
    size_t depth = 0;

    if (node == NULL) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    while (node->parent != NULL) {
        ++depth;
        node = node->parent;
    }
    return depth;
}

static size_t c_node_count (const CNode* node, CNodeTraverseFlags flags)
{
    const CNode* child;
    size_t       count = c_node_selected (node, flags) ? 1u : 0u;

    child = node->firstChild;
    while (child != NULL) {
        count += c_node_count (child, flags);
        child = child->next;
    }
    return count;
}

size_t c_node_n_nodes (const CNode* node, CNodeTraverseFlags flags)
{
    if (node == NULL || flags == 0 || (flags & (CNodeTraverseFlags) ~(unsigned)C_NODE_TRAVERSE_ALL) != 0) {
        errno = EINVAL;
        return 0;
    }
    return c_node_count (node, flags);
}

static size_t c_node_max_depth_internal (const CNode* node)
{
    const CNode* child;
    size_t       maxDepth = 0;

    child = node->firstChild;
    while (child != NULL) {
        size_t childDepth = c_node_max_depth_internal (child) + 1u;

        if (childDepth > maxDepth)
            maxDepth = childDepth;
        child = child->next;
    }
    return maxDepth;
}

size_t c_node_max_depth (const CNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    return c_node_max_depth_internal (node);
}

static bool c_node_visit_recursive (CNode* node, CNodeTraverseType order, CNodeTraverseFlags flags, size_t depth,
                                    size_t maxDepth, CNodeTraverseFunc visit, void* userData)
{
    CNode* child;

    if (order == C_NODE_TRAVERSE_IN_ORDER) {
        child = node->firstChild;
        if (depth < maxDepth && child != NULL) {
            if (c_node_visit_recursive (child, order, flags, depth + 1u, maxDepth, visit, userData))
                return true;
            child = child->next;
        }
        if (c_node_selected (node, flags) && visit (node, userData))
            return true;
        while (depth < maxDepth && child != NULL) {
            if (c_node_visit_recursive (child, order, flags, depth + 1u, maxDepth, visit, userData))
                return true;
            child = child->next;
        }
        return false;
    }
    if (order == C_NODE_TRAVERSE_PRE_ORDER && c_node_selected (node, flags) && visit (node, userData))
        return true;
    if (depth < maxDepth) {
        child = node->firstChild;
        while (child != NULL) {
            if (c_node_visit_recursive (child, order, flags, depth + 1u, maxDepth, visit, userData))
                return true;
            child = child->next;
        }
    }
    if (order == C_NODE_TRAVERSE_POST_ORDER && c_node_selected (node, flags) && visit (node, userData))
        return true;
    return false;
}

int c_node_traverse (CNode* root, CNodeTraverseType order, CNodeTraverseFlags flags, size_t maxDepth,
                     CNodeTraverseFunc visit, void* userData)
{
    if (root == NULL || flags == 0 || (flags & (CNodeTraverseFlags) ~(unsigned)C_NODE_TRAVERSE_ALL) != 0 ||
        order > C_NODE_TRAVERSE_LEVEL_ORDER || visit == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (order == C_NODE_TRAVERSE_LEVEL_ORDER) {
        CNode** queue;
        size_t  count = c_node_count (root, C_NODE_TRAVERSE_ALL);
        size_t  head = 0;
        size_t  tail = 0;

        queue = (CNode**)c_malloc (count * sizeof (*queue));
        if (queue == NULL)
            return -1;
        queue[tail++] = root;
        while (head < tail) {
            CNode* node = queue[head++];
            size_t depth = c_node_depth (node);
            CNode* child;

            if (depth <= maxDepth && c_node_selected (node, flags) && visit (node, userData)) {
                c_free (queue);
                return 0;
            }
            if (depth < maxDepth) {
                child = node->firstChild;
                while (child != NULL) {
                    queue[tail++] = child;
                    child = child->next;
                }
            }
        }
        c_free (queue);
        return 0;
    }
    (void)c_node_visit_recursive (root, order, flags, 0, maxDepth, visit, userData);
    return 0;
}

static CNode* c_node_copy_internal (const CNode* node, CCopyFunc copy, void* userData)
{
    const CNode* child;
    CNode*       result;
    void*        data = node->data;

    if (copy != NULL && copy (node->data, &data, userData) != 0)
        return NULL;
    result = c_node_new (data, copy == NULL ? NULL : node->destroy);
    if (result == NULL) {
        if (copy != NULL && node->destroy != NULL)
            node->destroy (data);
        return NULL;
    }
    child = node->firstChild;
    while (child != NULL) {
        CNode* childCopy = c_node_copy_internal (child, copy, userData);

        if (childCopy == NULL || c_node_append (result, childCopy) != 0) {
            c_node_free (childCopy);
            c_node_free (result);
            return NULL;
        }
        child = child->next;
    }
    return result;
}

CNode* c_node_copy (const CNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_node_copy_internal (node, NULL, NULL);
}

CNode* c_node_copy_deep (const CNode* node, CCopyFunc copy, void* userData)
{
    if (node == NULL || copy == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_node_copy_internal (node, copy, userData);
}
