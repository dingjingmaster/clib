# Summary：DateTime/TimeZone 历史规则首轮对齐

## 完成内容

- 保留旧 `CTimeZone` 固定偏移 ABI，新增不可变 `CTimeZoneRules`。
- 解析系统 TZif v2/v3 zoneinfo，支持按 Unix 秒查询历史 offset/DST。
- 增加 DateTime 按规则初始化，并显式报告正常、不存在和歧义本地时间。
- 不存在/歧义时间失败且保持输出不变，不静默采用平台折叠策略。

## 验证

DateTime/TimeZone 定向、导出和安装消费者通过；普通/ASan/UBSan/TSan 全量 CTest 均为 301/301，Valgrind memory 10/10，`git diff --check` 和 format-check 通过。

## 后续

进入 221 L3 MainContext/Source 可扩展模型；locale 格式化、Windows/macOS 专用时区后端和更完整的本地时间解析留后续专项。
