#ifndef CLIB_SLIST_H
#define CLIB_SLIST_H

#include <clib/forward-list.h>
#include <clib/macro.h>

C_BEGIN_EXTERN_C

typedef CForwardList     CSList;
typedef CForwardListNode CSListNode;

C_API CSList*     c_slist_new (CDestroyNotify destroy);
C_API void        c_slist_free (CSList* list);
C_API CSList*     c_slist_ref (CSList* list);
C_API void        c_slist_unref (CSList* list);
C_API size_t      c_slist_size (const CSList* list);
C_API bool        c_slist_is_empty (const CSList* list);
C_API void*       c_slist_front (const CSList* list);
C_API CSListNode* c_slist_front_node (const CSList* list);
C_API CSListNode* c_slist_node_next (const CSListNode* node);
C_API void*       c_slist_node_data (const CSListNode* node);
C_API int         c_slist_push_front (CSList* list, void* value);
C_API int         c_slist_push_back (CSList* list, void* value);
C_API int         c_slist_insert_after (CSList* list, CSListNode* node, void* value);
C_API void*       c_slist_pop_front (CSList* list);
C_API int         c_slist_remove_node (CSList* list, CSListNode* node);
C_API void*       c_slist_steal_node (CSList* list, CSListNode* node);
C_API bool        c_slist_remove (CSList* list, const void* value);
C_API size_t      c_slist_remove_all (CSList* list, const void* value);
C_API CSListNode* c_slist_find (const CSList* list, const void* value);
C_API CSListNode* c_slist_find_with (const CSList* list, const void* value, CEqualFunc equal);
C_API CSListNode* c_slist_nth_node (const CSList* list, size_t index);
C_API void*       c_slist_nth_data (const CSList* list, size_t index);
C_API void        c_slist_reverse (CSList* list);
C_API void        c_slist_clear (CSList* list);
C_API CSList*     c_slist_copy (const CSList* list, CCopyFunc copy, void* userData, CDestroyNotify destroy);
C_API void        c_slist_visit (CSList* list, CVisitFunc visit, void* userData);
C_API int         c_slist_sort (CSList* list, CCompareFunc compare);
C_API void        c_slist_foreach (CSList* list, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
