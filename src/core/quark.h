#ifndef CLIB_QUARK_H
#define CLIB_QUARK_H

#include <clib/macro.h>

#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uint32_t CQuark;

#define C_QUARK_INVALID ((CQuark)0)

/**
 * @brief 查询已经注册的字符串标识。
 * @param text: 需要查询的字符串，不可为 NULL。
 * @return 已注册时返回非零标识；未注册或参数无效时返回 C_QUARK_INVALID。
 * @note 本函数不会复制或注册 text。参数无效时设置 errno，未注册不是错误。
 */
C_API CQuark c_quark_try_string (const char* text);

/**
 * @brief 注册字符串并返回进程内稳定标识。
 * @param text: 需要注册的字符串，不可为 NULL。
 * @return 成功时返回非零标识；失败时返回 C_QUARK_INVALID 并设置 errno。
 * @note clib 会复制 text；返回的标识仅在当前进程内有效。
 */
C_API CQuark c_quark_from_string (const char* text);

/**
 * @brief 注册具有静态生命周期的字符串并返回进程内稳定标识。
 * @param text: 具有进程生命周期的静态字符串，不可为 NULL。
 * @return 成功时返回非零标识；失败时返回 C_QUARK_INVALID 并设置 errno。
 * @note clib 长期借用 text，调用方不得释放或修改该字符串。
 */
C_API CQuark c_quark_from_static_string (const char* text);

/**
 * @brief 查询字符串标识对应的文本。
 * @param quark: 需要查询的字符串标识。
 * @return 有效时返回进程生命周期内的借用字符串；无效时返回 NULL。
 * @note 返回值由 clib 持有，调用方不得修改或释放。
 */
C_API const char* c_quark_to_string (CQuark quark);

C_END_EXTERN_C

#endif
