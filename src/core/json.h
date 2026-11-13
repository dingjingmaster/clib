#ifndef CLIB_JSON_H
#define CLIB_JSON_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CJsonDocument CJsonDocument;
typedef struct _CJsonValue CJsonValue;
/* NOLINTEND(bugprone-reserved-identifier) */

typedef enum
{
    C_JSON_TYPE_INVALID,
    C_JSON_TYPE_NULL,
    C_JSON_TYPE_BOOLEAN,
    C_JSON_TYPE_INT64,
    C_JSON_TYPE_UINT64,
    C_JSON_TYPE_DOUBLE,
    C_JSON_TYPE_STRING,
    C_JSON_TYPE_ARRAY,
    C_JSON_TYPE_OBJECT
} CJsonType;

typedef enum
{
    C_JSON_PARSE_NONE = 0,
    C_JSON_PARSE_JSON5 = 1u << 0
} CJsonParseFlags;

typedef enum
{
    C_JSON_WRITE_NONE = 0,
    C_JSON_WRITE_PRETTY = 1u << 0
} CJsonWriteFlags;

typedef bool (*CJsonForeachFunc) (CStringView key, size_t index, CJsonValue* value, void* userData);
typedef bool (*CJsonTraverseFunc) (CJsonValue* value, size_t depth, void* userData);

/** @brief 创建空 JSON 文档。 */
C_API CJsonDocument* c_json_document_new (void);

/**
 * @brief 从 UTF-8 文本解析 JSON 文档。
 * @param data: 输入 JSON 文本视图。
 * @param flags: 解析选项；C_JSON_PARSE_JSON5 启用 JSON5。
 * @param errorOffset: 可选错误字节偏移；成功时写入 SIZE_MAX。
 * @return 成功时返回新文档；失败时返回 NULL 并设置 errno。
 */
C_API CJsonDocument* c_json_document_new_from_data (CStringView data, CJsonParseFlags flags, size_t* errorOffset);

/** @brief 释放 JSON 文档及其全部值。 */
C_API void c_json_document_free (CJsonDocument* document);

/** @brief 获取文档根值；返回借用值。 */
C_API CJsonValue* c_json_document_root (const CJsonDocument* document);

/** @brief 创建归属于文档的独立值；值可随后作为根或成员挂载。 */
C_API CJsonValue* c_json_value_new_null (CJsonDocument* document);
C_API CJsonValue* c_json_value_new_bool (CJsonDocument* document, bool value);
C_API CJsonValue* c_json_value_new_int64 (CJsonDocument* document, int64_t value);
C_API CJsonValue* c_json_value_new_uint64 (CJsonDocument* document, uint64_t value);
C_API CJsonValue* c_json_value_new_double (CJsonDocument* document, double value);
C_API CJsonValue* c_json_value_new_string (CJsonDocument* document, CStringView value);
C_API CJsonValue* c_json_value_new_array (CJsonDocument* document);
C_API CJsonValue* c_json_value_new_object (CJsonDocument* document);

/** @brief 设置文档根值。值必须属于同一文档。 */
C_API int c_json_document_set_root (CJsonDocument* document, CJsonValue* value);

/**
 * @brief 将文档序列化为 UTF-8 文本。
 * @param document: 有效 JSON 文档。
 * @param flags: 序列化选项。
 * @param size: 可选输出字节数，不包含结尾 NUL。
 * @return 成功时返回拥有型文本；使用 c_free() 释放。
 */
C_API char* c_json_document_to_data (const CJsonDocument* document, CJsonWriteFlags flags, size_t* size);

/** @brief 将当前值序列化为 UTF-8 文本；结果使用 c_free() 释放。 */
C_API char* c_json_value_to_data (const CJsonValue* value, CJsonWriteFlags flags, size_t* size);

/** @brief 获取 JSON 值类型。 */
C_API CJsonType c_json_value_type (const CJsonValue* value);

/** @brief 获取布尔值；非布尔值返回 false。 */
C_API bool c_json_value_get_bool (const CJsonValue* value);

/** @brief 获取有符号整数；类型不匹配或输出无效返回 -1。 */
C_API int c_json_value_get_int64 (const CJsonValue* value, int64_t* result);

/** @brief 获取无符号整数；类型不匹配或输出无效返回 -1。 */
C_API int c_json_value_get_uint64 (const CJsonValue* value, uint64_t* result);

/** @brief 获取双精度数；类型不匹配或输出无效返回 -1。 */
C_API int c_json_value_get_double (const CJsonValue* value, double* result);

/** @brief 获取字符串借用视图；非字符串返回空视图。 */
C_API CStringView c_json_value_get_string (const CJsonValue* value);

/** @brief 按键获取对象成员；返回借用值。 */
C_API CJsonValue* c_json_object_get (const CJsonValue* object, CStringView key);

/** @brief 按 JSON Pointer 获取嵌套值；返回借用值。 */
C_API CJsonValue* c_json_pointer_get (const CJsonValue* value, CStringView pointer);

/** @brief 获取数组元素数量。 */
C_API size_t c_json_array_size (const CJsonValue* array);

/** @brief 按索引获取数组元素；返回借用值。 */
C_API CJsonValue* c_json_array_get (const CJsonValue* array, size_t index);

/** @brief 修改标量值；值必须是当前文档中的值。 */
C_API int c_json_value_set_null (CJsonValue* value);
C_API int c_json_value_set_bool (CJsonValue* value, bool result);
C_API int c_json_value_set_int64 (CJsonValue* value, int64_t result);
C_API int c_json_value_set_uint64 (CJsonValue* value, uint64_t result);
C_API int c_json_value_set_double (CJsonValue* value, double result);
C_API int c_json_value_set_string (CJsonValue* value, CStringView result);

/** @brief 修改对象和数组；传入值的所有权转移到容器。 */
C_API int c_json_object_set (CJsonValue* object, CStringView key, CJsonValue* value);
C_API int c_json_object_remove (CJsonValue* object, CStringView key);
C_API int c_json_array_append (CJsonValue* array, CJsonValue* value);
C_API int c_json_array_set (CJsonValue* array, size_t index, CJsonValue* value);
C_API int c_json_array_remove (CJsonValue* array, size_t index);

/** @brief 遍历对象成员或数组元素；回调返回 true 时提前停止。 */
C_API int c_json_object_foreach (const CJsonValue* object, CJsonForeachFunc visit, void* userData);
C_API int c_json_array_foreach (const CJsonValue* array, CJsonForeachFunc visit, void* userData);

/** @brief 以先序递归遍历值；回调返回 true 时提前停止。 */
C_API int c_json_traverse (CJsonValue* root, CJsonTraverseFunc visit, void* userData);

C_END_EXTERN_C

#endif
