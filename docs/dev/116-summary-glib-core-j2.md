# GLib core J.2 URI 组件序列化首切片总结

> 文档元数据
> - 文件编号：116
> - 文档类型：summary
> - 文件路径：docs/dev/116-summary-glib-core-j2.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `c_uri_to_string()`。
- 按 `CUri` 的 scheme、authority、path、query、fragment 存在性标志重组 URI。
- 输出由 clib 分配，调用方使用 `c_free()` 释放。

## 2. 公共契约

- 输入组件只借用到函数返回；输出是独立的 NUL 终止字符串。
- 组件按原始字节拼接，不自动 percent 编码、规范化、解析相对 URI 或访问网络。
- NULL 组件只在对应长度为零时有效；长度溢出返回 `EOVERFLOW`。

## 3. 验证结果

- URI 静态/共享测试、独立头、导出和安装消费者纳入回归。
- 覆盖完整 scheme/authority/path/query/fragment round-trip。
- ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入本阶段验证。
