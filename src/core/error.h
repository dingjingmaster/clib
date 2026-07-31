#ifndef CLIB_ERROR_H
#define CLIB_ERROR_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef CQuark CErrorDomain;
/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CError CError;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建带有错误域、代码和消息的错误对象。
 * @param domain: 非零错误域。
 * @param code: 错误域内定义的稳定错误代码。
 * @param message: 需要复制的错误消息，不可为 NULL。
 * @return 成功时返回新错误对象；失败时返回 NULL 并设置 errno。
 * @note 返回值由调用方拥有，使用 c_error_free() 释放。
 */
C_API CError* c_error_new (CErrorDomain domain, int32_t code, const char* message);

/**
 * @brief 深拷贝错误对象及其完整原因链。
 * @param error: 需要复制的错误对象，不可为 NULL。
 * @return 成功时返回独立错误对象；失败时返回 NULL 并设置 errno。
 * @note 返回值由调用方拥有，使用 c_error_free() 释放。
 */
C_API CError* c_error_copy (const CError* error);

/**
 * @brief 释放错误对象及其完整原因链。
 * @param error: 需要释放的错误对象，可以为 NULL。
 */
C_API void c_error_free (CError* error);

/**
 * @brief 获取错误对象的错误域。
 * @param error: 有效错误对象。
 * @return error 的错误域。
 */
C_API CErrorDomain c_error_domain (const CError* error);

/**
 * @brief 获取错误对象的错误代码。
 * @param error: 有效错误对象。
 * @return error 的错误代码。
 */
C_API int32_t c_error_code (const CError* error);

/**
 * @brief 获取错误对象的消息。
 * @param error: 有效错误对象。
 * @return 由 error 持有的只读借用字符串。
 * @note 返回值在 error 被释放前有效，调用方不得修改或释放。
 */
C_API const char* c_error_message (const CError* error);

/**
 * @brief 获取错误对象的直接原因。
 * @param error: 有效错误对象。
 * @return 存在时返回由 error 持有的借用原因；没有原因时返回 NULL。
 * @note 返回值在 error 被释放前有效，调用方不得释放。
 */
C_API const CError* c_error_cause (const CError* error);

/**
 * @brief 判断错误对象是否匹配指定错误域和代码。
 * @param error: 需要匹配的错误对象，可以为 NULL。
 * @param domain: 需要匹配的错误域。
 * @param code: 需要匹配的错误代码。
 * @return 完全匹配时返回 true，否则返回 false。
 */
C_API bool c_error_matches (const CError* error, CErrorDomain domain, int32_t code);

/**
 * @brief 在空错误位置中创建错误对象。
 * @param error: 接收新错误对象的位置；可以为 NULL，非空时其当前值必须为 NULL。
 * @param domain: 非零错误域。
 * @param code: 错误域内定义的稳定错误代码。
 * @param message: 需要复制的错误消息，不可为 NULL。
 * @return 成功或忽略详细错误时返回 0；失败时返回 -1 并设置 errno。
 * @note 成功时调用方拥有 *error，使用 c_error_clear() 或 c_error_free() 释放。
 */
C_API int c_error_set (CError** error, CErrorDomain domain, int32_t code, const char* message);

/**
 * @brief 使用新错误包装错误位置中的已有原因。
 * @param error: 接收新错误的位置；可以为 NULL，*error 可以是已有原因。
 * @param domain: 非零错误域。
 * @param code: 错误域内定义的稳定错误代码。
 * @param message: 需要复制的错误消息，不可为 NULL。
 * @return 成功或忽略详细错误时返回 0；失败时返回 -1 并设置 errno。
 * @note 仅成功时新错误接管原 *error；失败时 *error 保持不变。
 */
C_API int c_error_wrap (CError** error, CErrorDomain domain, int32_t code, const char* message);

/**
 * @brief 将源错误的所有权传播到空目标位置。
 * @param destination: 接收错误的位置；可以为 NULL，非空时其当前值必须为 NULL。
 * @param source: 需要传播的错误对象，不可为 NULL。
 * @return 成功时返回 0；目标非空时返回 -1 并设置 errno。
 * @note 成功时接管 source；destination 为 NULL 时释放 source。
 */
C_API int c_error_propagate (CError** destination, CError* source);

/**
 * @brief 释放错误位置中的对象并将其清空。
 * @param error: 需要清理的错误位置，可以为 NULL。
 */
C_API void c_error_clear (CError** error);

C_END_EXTERN_C

#endif
