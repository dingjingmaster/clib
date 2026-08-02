# Linux 发布审计调研报告

> 文档元数据
> - 文件编号：90
> - 文档类型：research
> - 文件路径：docs/dev/90-research-linux-release-audit.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-02
> - 关联需求：完成 Linux 范围的最终发布审计

## 1. 问题与边界

- 问题描述：确认源码、安装产物、CPack 包、公共导出和运行时依赖满足 Linux 发布门禁。
- 调研目的：发现并闭合许可证、安装消费者、符号、版本和动态依赖方面的发布缺口。
- 包含：`src/3thrd` 清单、许可证声明、CMake install/export、CPack TGZ、Linux 消费者和静态/共享产物。
- 不包含：Windows、macOS、Android、远端 CI、未定义的 M12–M15 高级 ABI。
- 非目标：改变运行时实现或新增公共符号。
- 禁止触碰范围：不修改 `AGENTS.project.md`，不执行 reset、checkout、clean 或 push。

## 2. 当前证据

- PCRE2 10.47 和 Unicode IDNA 17.0.0 均位于 `src/3thrd`，版本、来源和哈希有清单记录。
- 原安装清单包含 clib 与 PCRE2 许可文件，但缺少内置 Unicode IDNA 数据的随包版权声明；这是本次闭合的唯一实际发布缺口。
- CPack TGZ、安装后 CMake 消费者、静态/共享版本测试和精确导出测试已有覆盖。
- Linux 共享库运行时仅依赖 libc 和动态加载器，没有系统 PCRE2、ICU 或 libidn 依赖。
- `nm -D` 精确导出检查未发现 PCRE2 或内部符号；一次宽泛 `readelf` 筛选产生的疑似结果来自错误的 ELF 列筛选，不是实际导出泄漏。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵初判 | L4 |
| 风险标签 | release / public-contract / system / external-effect |
| 命令权限 | C2 |
| 高风险开发门禁 | 是：安装、许可证、ABI、依赖和发布产物 |
| 破坏性操作 | 否 |
| 用户已有修改 | 否 |
| 用户确认事项 | 已确认只做 Linux，不执行 Windows/macOS/Android 和远端 CI |

## 4. 候选方案

| 方案 | 核心思路 | 优点 | 风险/代价 | 适用条件 |
|------|----------|------|-----------|----------|
| A | 仅在仓库文档记录 Unicode 许可 | 改动最小 | 安装包仍缺少第三方声明 | 不要求分发包自洽时 |
| B | 新增 Unicode NOTICE 并复用 CMake install/CPack 清单 | 分发包包含完整来源声明，不改变 ABI | 增加一个许可说明文件 | 当前 Linux 发布审计 |

## 5. 推荐结论

- 推荐方案：B。
- 取舍理由：Unicode 生成数据已编译进库，版权声明应随安装包和 CPack 包交付；NOTICE 不复制完整上游许可文本，只保留归属、条款链接和仓库元数据入口。
- 需要进入 Plan 的关键约束：继续使用仓库内第三方源码/数据，不引入运行时系统依赖。
- 需要用户确认的问题：无。
- 后续验证方向：重建 CPack 包、重新安装并运行安装消费者，复核符号、版本、`ldd` 和全量 Linux CTest。
