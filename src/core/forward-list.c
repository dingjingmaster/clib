#include "forward-list.h"

#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdlib.h>

struct _CForwardListNode
{
    void*             data;
    CForwardListNode* next;
    CForwardList*     owner;
};

struct _CForwardList
{
    CForwardListNode* head;
    CForwardListNode* tail;
    size_t            size;
    CDestroyNotify    destroy;
    CRefCount         refCount;
};

static CForwardListNode* c_forward_list_node_new (CForwardList* list, void* value)
{
    CForwardListNode* node = (CForwardListNode*)c_malloc (sizeof (*node));

    if (node == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    node->data = value;
    node->next = NULL;
    node->owner = list;
    return node;
}

CForwardList* c_forward_list_new (CDestroyNotify destroy)
{
    CForwardList* list = (CForwardList*)c_calloc (1, sizeof (*list));

    if (list == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    list->destroy = destroy;
    c_ref_count_init (&list->refCount);
    return list;
}

void c_forward_list_clear (CForwardList* list)
{
    CForwardListNode* node;

    if (list == NULL) {
        errno = EINVAL;
        return;
    }
    node = list->head;
    while (node != NULL) {
        CForwardListNode* next = node->next;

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

void c_forward_list_free (CForwardList* list)
{
    c_forward_list_unref (list);
}

CForwardList* c_forward_list_ref (CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&list->refCount);
    return list;
}

void c_forward_list_unref (CForwardList* list)
{
    if (list == NULL) {
        return;
    }
    if (!c_ref_count_dec (&list->refCount))
        return;
    c_forward_list_clear (list);
    c_free (list);
}

size_t c_forward_list_size (const CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return 0;
    }
    return list->size;
}

bool c_forward_list_is_empty (const CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return true;
    }
    return list->size == 0;
}

void* c_forward_list_front (const CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->head == NULL ? NULL : list->head->data;
}

CForwardListNode* c_forward_list_front_node (const CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return list->head;
}

CForwardListNode* c_forward_list_node_next (const CForwardListNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return node->next;
}

void* c_forward_list_node_data (const CForwardListNode* node)
{
    if (node == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return node->data;
}

int c_forward_list_push_front (CForwardList* list, void* value)
{
    CForwardListNode* node;

    if (list == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_forward_list_node_new (list, value);
    if (node == NULL) {
        return -1;
    }
    node->next = list->head;
    list->head = node;
    if (list->tail == NULL) {
        list->tail = node;
    }
    ++list->size;
    return 0;
}

int c_forward_list_push_back (CForwardList* list, void* value)
{
    CForwardListNode* node;

    if (list == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = c_forward_list_node_new (list, value);
    if (node == NULL) {
        return -1;
    }
    if (list->tail == NULL) {
        list->head = node;
    } else {
        list->tail->next = node;
    }
    list->tail = node;
    ++list->size;
    return 0;
}

int c_forward_list_insert_after (CForwardList* list, CForwardListNode* node, void* value)
{
    CForwardListNode* inserted;

    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return -1;
    }
    inserted = c_forward_list_node_new (list, value);
    if (inserted == NULL) {
        return -1;
    }
    inserted->next = node->next;
    node->next = inserted;
    if (list->tail == node) {
        list->tail = inserted;
    }
    ++list->size;
    return 0;
}

static CForwardListNode* c_forward_list_previous (CForwardList* list, const CForwardListNode* node)
{
    CForwardListNode* previous = NULL;
    CForwardListNode* current = list->head;

    while (current != node) {
        previous = current;
        current = current->next;
    }
    return previous;
}

void* c_forward_list_steal_node (CForwardList* list, CForwardListNode* node)
{
    CForwardListNode* previous;
    void*             value;

    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return NULL;
    }
    previous = c_forward_list_previous (list, node);
    if (previous == NULL) {
        list->head = node->next;
    } else {
        previous->next = node->next;
    }
    if (list->tail == node) {
        list->tail = previous;
    }
    --list->size;
    value = node->data;
    c_free (node);
    return value;
}

void* c_forward_list_pop_front (CForwardList* list)
{
    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (list->head == NULL) {
        return NULL;
    }
    return c_forward_list_steal_node (list, list->head);
}

int c_forward_list_remove_node (CForwardList* list, CForwardListNode* node)
{
    void* value;

    if (list == NULL || node == NULL || node->owner != list) {
        errno = EINVAL;
        return -1;
    }
    value = c_forward_list_steal_node (list, node);
    if (list->destroy != NULL) {
        list->destroy (value);
    }
    return 0;
}

CForwardListNode* c_forward_list_find (const CForwardList* list, const void* value)
{
    CForwardListNode* node;

    if (list == NULL) {
        errno = EINVAL;
        return NULL;
    }
    node = list->head;
    while (node != NULL) {
        if (node->data == value) {
            return node;
        }
        node = node->next;
    }
    return NULL;
}

CForwardListNode* c_forward_list_find_with (const CForwardList* list, const void* value, CEqualFunc equal)
{
    CForwardListNode* node;

    if (list == NULL || equal == NULL) {
        errno = EINVAL;
        return NULL;
    }
    node = list->head;
    while (node != NULL) {
        if (equal (node->data, value)) {
            return node;
        }
        node = node->next;
    }
    return NULL;
}

bool c_forward_list_remove (CForwardList* list, const void* value)
{
    CForwardListNode* node = c_forward_list_find (list, value);

    if (node == NULL) {
        return false;
    }
    return c_forward_list_remove_node (list, node) == 0;
}

size_t c_forward_list_remove_all (CForwardList* list, const void* value)
{
    CForwardListNode* node;
    CForwardListNode* previous = NULL;
    size_t            removed = 0;

    if (list == NULL) {
        errno = EINVAL;
        return 0;
    }
    node = list->head;
    while (node != NULL) {
        CForwardListNode* next = node->next;

        if (node->data == value) {
            if (previous == NULL) {
                list->head = next;
            } else {
                previous->next = next;
            }
            if (list->destroy != NULL) {
                list->destroy (node->data);
            }
            c_free (node);
            --list->size;
            ++removed;
        } else {
            previous = node;
        }
        node = next;
    }
    list->tail = previous;
    return removed;
}

void c_forward_list_reverse (CForwardList* list)
{
    CForwardListNode* previous = NULL;
    CForwardListNode* current;

    if (list == NULL) {
        errno = EINVAL;
        return;
    }
    current = list->head;
    list->tail = list->head;
    while (current != NULL) {
        CForwardListNode* next = current->next;

        current->next = previous;
        previous = current;
        current = next;
    }
    list->head = previous;
}

CForwardList* c_forward_list_copy (const CForwardList* list, CCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    CForwardList*     result;
    CForwardListNode* node;

    if (list == NULL || (copy == NULL && destroy != NULL)) {
        errno = EINVAL;
        return NULL;
    }
    result = c_forward_list_new (destroy);
    if (result == NULL) {
        return NULL;
    }
    node = list->head;
    while (node != NULL) {
        void* value = node->data;

        if (copy != NULL && value != NULL && copy (value, &value, userData) != 0) {
            c_forward_list_free (result);
            return NULL;
        }
        if (c_forward_list_push_back (result, value) != 0) {
            if (copy != NULL && destroy != NULL) {
                destroy (value);
            }
            c_forward_list_free (result);
            return NULL;
        }
        node = node->next;
    }
    return result;
}

void c_forward_list_visit (CForwardList* list, CVisitFunc visit, void* userData)
{
    CForwardListNode* node;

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

int c_forward_list_sort (CForwardList* list, CCompareFunc compare)
{
    void**            values;
    CForwardListNode* node;
    size_t            index;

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

void c_forward_list_foreach (CForwardList* list, CVisitFunc visit, void* userData)
{
    c_forward_list_visit (list, visit, userData);
}
