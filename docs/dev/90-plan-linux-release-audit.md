# Linux 发布审计开发计划

> 文档元数据
> - 文件编号：90
> - 文档类型：plan
> - 文件路径：docs/dev/90-plan-linux-release-audit.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-02
> - 关联需求：完成 Linux 范围的最终发布审计
> - 关联调研：docs/dev/90-research-linux-release-audit.md

## 1. 目标与成功标准

- 任务目标：完成许可证、第三方清单、CPack/安装消费者、导出符号、动态依赖和版本文档审计。
- 成功标准：Unicode NOTICE 随 install/CPack 产物交付；安装消费者、全量 CTest、静态/共享版本与导出测试通过；`ldd` 无非预期第三方运行时依赖；过期文档状态已修正。
- 前置条件：Linux 构建目录可用，PCRE2 仍由 `src/3thrd` 提供。
- 非目标：跨平台验证、远端 CI、新 ABI 和运行时功能扩展。

## 2. 修改边界

- 最大修改范围：CMake 安装许可清单、Unicode NOTICE、发布/模块/索引文档。
- 禁止触碰范围：公共头、实现 ABI、第三方源码内容、`AGENTS.project.md`。
- 影响模块/文件：`cmake/install.cmake`、`src/3thrd/unicode-idna/NOTICE.md`、发布和历史状态文档。
- 依赖关系：CPack 复用 CMake install 清单；安装消费者复用导出的 CMake package。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L4 |
| 风险标签 | release / public-contract / system / external-effect |
| 验证范围 | 全量 Linux + CPack/安装/导出/依赖审计 |
| 记录级别 | 独立文档 |
| 命令权限 | C2 |
| 高风险开发门禁 | 是：发布产物和许可证边界 |
| 破坏性操作 | 否 |
| 用户确认事项 | 只验证 Linux；不执行非 Linux 和远端 CI |
| 止损/回滚方案 | 仅回退本次新增的 NOTICE、安装规则和文档；保留上一验证提交 |

## 5. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 核对第三方来源、版本、哈希和许可证 | `src/3thrd` 清单与源文件头 | 已完成 |
| 2 | 增加 Unicode NOTICE 并接入 install/CPack | 安装树和 TGZ 内容检查 | 已完成 |
| 3 | 复核消费者、导出、版本和动态依赖 | targeted CTest、`nm`、`ldd` | 已完成 |
| 4 | 清理过期验证描述并形成总结 | `rg` 状态检查、文档复核 | 已完成 |

## 6. 验证计划

- 基础验证：CMake 构建、全量 CTest、CPack TGZ、安装后 CMake 消费者。
- 高风险验证：静态/共享 ABI 导出、版本一致性、`nm -D`、`ldd`、Valgrind/ASan/UBSan/TSan 既有 Linux 证据复核。
- 验证环境：Linux x86_64。
- 不可执行验证项：Windows、macOS、Android 和远端 CI。
- 残余风险：非 Linux 工具链和平台行为未验证；高级 M12–M15 能力仍按矩阵标记为契约缺失或暂不实现。
