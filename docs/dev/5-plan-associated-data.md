# CDataSet 关联数据实施计划

## 1. 目标与成功标准

- 需求级别：L3。
- 风险标签：`memory,lifecycle,concurrency,public-contract,performance-critical`。
- 记录级别：独立文档。
- 目标：实现位置 + `CQuark` 的进程级关联数据，并接入 clib 的构建、安装、公共头、
  示例和发布门禁。
- 成功标准：get/set/remove/destroy/foreach 语义稳定；替换和失败路径析构恰好一次；
  回调不在锁内执行且可重入；并发访问无数据竞态；公共 ABI 和安装消费完整通过。
- 非目标：CNode 关联字段、对象系统、datalist 句柄、弱引用、持久化和隐式退出清理。

## 2. 修改边界

- 必要文件：`src/core/dataset.h/.c`、`tests/test-dataset.c`、`tests/headers/dataset.c`、
  `examples/dataset.c`，以及根/测试/示例/安装/导出/聚合头构建接线。
- 必要文档：本 Research/Plan、`docs/dev/modules/core.md`、`docs/dev/README.md`、
  `docs/dev/3-plan-glib-foundation.md`。
- 禁止触碰：CNode、CTree、CSequence 和既有 Quark 行为；不新增第三方依赖；不修改
  `AGENTS.project.md`；不删除或整体替换既有实现。
- 依赖：复用 `CQuark` 和现有内存/checked-math/内部原子能力。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L3 |
| 风险标签 | `memory,lifecycle,concurrency,public-contract,performance-critical` |
| 验证范围 | 模块或关键链路 |
| 记录级别 | 独立文档 |
| 命令权限 | C0/C1；提交按项目默认自动提交规则执行；不 push、不改历史 |
| 高风险开发门禁 | 是：C99、全局锁、指针生命周期、公共 ABI、构建/安装 |
| 破坏性操作 | 否 |
| 用户确认事项 | 无 |
| 止损/回滚方案 | 每步独立提交前验证；失败时仅回退本阶段相关文件，不触碰已提交 CNode |

## 4. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 新增公共/私有契约和 RED 测试 | 头文件消费、缺失实现时编译/链接失败 | 完成 |
| 2 | 实现位置记录、quark 查找、set/get/remove/destroy | 所有权、替换、无效输入和失败原子性测试 | 完成 |
| 3 | 实现快照 foreach 与锁外回调 | 回调重入、并发读写和析构恰好一次测试 | 完成 |
| 4 | 接入构建、安装、聚合头、示例和精确导出 | 静态/动态、C99/C++、安装消费者和导出检查 | 完成 |
| 5 | 完成发布门禁并提交 | dev/ASan/UBSan/TSan、格式、clang-tidy、cppcheck | 完成 |

## 5. 验证计划与残余风险

- 基础：定向 dataset 测试、全量 CTest、C99 独立头、聚合头、C++、静态/动态安装消费。
- 并发：现有 TSan 构建和多线程同位置/不同位置 set/get/remove 压力。
- 内存：ASan/UBSan；若 LSan 受当前 ptrace 环境限制，使用项目既有禁用泄漏检测配置并
  明确记录；析构计数器覆盖替换、移除、destroy 和回调重入。
- 静态：clang-format、cppcheck、clang-tidy、精确导出白名单。
- 未覆盖：LSan 因当前环境 ptrace 限制未启用；完整 clang-tidy 仍被既有 `node.c`/
  `sequence.c` 的 9 个 warning-as-error 阻断；Windows、macOS、Android 和 Valgrind
  未执行；全局表在进程异常终止时不保证回调执行。
