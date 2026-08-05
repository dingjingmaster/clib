#include "slist.h"

CSList* c_slist_new (CDestroyNotify destroy)
{
    return c_forward_list_new (destroy);
}
void c_slist_free (CSList* list)
{
    c_forward_list_free (list);
}
CSList* c_slist_ref (CSList* list)
{
    return c_forward_list_ref (list);
}
void c_slist_unref (CSList* list)
{
    c_forward_list_unref (list);
}
size_t c_slist_size (const CSList* list)
{
    return c_forward_list_size (list);
}
bool c_slist_is_empty (const CSList* list)
{
    return c_forward_list_is_empty (list);
}
void* c_slist_front (const CSList* list)
{
    return c_forward_list_front (list);
}
CSListNode* c_slist_front_node (const CSList* list)
{
    return c_forward_list_front_node (list);
}
CSListNode* c_slist_node_next (const CSListNode* node)
{
    return c_forward_list_node_next (node);
}
void* c_slist_node_data (const CSListNode* node)
{
    return c_forward_list_node_data (node);
}
int c_slist_push_front (CSList* list, void* value)
{
    return c_forward_list_push_front (list, value);
}
int c_slist_push_back (CSList* list, void* value)
{
    return c_forward_list_push_back (list, value);
}
int c_slist_insert_after (CSList* list, CSListNode* node, void* value)
{
    return c_forward_list_insert_after (list, node, value);
}
void* c_slist_pop_front (CSList* list)
{
    return c_forward_list_pop_front (list);
}
int c_slist_remove_node (CSList* list, CSListNode* node)
{
    return c_forward_list_remove_node (list, node);
}
void* c_slist_steal_node (CSList* list, CSListNode* node)
{
    return c_forward_list_steal_node (list, node);
}
bool c_slist_remove (CSList* list, const void* value)
{
    return c_forward_list_remove (list, value);
}
size_t c_slist_remove_all (CSList* list, const void* value)
{
    return c_forward_list_remove_all (list, value);
}
CSListNode* c_slist_find (const CSList* list, const void* value)
{
    return c_forward_list_find (list, value);
}
CSListNode* c_slist_find_with (const CSList* list, const void* value, CEqualFunc equal)
{
    return c_forward_list_find_with (list, value, equal);
}
CSListNode* c_slist_nth_node (const CSList* list, size_t index)
{
    CSListNode* node;
    size_t      position;

    node = c_slist_front_node (list);
    for (position = 0; node != NULL && position < index; ++position) {
        node = c_slist_node_next (node);
    }
    return node;
}
void* c_slist_nth_data (const CSList* list, size_t index)
{
    CSListNode* node = c_slist_nth_node (list, index);

    return node == NULL ? NULL : c_slist_node_data (node);
}
void c_slist_reverse (CSList* list)
{
    c_forward_list_reverse (list);
}
void c_slist_clear (CSList* list)
{
    c_forward_list_clear (list);
}
CSList* c_slist_copy (const CSList* list, CCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    return c_forward_list_copy (list, copy, userData, destroy);
}
void c_slist_visit (CSList* list, CVisitFunc visit, void* userData)
{
    c_forward_list_visit (list, visit, userData);
}
int c_slist_sort (CSList* list, CCompareFunc compare)
{
    return c_forward_list_sort (list, compare);
}
void c_slist_foreach (CSList* list, CVisitFunc visit, void* userData)
{
    c_forward_list_foreach (list, visit, userData);
}
