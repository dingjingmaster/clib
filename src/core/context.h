#ifndef CLIB_CONTEXT_H
#define CLIB_CONTEXT_H

#include <clib/macro.h>
#include <clib/poll.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CContext       CContext;
typedef struct _CContextSource CContextSource;

typedef void (*CContextTaskFunc) (void* userData);
typedef void (*CContextDestroyNotify) (void* userData);
typedef bool (*CContextSourceQueryFunc) (void* source, int64_t* timeoutUs, bool* ready);
typedef bool (*CContextSourceDispatchFunc) (void* source);
typedef bool (*CContextSourcePollFunc) (void* source, CPollFd* pollFd);
typedef int (*CContextSourcePollManyFunc) (void* source, CPollFd* fds, size_t capacity, size_t* required);
typedef int (*CContextSourcePriorityFunc) (void* source);
typedef void (*CContextSourceRefFunc) (void* source);
typedef int (*CContextPollFunc) (CPollFd* fds, size_t count, uint32_t timeoutMs, void* userData);

/** @brief 准备阶段：报告当前是否存在立即可 dispatch 的工作。 */
C_API bool c_context_prepare (CContext* context, int* priority, bool* ready, int64_t* timeoutUs);
/** @brief 查询阶段：返回当前 Context 可观察的 poll 描述符数量。 */
C_API int c_context_query (CContext* context, int priority, int64_t* timeoutUs, CPollFd* fds, size_t capacity,
                           size_t* required);
/** @brief 检查阶段：根据当前状态报告是否存在可 dispatch 的工作。 */
C_API bool c_context_check (CContext* context, int priority, const CPollFd* fds, size_t count, bool* ready);
/** @brief dispatch 阶段：执行一个已检查的任务或 Source。 */
C_API bool c_context_dispatch (CContext* context);

C_API bool c_context_source_register (CContext* context, void* source, CContextSourceQueryFunc query,
                                      CContextSourceDispatchFunc dispatch, CContextSourceRefFunc ref,
                                      CContextSourceRefFunc unref);
/** @brief 注册带有显式 poll 描述符适配器的通用 Source。
 * @note poll 为 NULL 时表示 Source 没有可轮询描述符；Context 不会猜测 source 的具体类型。
 */
C_API bool c_context_source_register_full (CContext* context, void* source, CContextSourceQueryFunc query,
                                           CContextSourceDispatchFunc dispatch, CContextSourcePollFunc poll,
                                           CContextSourceRefFunc ref, CContextSourceRefFunc unref);
/** @brief 注册可一次暴露多个 poll 描述符的通用 Source。
 * @note pollMany 为 NULL 时表示 Source 没有可轮询描述符。
 */
C_API bool c_context_source_register_full_many (CContext* context, void* source, CContextSourceQueryFunc query,
                                                CContextSourceDispatchFunc dispatch,
                                                CContextSourcePollManyFunc pollMany, CContextSourceRefFunc ref,
                                                CContextSourceRefFunc unref);
C_API bool c_context_source_register_full_many_priority (CContext* context, void* source, CContextSourceQueryFunc query,
                                                         CContextSourceDispatchFunc dispatch,
                                                         CContextSourcePollManyFunc pollMany,
                                                         CContextSourcePriorityFunc priority, CContextSourceRefFunc ref,
                                                         CContextSourceRefFunc unref);
C_API bool c_context_source_unregister (CContext* context, void* source);

/** @brief 创建线程安全的任务 Context。 */
C_API CContext* c_context_new (void);
C_API CContext* c_context_ref (CContext* context);
C_API void      c_context_unref (CContext* context);
C_API CContext* c_context_default (void);
C_API CContext* c_context_ref_thread_default (void);

/** @brief 投递一个任务；Context 获取任务记录的所有权。 */
C_API bool c_context_invoke (CContext* context, CContextTaskFunc func, void* userData);

/** @brief 按优先级投递任务；数值越小越先执行，同优先级保持 FIFO。 */
C_API bool c_context_invoke_priority (CContext* context, int priority, CContextTaskFunc func, void* userData);
C_API bool c_context_invoke_full (CContext* context, int priority, CContextTaskFunc func, void* userData,
                                  CContextDestroyNotify destroyNotify, void* destroyData);
C_API bool c_context_get_time (CContext* context, int64_t* timeUs);

/** @brief 执行一个待处理任务；mayBlock 为 true 且队列为空时等待。 */
C_API bool c_context_iteration (CContext* context, bool mayBlock);

/**
 * @brief 在限定时间内等待并执行一个待处理任务。
 * @param context: 有效 Context。
 * @param timeoutMs: 从本次调用开始计算的最长等待毫秒数；0 表示只检查当前任务。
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

/**
 * @brief 等待 Context 唤醒或调用方提供的文件描述符事件。
 * @param fds: 调用方拥有的 fd 数组；结果事件会原地写回。
 * @param count: fd 数量。
 * @param timeoutMs: 最长等待毫秒数。
 * @return 就绪的调用方 fd 数量；超时返回 0，失败返回 -1。
 * @note Context 自身唤醒不计入返回值，并在返回前消费；队列已有任务时不会阻塞；该接口不执行 Context 任务。
 */
C_API int          c_context_poll (CContext* context, CPollFd* fds, size_t count, uint32_t timeoutMs);
C_API bool         c_context_set_poll_func (CContext* context, CContextPollFunc pollFunc, void* userData);
C_API bool         c_context_get_poll_func (CContext* context, CContextPollFunc* pollFunc, void** userData);
C_API unsigned int c_context_depth (void);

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
