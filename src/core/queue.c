#include "queue.h"

#include <clib/list.h>
#include <clib/memory.h>

#include <errno.h>

struct _CQueue
{
    CList* list;
};

static CListNode* c_queue_node_at (const CQueue* queue, size_t index)
{
    CListNode* node;
    size_t     size;
    size_t     position;

    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    size = c_list_size (queue->list);
    if (index >= size) {
        errno = ERANGE;
        return NULL;
    }
    if (index < size / 2) {
        node = c_list_front_node (queue->list);
        for (position = 0; position < index; ++position) {
            node = c_list_node_next (node);
        }
    } else {
        node = c_list_back_node (queue->list);
        for (position = size - 1; position > index; --position) {
            node = c_list_node_previous (node);
        }
    }
    return node;
}

CQueue* c_queue_new (CDestroyNotify destroy)
{
    CQueue* queue = (CQueue*)c_malloc (sizeof (*queue));
    if (queue == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    queue->list = c_list_new (destroy);
    if (queue->list == NULL) {
        c_free (queue);
        return NULL;
    }
    return queue;
}

void c_queue_free (CQueue* queue)
{
    if (queue != NULL) {
        c_list_free (queue->list);
        c_free (queue);
    }
}

size_t c_queue_size (const CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return 0;
    }
    return c_list_size (queue->list);
}

bool c_queue_is_empty (const CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return true;
    }
    return c_list_is_empty (queue->list);
}

void c_queue_clear (CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return;
    }
    c_list_clear (queue->list);
}

CQueue* c_queue_copy (const CQueue* queue, CCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    CQueue* result;
    CList*  list;
    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    list = c_list_copy (queue->list, copy, userData, destroy);
    if (list == NULL) {
        return NULL;
    }
    result = (CQueue*)c_malloc (sizeof (*result));
    if (result == NULL) {
        c_list_free (list);
        errno = ENOMEM;
        return NULL;
    }
    result->list = list;
    return result;
}

void c_queue_visit (CQueue* queue, CVisitFunc visit, void* userData)
{
    if (queue == NULL) {
        errno = EINVAL;
        return;
    }
    c_list_visit (queue->list, visit, userData);
}

int c_queue_push_front (CQueue* queue, void* value)
{
    if (queue == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_list_push_front (queue->list, value);
}

int c_queue_push_back (CQueue* queue, void* value)
{
    if (queue == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_list_push_back (queue->list, value);
}

int c_queue_push_at (CQueue* queue, size_t index, void* value)
{
    size_t size;
    if (queue == NULL) {
        errno = EINVAL;
        return -1;
    }
    size = c_list_size (queue->list);
    if (index > size) {
        errno = ERANGE;
        return -1;
    }
    if (index == size) {
        return c_list_push_back (queue->list, value);
    }
    return c_list_insert_before (queue->list, c_queue_node_at (queue, index), value);
}

void* c_queue_peek_front (const CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_list_front (queue->list);
}

void* c_queue_peek_back (const CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_list_back (queue->list);
}

void* c_queue_peek_at (const CQueue* queue, size_t index)
{
    const CListNode* node = c_queue_node_at (queue, index);
    return node == NULL ? NULL : c_list_node_data (node);
}

void* c_queue_pop_front (CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_list_pop_front (queue->list);
}

void* c_queue_pop_back (CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_list_pop_back (queue->list);
}

void* c_queue_pop_at (CQueue* queue, size_t index)
{
    CListNode* node = c_queue_node_at (queue, index);
    return node == NULL ? NULL : c_list_steal_node (queue->list, node);
}

int c_queue_drop_at (CQueue* queue, size_t index)
{
    CListNode* node = c_queue_node_at (queue, index);
    return node == NULL ? -1 : c_list_remove_node (queue->list, node);
}

int c_queue_drop_front (CQueue* queue)
{
    return c_queue_drop_at (queue, 0);
}

int c_queue_drop_back (CQueue* queue)
{
    size_t size;
    if (queue == NULL) {
        errno = EINVAL;
        return -1;
    }
    size = c_list_size (queue->list);
    if (size == 0) {
        errno = ERANGE;
        return -1;
    }
    return c_queue_drop_at (queue, size - 1);
}

bool c_queue_find (const CQueue* queue, const void* value, size_t* index)
{
    const CListNode* node;
    size_t           position = 0;
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_list_front_node (queue->list);
    while (node != NULL) {
        if (c_list_node_data (node) == value) {
            if (index != NULL) {
                *index = position;
            }
            return true;
        }
        node = c_list_node_next (node);
        ++position;
    }
    return false;
}

bool c_queue_find_with (const CQueue* queue, const void* value, CEqualFunc equal, size_t* index)
{
    const CListNode* node;
    size_t           position = 0;
    if (queue == NULL || equal == NULL) {
        errno = EINVAL;
        return false;
    }
    node = c_list_front_node (queue->list);
    while (node != NULL) {
        if (equal (c_list_node_data (node), value)) {
            if (index != NULL) {
                *index = position;
            }
            return true;
        }
        node = c_list_node_next (node);
        ++position;
    }
    return false;
}

bool c_queue_remove (CQueue* queue, const void* value)
{
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_list_remove (queue->list, value);
}

size_t c_queue_remove_all (CQueue* queue, const void* value)
{
    if (queue == NULL) {
        errno = EINVAL;
        return 0;
    }
    return c_list_remove_all (queue->list, value);
}

void c_queue_reverse (CQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return;
    }
    c_list_reverse (queue->list);
}
