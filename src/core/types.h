#ifndef CLIB_TYPES_H
#define CLIB_TYPES_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 不接收参数的无返回值回调函数。
 */
typedef void (*CVoidFunc) (void);

/**
 * @brief 销毁调用方关联数据的回调函数。
 * @param data: 需要销毁的数据，是否可为 NULL 由保存该回调的 API 约定。
 */
typedef void (*CDestroyNotify) (void* data);

/**
 * @brief 带调用方数据的无返回值回调函数。
 * @param data: 回调数据。
 * @param userData: 调用方数据。
 */
typedef void (*CFunc) (void* data, void* userData);

/**
 * @brief 同时接收键、值和调用方数据的回调函数。
 * @param key: 键数据。
 * @param value: 值数据。
 * @param userData: 调用方数据。
 */
typedef void (*CHFunc) (void* key, void* value, void* userData);

/**
 * @brief 比较两个值的回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
typedef int (*CCompareFunc) (const void* left, const void* right);

/**
 * @brief 带调用方数据的值比较回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @param userData: 调用方数据。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
typedef int (*CCompareDataFunc) (const void* left, const void* right, void* userData);

/**
 * @brief 判断两个值是否相等的回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @return 两个值相等时返回 true，否则返回 false。
 */
typedef bool (*CEqualFunc) (const void* left, const void* right);

/**
 * @brief 带调用方数据的值相等判断回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @param userData: 调用方数据。
 * @return 两个值相等时返回 true，否则返回 false。
 */
typedef bool (*CEqualDataFunc) (const void* left, const void* right, void* userData);

/**
 * @brief 计算值的哈希码。
 * @param value: 需要计算哈希码的值。
 * @return value 对应的哈希码。
 */
typedef size_t (*CHashFunc) (const void* value);

/**
 * @brief 深复制指针值的回调函数。
 * @param source: 来源值。
 * @param result: 接收拥有型复制结果的位置；结果必须能由来源节点的数据析构回调释放。
 * @param userData: 调用方数据。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 当 source 为 NULL 且来源节点没有析构回调时，回调必须返回 NULL 结果。
 */
typedef int (*CCopyFunc) (const void* source, void** result, void* userData);

/**
 * @brief 初始化固定大小目标元素的复制回调函数。
 * @param source: 来源元素地址。
 * @param destination: 已清零的目标元素地址。
 * @param userData: 调用方数据。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时回调必须自行清理已写入 destination 的资源。
 */
typedef int (*CElementCopyFunc) (const void* source, void* destination, void* userData);

/**
 * @brief 同步访问容器元素的回调函数。
 * @param value: 当前元素值。
 * @param userData: 调用方数据。
 * @note 回调期间不得结构性修改正在遍历的容器。
 */
typedef void (*CVisitFunc) (void* value, void* userData);

C_END_EXTERN_C

#endif
