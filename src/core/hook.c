#include "hook.h"

#include <clib/memory.h>

#include <errno.h>
#include <stddef.h>

struct _CHook
{
    void*          data;
    CDestroyNotify destroy;
    CHookFunc      func;
    CHookCheckFunc checkFunc;
    void*          userData;
    CHook*         previous;
    CHook*         next;
    CHookList*     list;
    uint64_t       id;
    size_t         refCount;
    bool           active;
};

struct _CHookList
{
    CHook*   head;
    CHook*   tail;
    uint64_t nextId;
    size_t   invokeDepth;
};

static void c_hook_release (CHook* hook)
{
    if (hook->refCount != 0 || hook->active) {
        return;
    }
    if (hook->destroy != NULL) {
        hook->destroy (hook->data);
    }
    c_free (hook);
}

static void c_hook_unlink (CHook* hook)
{
    CHookList* list = hook->list;

    if (hook->previous == NULL) {
        list->head = hook->next;
    } else {
        hook->previous->next = hook->next;
    }
    if (hook->next == NULL) {
        list->tail = hook->previous;
    } else {
        hook->next->previous = hook->previous;
    }
    hook->previous = NULL;
    hook->next = NULL;
    hook->list = NULL;
    hook->active = false;
}

static CHook* c_hook_find (CHookList* list, uint64_t id)
{
    CHook* hook = list->head;

    while (hook != NULL) {
        if (hook->id == id) {
            return hook;
        }
        hook = hook->next;
    }
    return NULL;
}

CHookList* c_hook_list_new (void)
{
    CHookList* list = (CHookList*)c_calloc (1, sizeof (*list));

    if (list == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    list->nextId = 1;
    return list;
}

void c_hook_list_free (CHookList* list)
{
    CHook* hook;

    if (list == NULL) {
        return;
    }
    hook = list->head;
    while (hook != NULL) {
        CHook* next = hook->next;
        c_hook_unlink (hook);
        --hook->refCount;
        c_hook_release (hook);
        hook = next;
    }
    c_free (list);
}

static CHook* c_hook_append_internal (CHookList* list, void* data, CDestroyNotify destroy, CHookFunc func,
                                      CHookCheckFunc checkFunc, void* userData)
{
    CHook* hook;

    if (list == NULL || (func == NULL && checkFunc == NULL)) {
        errno = EINVAL;
        return NULL;
    }
    if (list->nextId == UINT64_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }
    hook = (CHook*)c_calloc (1, sizeof (*hook));
    if (hook == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    hook->data = data;
    hook->destroy = destroy;
    hook->func = func;
    hook->checkFunc = checkFunc;
    hook->userData = userData;
    hook->list = list;
    hook->id = list->nextId++;
    hook->refCount = 1;
    hook->active = true;
    hook->previous = list->tail;
    if (list->tail == NULL) {
        list->head = hook;
    } else {
        list->tail->next = hook;
    }
    list->tail = hook;
    return hook;
}

CHook* c_hook_append (CHookList* list, void* data, CDestroyNotify destroy, CHookFunc func, void* userData)
{
    return c_hook_append_internal (list, data, destroy, func, NULL, userData);
}

CHook* c_hook_append_check (CHookList* list, void* data, CDestroyNotify destroy, CHookCheckFunc func, void* userData)
{
    return c_hook_append_internal (list, data, destroy, NULL, func, userData);
}

uint64_t c_hook_id (const CHook* hook)
{
    if (hook == NULL) {
        errno = EINVAL;
        return 0;
    }
    return hook->id;
}

CHook* c_hook_ref (CHook* hook)
{
    if (hook == NULL || hook->refCount == SIZE_MAX) {
        errno = hook == NULL ? EINVAL : EOVERFLOW;
        return NULL;
    }
    ++hook->refCount;
    return hook;
}

void c_hook_unref (CHook* hook)
{
    if (hook == NULL) {
        return;
    }
    if (hook->refCount != 0) {
        --hook->refCount;
        c_hook_release (hook);
    }
}

int c_hook_destroy (CHookList* list, uint64_t id)
{
    CHook* hook;

    if (list == NULL || id == 0) {
        errno = EINVAL;
        return -1;
    }
    hook = c_hook_find (list, id);
    if (hook == NULL) {
        return 0;
    }
    c_hook_unlink (hook);
    --hook->refCount;
    c_hook_release (hook);
    return 0;
}

static int c_hook_list_invoke_internal (CHookList* list, bool mayRecurse, bool check)
{
    CHook* current;

    if (list == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!mayRecurse && list->invokeDepth != 0) {
        return 0;
    }
    current = list->head;
    if (current != NULL) {
        (void)c_hook_ref (current);
    }
    ++list->invokeDepth;
    while (current != NULL) {
        CHook* next = current->next;

        if (next != NULL) {
            (void)c_hook_ref (next);
        }
        if (current->active) {
            if (check) {
                if (current->checkFunc != NULL && !current->checkFunc (current, current->data, current->userData)) {
                    (void)c_hook_destroy (list, current->id);
                }
            } else if (current->func != NULL) {
                current->func (current, current->data, current->userData);
            }
        }
        c_hook_unref (current);
        current = next;
    }
    --list->invokeDepth;
    return 0;
}

int c_hook_list_invoke (CHookList* list, bool mayRecurse)
{
    return c_hook_list_invoke_internal (list, mayRecurse, false);
}

int c_hook_list_invoke_check (CHookList* list, bool mayRecurse)
{
    return c_hook_list_invoke_internal (list, mayRecurse, true);
}
