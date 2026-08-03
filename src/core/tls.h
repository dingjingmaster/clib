#ifndef CLIB_TLS_H
#define CLIB_TLS_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uint32_t CTlsKey;

#define C_TLS_KEY_INVALID UINT32_MAX

/**
 * @brief 分配一个线程本地键。
 * @param key: 输出键。
 * @return 成功返回 true；键槽耗尽返回 false。
 * @note 首切片最多同时分配 32 个键。
 */
C_API bool c_tls_key_new (CTlsKey* key);

/**
 * @brief 分配一个带线程退出析构回调的线程本地键。
 * @param key: 输出键。
 * @param destroy: 线程退出时销毁值的回调，可以为 NULL。
 * @return 成功返回 true；键槽耗尽返回 false。
 * @note 每个线程最多执行 4 轮析构；析构回调前值已清空。
 */
C_API bool c_tls_key_new_full (CTlsKey* key, CDestroyNotify destroy);

/**
 * @brief 释放线程本地键。
 * @param key: 已分配的键。
 * @return 成功返回 true；键无效返回 false。
 * @note 释放期间不得有其他线程访问该键。
 */
C_API bool c_tls_key_free (CTlsKey key);

/**
 * @brief 获取当前线程的键值。
 * @param key: 已分配的键。
 * @return 当前线程值；未设置时返回 NULL。
 */
C_API void* c_tls_get (CTlsKey key);

/**
 * @brief 设置当前线程的键值。
 * @param key: 已分配的键。
 * @param value: 当前线程值，可以为 NULL。
 * @return 成功返回 true；键无效返回 false。
 */
C_API bool c_tls_set (CTlsKey key, void* value);

/** @brief 清理调用线程中带析构回调的 TLS 值；外部创建的线程必须显式调用。 */
C_API void c_tls_thread_cleanup (void);

C_END_EXTERN_C

#endif
