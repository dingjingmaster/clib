#include "node-private.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>

static bool c_node_is_detached (const CNode* node)
{
    return node->parent == NULL && node->previous == NULL && node->next == NULL;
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
