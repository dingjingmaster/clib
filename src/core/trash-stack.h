#ifndef CLIB_TRASH_STACK_H
#define CLIB_TRASH_STACK_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CTrashStack CTrashStack;

C_API CTrashStack* c_trash_stack_new (void);
C_API void         c_trash_stack_free (CTrashStack* stack);
C_API int          c_trash_stack_push (CTrashStack* stack, void* value);
C_API void*        c_trash_stack_pop (CTrashStack* stack);
C_API size_t       c_trash_stack_size (const CTrashStack* stack);

C_END_EXTERN_C

#endif
