#ifndef CLIB_MARKUP_H
#define CLIB_MARKUP_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_MARKUP_ERROR_INVALID_UTF8 = 1,
    C_MARKUP_ERROR_PARSE,
    C_MARKUP_ERROR_UNEXPECTED_EOF,
    C_MARKUP_ERROR_MISMATCHED_ELEMENT
} CMarkupError;

typedef void (*CMarkupStartFunc) (CStringView element, const CStringView* names, const CStringView* values,
                                  size_t count, void* userData);
typedef void (*CMarkupEndFunc) (CStringView element, void* userData);
typedef void (*CMarkupTextFunc) (CStringView text, void* userData);
typedef void (*CMarkupPassthroughFunc) (CStringView text, void* userData);

typedef enum
{
    C_MARKUP_COLLECT_INVALID,
    C_MARKUP_COLLECT_STRING,
    C_MARKUP_COLLECT_STRDUP,
    C_MARKUP_COLLECT_BOOLEAN,
    C_MARKUP_COLLECT_TRISTATE,
    C_MARKUP_COLLECT_OPTIONAL = 1 << 16
} CMarkupCollectType;

typedef struct _CMarkupParser  CMarkupParser;
typedef struct _CMarkupContext CMarkupContext;
struct _CMarkupParser
{
    CMarkupStartFunc       startElement;
    CMarkupEndFunc         endElement;
    CMarkupTextFunc        text;
    CMarkupPassthroughFunc passthrough;
};

C_API int c_markup_parse (CStringView input, const CMarkupParser* parser, void* userData, size_t* errorOffset);
C_API int c_markup_escape_text (CStringView text, char* buffer, size_t capacity, size_t* required);
/** 解码预定义和数字字符实体；required 为不含结尾 NUL 的字节数。 */
C_API int c_markup_unescape_text (CStringView text, char* buffer, size_t capacity, size_t* required);
/** @brief 格式化 printf 参数并只转义转换项输出；返回拥有型字符串。 */
C_API char* c_markup_vprintf_escaped (const char* format, va_list args) C_PRINTF (1, 0);
C_API char* c_markup_printf_escaped (const char* format, ...) C_PRINTF (1, 2);

/**
 * @brief 从 startElement 回调收到的属性数组中收集已知属性。
 * @note 参数为 type, name, output 指针三元组，以 C_MARKUP_COLLECT_INVALID 结束；失败时不写输出。
 */
C_API int c_markup_collect_attributes (CStringView element, const CStringView* names, const CStringView* values,
                                       size_t count, CMarkupCollectType firstType, ...);

/**
 * @brief 创建可分块接收输入的 Markup 上下文。
 * @note 上下文复制 parser，但不拥有 userData；完整的文本、标记和 passthrough 片段到达时立即执行回调。
 */
C_API CMarkupContext* c_markup_context_new (const CMarkupParser* parser, void* userData);

/** @brief 向上下文追加一个输入分块；分块可以位于 UTF-8 字符或标记的中间。 */
C_API int c_markup_context_parse (CMarkupContext* context, CStringView chunk);

/** @brief 结束解析并检查未完成输入；成功后不能再次追加或结束上下文。 */
C_API int c_markup_context_end_parse (CMarkupContext* context, size_t* errorOffset);

/** @brief 获取当前上下文位置；offset 为字节偏移，line/column 为 1-based。 */
C_API int c_markup_context_get_position (const CMarkupContext* context, size_t* offset, size_t* line, size_t* column);

/** @brief 获取当前上下文的字节偏移；错误后返回错误 offset。 */
C_API int c_markup_context_get_offset (const CMarkupContext* context, size_t* offset);

/** @brief 获取创建上下文时传入的 userData。 */
C_API void* c_markup_context_get_user_data (const CMarkupContext* context);

/** @brief 获取当前打开或正在回调处理的元素名；没有打开元素时返回空视图。 */
C_API int c_markup_context_get_element (const CMarkupContext* context, CStringView* element);

/** @brief 获取当前元素栈；elements 按当前元素到祖先元素排序，count 返回实际栈深。 */
C_API int c_markup_context_get_element_stack (const CMarkupContext* context, CStringView* elements, size_t capacity,
                                              size_t* count);

/** @brief 释放 Markup 上下文。 */
C_API void c_markup_context_free (CMarkupContext* context);

C_END_EXTERN_C

#endif
