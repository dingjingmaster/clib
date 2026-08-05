#ifndef CLIB_TIME_ZONE_H
#define CLIB_TIME_ZONE_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CTimeZone
{
    int32_t offsetSeconds;
} CTimeZone;

typedef struct _CTimeZoneRules CTimeZoneRules;

/** 初始化 UTC 时区。 */
C_API int c_timezone_init_utc (CTimeZone* timezone);
/** 初始化固定 UTC 偏移时区。 */
C_API int c_timezone_init_fixed (CTimeZone* timezone, int32_t offsetSeconds);
/** 获取当前系统时区的当前偏移。 */
C_API int c_timezone_init_current (CTimeZone* timezone);
/** 读取固定偏移秒数。 */
C_API int c_timezone_get_offset (const CTimeZone* timezone, int32_t* offsetSeconds);
/** 判断两个固定时区是否具有相同偏移；参数无效时返回 false 并设置 errno。 */
C_API bool c_timezone_equal (const CTimeZone* left, const CTimeZone* right);
/** 计算固定时区偏移哈希；参数无效时返回 0 并设置 errno。 */
C_API size_t c_timezone_hash (const CTimeZone* timezone);
/** 创建系统 zoneinfo 中的不可变命名时区规则对象。 */
C_API CTimeZoneRules* c_timezone_rules_new (const char* name);
/** 按时区标识符创建规则对象；与 c_timezone_rules_new() 等价。 */
C_API CTimeZoneRules* c_timezone_rules_new_identifier (const char* identifier);
/** 创建 UTC 规则对象。 */
C_API CTimeZoneRules* c_timezone_rules_new_utc (void);
/** 创建当前系统本地命名规则对象；无法发现本地规则时返回 ENOTSUP。 */
C_API CTimeZoneRules* c_timezone_rules_new_local (void);
/** 创建固定 UTC 偏移规则对象。 */
C_API CTimeZoneRules* c_timezone_rules_new_offset (int32_t offsetSeconds);
/** 增加命名时区规则对象引用。 */
C_API CTimeZoneRules* c_timezone_rules_ref (CTimeZoneRules* rules);
/** 释放命名时区规则对象。 */
C_API void c_timezone_rules_free (CTimeZoneRules* rules);
/** 释放命名时区规则对象一个引用；与 free 具有相同的单引用行为。 */
C_API void c_timezone_rules_unref (CTimeZoneRules* rules);
/** 返回规则对象中的时区名借用字符串，直到 rules 释放前有效。 */
C_API const char* c_timezone_rules_get_identifier (const CTimeZoneRules* rules);
/** 按 Unix 秒查询历史偏移和夏令时状态。 */
C_API int c_timezone_rules_get_offset (const CTimeZoneRules* rules, int64_t unixSeconds, int32_t* offsetSeconds,
                                       bool* isDst);
/** 查询指定 Unix 秒是否处于夏令时；语义等同于 get_offset 的 DST 输出。 */
C_API int c_timezone_rules_is_daylight_savings (const CTimeZoneRules* rules, int64_t unixSeconds, bool* isDst);
/** 查询 unixSeconds 所在的 offset/DST 区间，区间为 [startSeconds, endSeconds)。 */
C_API int c_timezone_rules_get_interval (const CTimeZoneRules* rules, int64_t unixSeconds, int64_t* startSeconds,
                                         int64_t* endSeconds, int32_t* offsetSeconds, bool* isDst);
/** 获取 transition 数量。 */
C_API int c_timezone_rules_get_transition_count (const CTimeZoneRules* rules, size_t* count);
/** 按索引读取 transition；索引从 0 开始，返回切换时间、前后 offset 和新 DST 状态。 */
C_API int c_timezone_rules_get_transition (const CTimeZoneRules* rules, size_t index, int64_t* transitionSeconds,
                                           int32_t* oldOffsetSeconds, int32_t* newOffsetSeconds, bool* newIsDst);
/** 返回指定瞬时对应的时区缩写，例如 EST/EDT；结果借用 rules。 */
C_API int c_timezone_rules_get_abbreviation (const CTimeZoneRules* rules, int64_t unixSeconds,
                                             const char** abbreviation);
/** 查询 unixSeconds 之后的下一次 transition；没有后续 transition 时返回 -1/ENOENT。 */
C_API int c_timezone_rules_get_next_transition (const CTimeZoneRules* rules, int64_t unixSeconds,
                                                int64_t* transitionSeconds, int32_t* oldOffsetSeconds,
                                                int32_t* newOffsetSeconds, bool* newIsDst);
/** 查询 unixSeconds 之前的上一次 transition；没有更早 transition 时返回 -1/ENOENT。 */
C_API int c_timezone_rules_get_previous_transition (const CTimeZoneRules* rules, int64_t unixSeconds,
                                                    int64_t* transitionSeconds, int32_t* oldOffsetSeconds,
                                                    int32_t* newOffsetSeconds, bool* newIsDst);
C_API int c_timezone_rules_get_offsets (const CTimeZoneRules* rules, int32_t* offsets, size_t capacity, size_t* count);

C_END_EXTERN_C

#endif
