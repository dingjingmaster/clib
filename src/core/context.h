#ifndef CLIB_CONTEXT_H
#define CLIB_CONTEXT_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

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

/**
 * @brief 在限定时间内等待并执行一个待处理任务。
 * @param context: 有效 Context。
 * @param timeoutMs: 最长等待毫秒数；0 表示只检查当前任务。
 * @return 执行任务返回 true；超时返回 false 并设置 ETIMEDOUT，关闭空 Context 返回 false。
 */
C_API bool c_context_iteration_timeout (CContext* context, uint32_t timeoutMs);

/** @brief 判断 Context 是否有待处理任务。 */
C_API bool c_context_pending (const CContext* context);
/** @brief 尝试获取 Context 的线程所有权。 */
C_API bool c_context_acquire (CContext* context);
/** @brief 释放当前线程持有的 Context 所有权。 */
C_API bool c_context_release (CContext* context);
/** @brief 判断当前线程是否持有 Context 所有权。 */
C_API bool c_context_is_owner (const CContext* context);
/** @brief 判断 Context 是否已关闭；结果在调用期间受内部锁保护。 */
C_API bool c_context_is_closed (const CContext* context);
/** @brief 关闭 Context，拒绝新任务并唤醒等待者；对象仍由 free 释放。 */
C_API bool c_context_close (CContext* context);

/** @brief 获取 Context 的可等待唤醒句柄；无效 Context 返回 -1。 */
C_API intptr_t c_context_handle (const CContext* context);

/** @brief 唤醒等待中的 Context；无效 Context 返回 false。 */
C_API bool c_context_wakeup (CContext* context);

/** @brief 关闭并释放 Context；未执行的任务将被丢弃；调用方须先 destroy 所有绑定的 Source。 */
C_API bool c_context_free (CContext* context);

/** 返回当前线程压入的默认 Context；结果借用，不增加引用。 */
C_API CContext* c_context_get_thread_default (void);

/** 将 Context 压入当前线程默认栈；必须由同一线程以 pop 成对移除。 */
C_API bool c_context_push_thread_default (CContext* context);

/** 弹出当前线程默认栈顶 Context，并校验栈顺序。 */
C_API bool c_context_pop_thread_default (CContext* context);

C_END_EXTERN_C

#endif
