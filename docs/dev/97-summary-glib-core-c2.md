# GLib core C.2 公历日期首切片总结

> 文档元数据
> - 文件编号：97
> - 文档类型：summary
> - 文件路径：docs/dev/97-summary-glib-core-c2.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `CDate` 固定布局值类型，范围为公历 1..9999 年。
- 完成月份天数、闰年、日期合法性、比较、日期差和按天加减。
- 使用项目内置公历序列转换，不调用平台 locale、时区或非标准日期 API。
- 接入静态库、共享库、聚合头、独立头、安装消费者和导出白名单。

## 2. 公共契约

- `c_date_days_between(left, right)` 返回 `right - left` 的天数。
- `c_date_add_days()` 失败时不修改原日期；超出 1..9999 年范围的结果被拒绝。
- `CDate` 不包含时区或时间部分；DateTime、历史时区偏移和格式化解析尚未在本切片实现。

## 3. 验证结果

- Linux 全量 CTest：283/283。
- CDate ASan/UBSan：3/3；TSan：2/2。
- 静态/共享 CDate Valgrind：0 errors、0 leaks。
- `format-check`、`analyze`、导出和安装消费者通过。

Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

继续 C2：设计 `CDateTime` 的 UTC/local 构造、微秒精度、比较与加减；随后再冻结 `CTimeZone` 的平台历史偏移和解析失败语义。
