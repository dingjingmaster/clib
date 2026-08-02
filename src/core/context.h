#ifndef CLIB_CONTEXT_H
#define CLIB_CONTEXT_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CContext CContext;

typedef void (*CContextTaskFunc) (void* userData);

/** @brief 创建线程安全的任务 Context。 */
C_API CContext* c_context_new (void);

/** @brief 投递一个任务；Context 获取任务记录的所有权。 */
C_API bool c_context_invoke (CContext* context, CContextTaskFunc func, void* userData);

/** @brief 按优先级投递任务；数值越小越先执行，同优先级保持 FIFO。 */
C_API bool c_context_invoke_priority (CContext* context, int priority, CContextTaskFunc func, void* userData);

/** @brief 执行一个待处理任务；mayBlock 为 true 且队列为空时等待。 */
C_API bool c_context_iteration (CContext* context, bool mayBlock);

/** @brief 判断 Context 是否有待处理任务。 */
C_API bool c_context_pending (const CContext* context);

/** @brief 关闭并释放 Context；未执行的任务将被丢弃。 */
C_API bool c_context_free (CContext* context);

C_END_EXTERN_C

#endif
