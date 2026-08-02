# GLib core J.1 编译型 Glob Pattern 首切片总结

> 文档元数据
> - 文件编号：115
> - 文档类型：summary
> - 文件路径：docs/dev/115-summary-glib-core-j1.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `CGlobPattern` 不透明对象。
- 新增模式创建、复制、释放、复用匹配和相等判断 API。
- 保留既有 `c_glob_match()` 一次性匹配 API 和字节语义。

## 2. 公共契约

- 创建时复制模式文本，模式对象不借用输入。
- 支持既有 `*`、`?`、字符类和反斜杠转义；非法模式创建失败并设置 `EILSEQ`。
- 对象不包含 locale、Unicode 或文件系统语义；不承诺 GLib 内部布局或 ABI 兼容。

## 3. 验证结果

- Glob 静态/共享测试、独立头、导出和安装消费者纳入回归。
- ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入本阶段验证。
