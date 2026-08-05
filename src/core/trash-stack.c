#include "trash-stack.h"

#include <clib/memory.h>

#include <errno.h>

typedef struct _CTrashNode CTrashNode;
struct _CTrashNode
{
    void*       value;
    CTrashNode* next;
};

struct _CTrashStack
{
    CTrashNode* head;
    size_t      size;
};

CTrashStack* c_trash_stack_new (void)
{
    return (CTrashStack*)c_calloc (1, sizeof (CTrashStack));
}

void c_trash_stack_free (CTrashStack* stack)
{
    if (stack != NULL) {
        while (stack->size != 0)
            (void)c_trash_stack_pop (stack);
        c_free (stack);
    }
}

int c_trash_stack_push (CTrashStack* stack, void* value)
{
    CTrashNode* node;

    if (stack == NULL) {
        errno = EINVAL;
        return -1;
    }
    node = (CTrashNode*)c_malloc (sizeof (*node));
    if (node == NULL)
        return -1;
    node->value = value;
    node->next = stack->head;
    stack->head = node;
    ++stack->size;
    return 0;
}

void* c_trash_stack_pop (CTrashStack* stack)
{
    CTrashNode* node;
    void*       value;

    if (stack == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (stack->head == NULL)
        return NULL;
    node = stack->head;
    stack->head = node->next;
    value = node->value;
    --stack->size;
    c_free (node);
    return value;
}

size_t c_trash_stack_size (const CTrashStack* stack)
{
    if (stack == NULL) {
        errno = EINVAL;
        return 0;
    }
    return stack->size;
}
