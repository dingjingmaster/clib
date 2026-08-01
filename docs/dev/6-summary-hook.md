# CHook 回调链开发结论摘要

> 文档元数据
> - 文件编号：6
> - 文档类型：summary
> - 文档版本：v1.0.0
> - 完成日期：2026-08-01
> - 关联调研：[6-research-hook.md](6-research-hook.md)
> - 关联计划：[6-plan-hook.md](6-plan-hook.md)

## 1. 最终结果

- 原始需求：继续 M5，实现不透明 Hook 回调链。
- 最终方案：列表持有 Hook 引用，调用时增加临时引用；摘除不立即释放，最后引用释放后
  执行数据析构；普通/检查型回调分开注册，may-recurse 控制嵌套调用。
- 完成状态：完成。
- 需求变更：无；首版不提供线程安全、marshaller、全局 Hook 或对象系统集成。

## 2. 关键改动

- 新增 `src/core/hook.h/.c`、Hook 单测/独立头/示例，接入 CMake、安装、聚合头、导出白名单。
- 测试覆盖：引用保活、自销毁、销毁后续、追加不进入当前调用、递归屏蔽/允许、检查回调
  false 自动摘除和普通/检查 Hook 共存。
- 计划偏差：无；一次定向测试发现普通 invoke 调用了空的检查回调，已修复为按回调类型跳过。

## 3. 安全门禁结果

| 项 | 结论 |
|----|------|
| 风险矩阵 | L3 |
| 风险标签 | `memory,lifecycle,public-contract,performance-critical` |
| 验证范围 | 模块或关键链路 |
| 高风险项 | 有：回调重入、延迟释放、公共 ABI 和安装发布 |
| 破坏性操作 | 无 |
| 用户已有修改 | 无；开始阶段工作区干净 |
| 用户确认事项 | 无 |
| 副作用/风险 | HookList 不提供线程安全；回调中释放列表是禁止场景 |

## 4. 验证结果

- Linux dev CTest：129/129 通过。
- ASan/UBSan CTest：129/129 通过（`detect_leaks=0`）。
- format-check、cppcheck、Hook 单文件 clang-tidy、C99/C++、安装消费者、精确导出通过。
- 未执行：LSan（ptrace 限制）、TSan（Hook 明确不提供线程安全）、Valgrind、Windows、macOS、Android。

## 5. 后续事项

- 未建立大型 Hook 链性能基准。
- M5 的 CNode、CDataSet、CHook 均已完成；后续进入路线中的 M6 算法能力或按用户新需求推进。
