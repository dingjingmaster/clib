#include "list.h"

#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdlib.h>

struct _CListNode
{
    void*      data;
    CListNode* previous;
    CListNode* next;
    CList*     owner;
};

struct _CList
{
    CListNode*     head;
    CListNode*     tail;
    size_t         size;
    CDestroyNotify destroy;
    CRefCount      refCount;
};

static CListNode* c_list_node_new (CList* list, void* value)
{
    CListNode* node = (CListNode*)c_malloc (sizeof (*node));
    if (node == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    node->data = value;
    node->previous = NULL;
    node->next = NULL;
    node->owner = list;
    return node;
}

CList* c_list_new (CDestroyNotify destroy)
{
    CList* list = (CList*)c_calloc (1, sizeof (*list));
    if (list == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    list->destroy = destroy;
    c_ref_count_init (&list->refCount);
    return list;
}

void c_list_clear (CList* list)
{
    CListNode* node;
    if (list == NULL) {
        errno = EINVAL;
        return;
    }
    node = list->head;
    while (node != NULL) {
        CListNode* next = node->next;
        if (list->destroy != NULL) {
            list->destroy (node->data);
        }
        c_free (node);
        node = next;
    }
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

void c_list_free (CList* list)
{
    c_list_unref (list);
}

CList* c_list_ref (CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&list->refCount);
    return list;
}

void c_list_unref (CList* list)
{
    if (list == NULL)
        return;
    if (!c_ref_count_dec (&list->refCount))
        return;
    c_list_clear (list);
    c_free (list);
}

size_t c_list_size (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return 0;
    }
    return list->size;
}

bool c_list_is_empty (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return true;
    }
    return list->size == 0;
}

void* c_list_front (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->head == NULL ? NULL : list->head->data;
}

void* c_list_back (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->tail == NULL ? NULL : list->tail->data;
}

CListNode* c_list_front_node (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->head;
}

CListNode* c_list_back_node (const CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->tail;
}

CListNode* c_list_node_next (const CListNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return node->next;
}

CListNode* c_list_node_previous (const CListNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return node->previous;
}

void* c_list_node_data (const CListNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return node->data;
}

int c_list_push_front (CList* list, void* value)
{
    CListNode* node;
    if (list == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_list_node_new (list, value);
    if (node == NULL) {
        return -1;
    }
    node->next = list->head;
    if (list->head != NULL) {
        list->head->previous = node;
    } else {
        list->tail = node;
    }
    list->head = node;
    ++list->size;
    return 0;
}

int c_list_push_back (CList* list, void* value)
{
    CListNode* node;
    if (list == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_list_node_new (list, value);
    if (node == NULL) {
        return -1;
    }
    node->previous = list->tail;
    if (list->tail != NULL) {
        list->tail->next = node;
    } else {
        list->head = node;
    }
    list->tail = node;
    ++list->size;
    return 0;
}

int c_list_insert_before (CList* list, CListNode* node, void* value)
{
    CListNode* inserted;
    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return -1;
    }
    inserted = c_list_node_new (list, value);
    if (inserted == NULL) {
        return -1;
    }
    inserted->previous = node->previous;
    inserted->next = node;
    if (node->previous != NULL) {
        node->previous->next = inserted;
    } else {
        list->head = inserted;
    }
    node->previous = inserted;
    ++list->size;
    return 0;
}

int c_list_insert_after (CList* list, CListNode* node, void* value)
{
    CListNode* inserted;
    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return -1;
    }
    inserted = c_list_node_new (list, value);
    if (inserted == NULL) {
        return -1;
    }
    inserted->previous = node;
    inserted->next = node->next;
    if (node->next != NULL) {
        node->next->previous = inserted;
    } else {
        list->tail = inserted;
    }
    node->next = inserted;
    ++list->size;
    return 0;
}

void* c_list_steal_node (CList* list, CListNode* node)
{
    void* value;
    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return NULL;
    }
    if (node->previous != NULL) {
        node->previous->next = node->next;
    } else {
        list->head = node->next;
    }
    if (node->next != NULL) {
        node->next->previous = node->previous;
    } else {
        list->tail = node->previous;
    }
    --list->size;
    value = node->data;
    c_free (node);
    return value;
}

void* c_list_pop_front (CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->head == NULL ? NULL : c_list_steal_node (list, list->head);
}

void* c_list_pop_back (CList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->tail == NULL ? NULL : c_list_steal_node (list, list->tail);
}

int c_list_remove_node (CList* list, CListNode* node)
{
    void* value;
    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return -1;
    }
    value = c_list_steal_node (list, node);
    if (list->destroy != NULL) {
        list->destroy (value);
    }
    return 0;
}

CListNode* c_list_find (const CList* list, const void* value)
{
    CListNode* node;
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    node = list->head;
    while (node != NULL && node->data != value) {
        node = node->next;
    }
    return node;
}

CListNode* c_list_find_with (const CList* list, const void* value, CEqualFunc equal)
{
    CListNode* node;
    if (list == NULL || equal == NULL) {
        errno = EINVAL;
        return NULL;
    }
    node = list->head;
    while (node != NULL && !equal (node->data, value)) {
        node = node->next;
    }
    return node;
}

bool c_list_remove (CList* list, const void* value)
{
    CListNode* node = c_list_find (list, value);
    return node != NULL && c_list_remove_node (list, node) == 0;
}

size_t c_list_remove_all (CList* list, const void* value)
{
    CListNode* node;
    size_t     removed = 0;
    if (list == NULL) {
        errno = EINVAL;
        return 0;
    }
    node = list->head;
    while (node != NULL) {
        CListNode* next = node->next;
        if (node->data == value) {
            c_list_remove_node (list, node);
            ++removed;
        }
        node = next;
    }
    return removed;
}

void c_list_reverse (CList* list)
{
    CListNode* node;
    CListNode* oldHead;
    if (list == NULL) {
        errno = EINVAL;
        return;
    }
    oldHead = list->head;
    node = list->head;
    while (node != NULL) {
        CListNode* next = node->next;
        node->next = node->previous;
        node->previous = next;
        node = next;
    }
    list->head = list->tail;
    list->tail = oldHead;
}

CList* c_list_copy (const CList* list, CCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    CList*     result;
    CListNode* node;
    if (list == NULL || (copy == NULL && destroy != NULL)) {
        errno = EINVAL;
        return NULL;
    }
    result = c_list_new (destroy);
    if (result == NULL) {
        return NULL;
    }
    node = list->head;
    while (node != NULL) {
        void* value = node->data;
        if (copy != NULL && value != NULL && copy (value, &value, userData) != 0) {
            c_list_free (result);
            return NULL;
        }
        if (c_list_push_back (result, value) != 0) {
            if (copy != NULL && destroy != NULL) {
                destroy (value);
            }
            c_list_free (result);
            return NULL;
        }
        node = node->next;
    }
    return result;
}

void c_list_visit (CList* list, CVisitFunc visit, void* userData)
{
    CListNode* node;
    if (list == NULL || visit == NULL) {
        errno = EINVAL;
        return;
    }
    node = list->head;
    while (node != NULL) {
        visit (node->data, userData);
        node = node->next;
    }
}

int c_list_sort (CList* list, CCompareFunc compare)
{
    void**    values;
    CListNode* node;
    size_t    index;

    if (list == NULL || compare == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (list->size < 2)
        return 0;
    values = (void**)c_malloc (list->size * sizeof (*values));
    if (values == NULL)
        return -1;
    node = list->head;
    for (index = 0; index < list->size; ++index) {
        values[index] = node->data;
        node = node->next;
    }
    for (index = 1; index < list->size; ++index) {
        void* value = values[index];
        size_t position = index;
        while (position != 0 && compare (values[position - 1], value) > 0) {
            values[position] = values[position - 1];
            --position;
        }
        values[position] = value;
    }
    node = list->head;
    for (index = 0; index < list->size; ++index) {
        node->data = values[index];
        node = node->next;
    }
    c_free (values);
    return 0;
}

void c_list_foreach (CList* list, CVisitFunc visit, void* userData)
{
    c_list_visit (list, visit, userData);
}
