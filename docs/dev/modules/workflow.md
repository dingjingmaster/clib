# workflow 模块文档

> 文档元数据
> - 文档类型：module
> - 文件路径：docs/dev/modules/workflow.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-05
> - 维护范围：GitHub Actions workflow 与项目级 Agent 工作流规则

## 1. 模块边界

- 职责：维护 `.github/workflows/ci.yml` 的跨平台构建、测试和格式检查入口，以及项目级 Agent 工作流约束的本地记录。
- 非职责：不定义 clib 公共 C API、源码实现、发布产物内容或远端仓库策略。
- 相关代码路径：`.github/workflows/ci.yml`、`AGENTS.project.md`。
- 相关长期文档：`docs/overview-product-dev.md`、`docs/dev/2-task-project-workflow.md`。

## 2. 当前行为

- GitHub Actions 的 Linux 编译 job 使用 GitHub 支持的 `ubuntu-latest` 宿主，并在 `ubuntu:18.04` job container 内执行配置、构建和 CTest。
- Linux 编译容器显式安装 `build-essential`、`git`、`ninja-build`，并安装固定版本 CMake 3.27.9，以满足仓库 `CMakePresets.json` 的 CMake 3.20+ 要求。
- Linux 编译容器使用 `git fetch` 检出当前 `GITHUB_SHA`，避免 Node-based checkout action 在 Ubuntu 18.04 用户态内受到 glibc 版本限制。
- `format-check` 独立为 `format` job，在 `ubuntu-latest` 上执行，避免 Ubuntu 18.04 默认 clang-format 版本过旧影响格式门禁。
- macOS、Windows 和 Android job 维持各自原有 runner 与构建步骤。

## 3. 关键约束

- 兼容性要求：不能直接使用已退役或不在 GitHub 托管 runner 列表中的 `ubuntu-18.04` runner label；需要 Ubuntu 18.04 用户态时使用 container。
- 稳定性要求：Linux 编译链关键工具版本在 workflow 中显式化，避免依赖宿主预装工具漂移。
- 禁止触碰范围：未获明确授权时不自动推送、不改写历史、不回退或删除用户已有工作。

## 4. 验证方式

| 场景 | 验证命令/步骤 | 备注 |
|------|---------------|------|
| Workflow 语法 | `python3 -c 'import yaml; yaml.safe_load(open(".github/workflows/ci.yml"))'` | 本地有 PyYAML 时执行 |
| Diff 空白 | `git diff --check` | 覆盖 YAML 和文档格式 |
| Linux CI | GitHub Actions `linux` job | 在 `ubuntu:18.04` 容器内执行 CMake dev preset 和 CTest |
| 格式门禁 | GitHub Actions `format` job | 在 `ubuntu-latest` 上执行 `format-check` |

## 5. 故障模式与修复记录

| 日期 | 类型 | 现象/需求 | 处理结果 | 验证 |
|------|------|-----------|----------|------|
| 2026-08-05 | fix | Linux 需要使用 Ubuntu 18.04 编译，但 GitHub 托管 runner 不再提供 `ubuntu-18.04` label | Linux job 改为 `ubuntu-latest` 宿主 + `ubuntu:18.04` container；容器内用 `git fetch` 检出源码；格式检查拆分为独立 job | YAML 解析、`git diff --check` |

## 6. 变更记录

| 日期 | 关联提交/文档 | 变更 | 影响 |
|------|---------------|------|------|
| 2026-08-05 | 本次 workflow 修复 | Linux CI 编译环境固定为 Ubuntu 18.04 容器，格式检查独立执行 | 解决 18.04 编译需求并保留格式门禁 |
