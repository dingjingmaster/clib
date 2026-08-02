# GLib core A.2 基础切片总结

> 文档元数据
> - 文件编号：93
> - 文档类型：summary
> - 文件路径：docs/dev/93-summary-glib-core-a2.md
> - 文档版本：v1.0.0
> - 完成日期：2026-08-02
> - 关联需求：按 GLib core 对齐计划逐步实现 A.2
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 最终结果

- 原始需求：继续执行 A 阶段公共类型、内存和错误扩展。
- 最终方案：增加通用指针清理/窃取函数和带调用方数据的回调类型；保留现有 CError 模型。
- 完成状态：完成。
- 需求变更：无。

## 2. 关键改动

- `c_clear_pointer()`：先清空拥有型指针位置，再执行析构回调，支持 NULL 和重复清理。
- `c_steal_pointer()`：取出拥有型指针并清空原位置，不执行析构。
- `CFunc`、`CHFunc`：补齐常用 user-data 回调类型。
- 导出白名单同步加入两个新函数；没有修改对象布局或错误传播规则。

## 3. 验证结果

- Linux x86_64。
- 全量 CTest：265/265。
- 内存 ASan/UBSan 定向测试：4/4。
- Valgrind MemCheck：34/34。
- 导出、安装消费者、C/C++ 头文件、format-check 和 analyze：通过。

## 4. 后续事项

- B.1 已启动：冻结原子读写、CAS、fetch 运算和位锁契约。
- Windows/macOS/Android 和远端 CI 仍不在当前验证范围。
