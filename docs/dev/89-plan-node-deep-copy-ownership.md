# CNode 深复制所有权修复计划

> 文档元数据
> - 文件编号：89
> - 文档类型：plan
> - 文件路径：docs/dev/89-plan-node-deep-copy-ownership.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-02
> - 关联调研：[89-research-node-deep-copy-ownership.md](89-research-node-deep-copy-ownership.md)

## 1. 目标与成功标准

- 修正 Node 测试复制回调对 NULL 来源的错误分配。
- 增加深复制非 NULL 数据的析构次数规范断言。
- 成功标准：普通、TSan、ASan/UBSan、Valgrind、全量 CTest、analyze 和 format-check 通过。

## 2. 修改边界

- 修改 `tests/test-node.c`、`src/core/types.h`、`src/core/node.h`。
- 更新 Node 模块文档、开发索引、89 号 Research/Plan/Summary 和 88 号 ThreadPool 总结的残余验证描述。
- 不修改 `src/core/node.c`，不新增 ABI，不引入依赖，不执行 Windows/macOS/Android 或远端 CI。

## 3. 安全门禁摘要

| 项 | 结论 |
|---|---|
| 风险矩阵结论 | L3 |
| 风险标签 | bug-e2, memory, lifecycle, public-contract, release |
| 验证范围 | 全量 |
| 记录级别 | 独立文档 |
| 命令权限 | C0/C1；提交按项目默认规则执行 |
| 高风险开发门禁 | 是：内存生命周期与公共契约 |
| 破坏性操作 | 否 |
| 用户确认事项 | 无 |
| 止损/回滚方案 | 仅回退本次相关文件；不触碰用户无关修改 |

## 4. Bug 修复计划

- 复现方式：在 ASan/LSan 下运行 `node_static` 或 `node_shared`。
- 证据等级：E2。
- 根因：`copy_int()` 为 NULL 叶节点分配数据，但来源节点没有析构回调。
- 修复：NULL 来源返回 NULL；非 NULL 深复制数据使用来源节点析构回调，并通过计数器验证释放。

## 5. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 修正复制回调与公共所有权注释 | Node 定向测试、格式检查 | 已完成 |
| 2 | 增加深复制释放次数规范断言 | Node 普通/TSan/ASan-UBSan | 已完成 |
| 3 | 回归全量 Linux 验证 | CTest、Sanitizer、Valgrind、analyze、format-check | 已完成 |
| 4 | 复核 ThreadPool 新 ABI 导出/安装/版本记录 | 导出、安装消费者、版本测试和文档审计 | 已完成 |

## 6. 验证计划

- 基础验证：Node 静态/共享及普通全量 CTest。
- 高风险验证：TSan、ASan/UBSan、Valgrind、静态分析和格式检查。
- 发布验证：ThreadPool 新符号、安装消费者、版本测试、导出白名单和版本文档。
- 验证环境：Linux；Windows、macOS、Android 和远端 CI 不执行。
- 残余风险：非 Linux 工具链与平台行为仍未验证；远端 CI 不执行。
