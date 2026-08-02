# GLib core J.3 KeyFile 标量类型首切片总结

> 文档元数据
> - 文件编号：117
> - 文档类型：summary
> - 文件路径：docs/dev/117-summary-glib-core-j3.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 KeyFile 布尔值读取/写入。
- 新增 KeyFile int64 读取/写入。
- 保留底层字符串存储和原有序列化顺序。

## 2. 公共契约

- 布尔读取接受 `true/false`、`yes/no` 和 `1/0`。
- int64 读取只接受完整十进制文本，不接受尾随字符。
- 类型解析失败返回 `EINVAL`，输出参数保持原值；缺失键仍返回 `ENOENT`。
- double、列表、locale 变体和注释保留仍不实现。

## 3. 验证结果

- KeyFile 静态/共享测试、独立头、导出和安装消费者纳入回归。
- 覆盖标量 round-trip、非法输入和失败输出保持。
- ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入本阶段验证。
