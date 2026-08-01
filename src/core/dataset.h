#ifndef CLIB_DATASET_H
#define CLIB_DATASET_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef void (*CDataSetDestroyFunc) (void* data);
typedef void (*CDataSetForeachFunc) (CQuark key, void* data, void* userData);

/**
 * @brief 获取位置和键关联的数据。
 * @param location: 调用方拥有且在调用期间稳定的非 NULL 位置。
 * @param key: 有效的 CQuark 键。
 * @return 关联数据的借用指针；不存在时返回 NULL。
 */
C_API void* c_dataset_get_data (const void* location, CQuark key);

/**
 * @brief 设置位置和键关联的数据，并注册可选析构回调。
 * @param location: 调用方拥有且在关联期间稳定的非 NULL 位置。
 * @param key: 有效的 CQuark 键。
 * @param data: 由关联表保存的借用指针。
 * @param destroy: 替换或移除 data 时调用的析构回调，可为 NULL。
 * @return 成功返回 0；参数无效或分配失败返回 -1 并设置 errno。
 * @note data 为 NULL 时等价于 remove；替换的旧数据在内部解锁后析构，回调可重入本 API。
 */
C_API int c_dataset_set_data_full (const void* location, CQuark key, void* data, CDataSetDestroyFunc destroy);

/**
 * @brief 设置不带析构回调的位置和键关联数据。
 * @param location: 调用方拥有且在关联期间稳定的非 NULL 位置。
 * @param key: 有效的 CQuark 键。
 * @param data: 由关联表保存的借用指针。
 * @return 成功返回 0；参数无效或分配失败返回 -1 并设置 errno。
 */
C_API int c_dataset_set_data (const void* location, CQuark key, void* data);

/**
 * @brief 移除一个位置和键关联。
 * @param location: 关联所在的非 NULL 位置。
 * @param key: 有效的 CQuark 键。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 不存在的关联视为成功；数据析构在内部解锁后执行。
 */
C_API int c_dataset_remove_data (const void* location, CQuark key);

/**
 * @brief 移除位置上的全部关联并执行其析构回调。
 * @param location: 关联所在的非 NULL 位置。
 * @return 成功返回 0；位置无效返回 -1 并设置 errno。
 */
C_API int c_dataset_destroy (const void* location);

/**
 * @brief 遍历位置关联的快照。
 * @param location: 关联所在的非 NULL 位置。
 * @param foreachFunc: 接收借用键和数据的回调，不可为 NULL。
 * @param userData: 原样传给 foreachFunc 的用户数据。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 回调在内部解锁后执行，期间允许重入 set/remove；并发修改不进入本次快照。
 */
C_API int c_dataset_foreach (const void* location, CDataSetForeachFunc foreachFunc, void* userData);

C_END_EXTERN_C

#endif
