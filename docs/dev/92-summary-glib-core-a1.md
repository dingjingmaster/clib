# GLib core A.1 基础切片总结

> 文档元数据
> - 文件编号：92
> - 文档类型：summary
> - 文件路径：docs/dev/92-summary-glib-core-a1.md
> - 文档版本：v1.0.0
> - 完成日期：2026-08-02
> - 关联需求：按 GLib core 对齐计划逐步实现 A.1
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 最终结果

- 原始需求：开始执行 GLib core 能力对齐计划的 A 阶段。
- 最终方案：先补最小稳定基础切片，不引入清理宏、对齐分配器或新的错误模型。
- 完成状态：完成。
- 需求变更：无。

## 2. 关键改动

- `c_malloc0(size)`：增加零初始化单块分配，使用现有 C99/CRT 分配边界。
- `CCompareDataFunc`：增加带 `userData` 的比较回调类型。
- `CEqualDataFunc`：增加带 `userData` 的相等判断回调类型。
- 导出白名单：加入 `c_malloc0`，避免公共 ABI 与发布检查脱节。
- 未修改现有 `CError` 错误对象模型和对象布局。

## 3. 验证结果

- Linux x86_64。
- 全量 CTest：265/265。
- 内存静态/共享测试：通过。
- ASan/UBSan 内存定向测试：3/3 通过。
- Valgrind MemCheck：34/34 通过。
- `exports_shared`、`install_consumer`、C/C++ 头文件消费者：通过。
- `format-check`、`analyze`、`git diff --check`：通过。

## 4. 后续事项

- 继续 A.2：先研究其余公共内存、清理和错误辅助的最小契约。
- 不在 A.2 之前实现 B 阶段原子/Mutex/Condition 公共 ABI。
- Windows/macOS/Android 和远端 CI 仍不在当前验证范围。
