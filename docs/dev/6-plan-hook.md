# CHook 回调链实施计划

## 1. 目标与成功标准

- 需求级别：L3。
- 风险标签：`memory,lifecycle,public-contract,performance-critical`。
- 记录级别：独立文档。
- 目标：实现不透明 Hook 列表和节点，覆盖追加、引用、延迟销毁、may-recurse 和 check invoke。
- 成功标准：回调中销毁/追加行为稳定；数据析构恰好一次；引用保护无 UAF；公共 ABI、安装和导出完整。
- 非目标：线程安全、marshaller、排序插入、全局 Hook、对象系统和持久化。

## 2. 修改边界

- 必要文件：`src/core/hook.h/.c`、`tests/test-hook.c`、`tests/headers/hook.c`、`examples/hook.c`，
  以及构建、安装、聚合头、导出和文档接线。
- 禁止触碰：CDataSet、CNode、Quark 和既有容器实现；不新增依赖；不修改 `AGENTS.project.md`。
- 复用：现有内存 API、`C_API` ABI、项目 C99/双产物测试规范。

## 3. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 公共契约、私有结构和 RED 测试 | 缺失实现时编译/链接失败，独立头通过 | 完成 |
| 2 | 列表/节点追加、ID、引用和基础销毁 | 所有权、ID、重复销毁和析构次数测试 | 完成 |
| 3 | invoke、may-recurse、check 和延迟销毁 | 自销毁、销毁后续、追加不入快照、嵌套调用测试 | 完成 |
| 4 | 构建、安装、聚合头、示例和导出接线 | dev CTest、C99/C++、安装消费者、精确导出 | 完成 |
| 5 | 发布门禁与提交 | ASan/UBSan、格式、cppcheck、Hook clang-tidy、全量关键链路 | 完成 |

## 4. 验证与残余风险

- 必须运行 dev/ASan/UBSan、Hook 单测、独立头、聚合头、C++、安装消费和导出检查。
- 需要覆盖回调重入、自销毁、外部 ref 保活、列表 free 和失败分支。
- LSan 因当前 ptrace 环境限制未启用；Windows、macOS、Android、Valgrind 未验证。
- 不建立线程测试；不并发访问 HookList 是明确公共契约，性能基线留待后续。
