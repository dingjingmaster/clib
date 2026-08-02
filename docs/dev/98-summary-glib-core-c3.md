# GLib core C.3 DateTime 首切片总结

> 文档元数据
> - 文件编号：98
> - 文档类型：summary
> - 文件路径：docs/dev/98-summary-glib-core-c3.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增固定布局 `CDateTime`，保存 Unix 微秒和固定 UTC 偏移。
- 支持 UTC/固定偏移日历构造、当前 UTC、Unix 微秒往返、字段读取、偏移读取、微秒加法和瞬时比较。
- 支持 Unix epoch 前后的日期展开，复用项目内置 `CDate` 公历运算。
- 接入静态库、共享库、聚合头、独立头、安装消费者和导出白名单。

## 2. 公共契约

- 固定偏移范围为 -86400..86400 秒；构造和字段读取不访问平台时区数据库。
- 比较按 Unix 微秒瞬时值，不按显示偏移比较；加法保留原有偏移。
- 当前不承诺历史时区、夏令时、时区名称解析和跨线程并发访问。

## 3. 验证结果

- Linux 全量 CTest：286/286。
- CDateTime ASan/UBSan：3/3；TSan：2/2。
- 静态/共享 CDateTime Valgrind：0 errors、0 leaks。
- `format-check`、`analyze`、导出和安装消费者通过。

Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

继续 C2 的时区首切片：先定义 `CTimeZone` 的固定偏移和当前系统偏移契约，再决定是否引入历史规则数据；未经数据来源、版本和许可证审计不新增时区数据库。
