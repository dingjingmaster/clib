# GLib core C.5 历史时区与夏令时调研

## 结论

当前不实现历史时区、夏令时和名称解析。现有 `CTimeZone` 是固定偏移值类型，
`CDateTime` 保存瞬时值和显式偏移，不持有平台时区句柄；该契约稳定且不依赖
外部数据库。

## 风险与边界

- POSIX 的系统 tzdata 通常通过 libc/zoneinfo 提供，但数据版本、部署路径和
  `TZ` 环境影响不能直接成为 clib 的隐式 ABI。
- Windows 的时区规则来源和标识符不同，不能用 POSIX zoneinfo 假定等价语义。
- DST 缺口/重复本地时间、历史前置日期、名称别名、数据更新和解析失败都必须
  先冻结；仅增加 `timezone_name` 字符串会隐藏这些取舍。
- 若内置 tzdata，需要来源版本、哈希、许可证、安装 NOTICE、更新机制和体积
  门禁；若依赖平台数据库，则必须声明平台结果可能变化。

## 建议

后续先选择“固定内置数据”或“显式平台数据库后端”之一，设计不暴露平台句柄的
引用型时区对象和明确的 ambiguous/nonexistent local time 策略，再实现历史查询。
本次不修改 CDateTime/CTimeZone ABI。
