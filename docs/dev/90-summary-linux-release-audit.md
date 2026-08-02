# Linux 发布审计结论摘要

> 文档元数据
> - 文件编号：90
> - 文档类型：summary
> - 文件路径：docs/dev/90-summary-linux-release-audit.md
> - 文档版本：v1.0.0
> - 完成日期：2026-08-02
> - 关联需求：完成 Linux 范围的最终发布审计
> - 关联调研：docs/dev/90-research-linux-release-audit.md
> - 关联计划：docs/dev/90-plan-linux-release-audit.md

## 1. 最终结果

- 原始需求：核对许可证/第三方源码、CPack 与安装消费者、导出符号、动态依赖、版本文档和过期状态。
- 最终方案：保留仓库内 PCRE2/Unicode 数据，新增 Unicode NOTICE，复用同一 CMake install/CPack 清单，并完成 Linux 证据复核。
- 完成状态：完成（Linux 范围）。
- 需求变更：按用户要求未执行 Windows、macOS、Android 和远端 CI。

## 2. 关键改动

- 修改文件：`cmake/install.cmake`、`src/3thrd/unicode-idna/NOTICE.md`、发布/核心模块/历史验证文档。
- 代码逻辑改动：无；未新增公共符号或 ABI。
- 发布产物：安装树和 CPack TGZ 同时包含 clib、PCRE2 和 Unicode IDNA 许可/声明文件。
- 许可证审计：PCRE2 10.47、Unicode IDNA 17.0.0 的来源、版本、哈希和条款链接均有仓库记录。

## 3. 安全门禁结果

| 项 | 结论 |
|----|------|
| 风险矩阵 | L4 |
| 风险标签 | release / public-contract / system / external-effect |
| 验证范围 | 全量 Linux + 发布关键链路 |
| 命令权限 | C2 |
| 高风险项 | 有：非 Linux 平台和远端 CI 未验证 |
| 破坏性操作 | 无 |
| 用户已有修改 | 无 |
| 用户确认事项 | 不测 Windows/macOS/Android，不接入远端 CI |
| 副作用/风险 | 无运行时依赖变化；CPack/安装包新增 NOTICE 文件 |

## 4. 验证结果

- 验证环境：Linux x86_64。
- 执行验证：全量 CTest `265/265`；CPack TGZ 构建；安装后消费者；版本静态/共享；公共头消费者；`exports_shared`；`nm -D` 非公共符号筛查；`ldd`；已有 TSan、ASan/UBSan、Valgrind、cppcheck、clang-tidy 和 clang-format 证据复核。
- 结果：通过。共享库运行时仅依赖 libc 和动态加载器；未发现系统 PCRE2、ICU 或 libidn 依赖；PCRE2 内部符号未进入动态导出。
- 文档结果：清理 Node 泄漏、Valgrind 未安装、Unicode 许可证未审计、M8/PCRE2 未完成和 ThreadPool 设计待评审等已确认过期描述；非 Linux 未验证描述保留为真实残余风险。
- 未执行验证项：Windows、macOS、Android 和远端 CI。
- 残余风险：跨平台行为、未承诺的 M12–M15 高级契约和后续 Unicode 数据升级仍需单独评审。

## 6. 后续事项

- 发布前继续保持 `src/3thrd` 来源哈希与 NOTICE 同步。
- 若启用跨平台发布，再单独执行对应工具链和 CI 验证；不将本次 Linux 结果外推到其他平台。
