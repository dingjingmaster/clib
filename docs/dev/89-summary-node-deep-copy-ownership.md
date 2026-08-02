# CNode 深复制所有权修复总结

> 文档元数据
> - 文件编号：89
> - 文档类型：summary
> - 文件路径：docs/dev/89-summary-node-deep-copy-ownership.md
> - 完成日期：2026-08-02
> - 关联调研：[89-research-node-deep-copy-ownership.md](89-research-node-deep-copy-ownership.md)
> - 关联计划：[89-plan-node-deep-copy-ownership.md](89-plan-node-deep-copy-ownership.md)

## 1. 最终结果

- 原始需求：确认 CNode 深复制泄漏根因，补充释放规范测试并完成 Linux 验证。
- 最终方案：修正测试复制回调的 NULL 处理，明确复制结果必须兼容来源节点析构回调，并增加析构次数断言。
- 完成状态：完成。

## 2. 关键改动

- 未修改 `src/core/node.c`；证据表明泄漏来自测试回调而非实现。
- `c_node_copy_deep()` 的非 NULL 复制数据由来源节点析构回调释放；NULL 来源且无析构回调时不分配复制数据。
- ThreadPool 新 ABI 的导出、安装和版本记录已在 ASan 全量清零后复核；静态库和共享库均包含 `c_thread_pool_new_with_result()` 与 `c_thread_pool_get_failure()`，导出、安装消费者、C99/C++ 头文件和版本测试通过，版本仍为 `0.1.0`。

## 3. 验证结果

- 验证环境：Linux。
- 执行验证：普通、TSan、ASan/UBSan 全量 CTest 各 265/265；Valgrind 全量 265/265；analyze、format-check、ThreadPool 导出/安装/版本复核通过。
- 结果：ASan/UBSan 全量不再报告 `node_static/node_shared` 泄漏；Valgrind 全量 0 errors、0 definite/indirect/possibly lost blocks。
- 未执行验证项：Windows、macOS、Android 和远端 CI。
- 残余风险：非 Linux 平台和远端 CI 未执行。
