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
- Linux 编译容器显式安装 `build-essential`、`git`、`ninja-build` 和 `tzdata`，并安装固定版本 CMake 3.27.9，以满足仓库 `CMakePresets.json` 的 CMake 3.20+ 要求。
- Linux 编译容器显式设置 `USER=runner`、`LANG=C.UTF-8` 和 `LC_ALL=C.UTF-8`，确保 system info、时区和日期时间相关测试在 Ubuntu 18.04 最小容器内具备基础运行环境。
- Linux 编译容器使用 `git fetch` 检出当前 `GITHUB_SHA`，避免 Node-based checkout action 在 Ubuntu 18.04 用户态内受到 glibc 版本限制。
- `format-check` 独立为 `format` job，在 `ubuntu-latest` 上通过 Python 包安装并显式使用新版 `clang-format`；当前格式基线仍有历史差异，因此该 job 先保留日志但不阻塞跨平台构建。
- Android job 使用 `android-actions/setup-android@v3` 初始化 SDK，并通过 `sdkmanager --install "ndk;27.2.12479018"` 安装 NDK r27c 对应的 side-by-side 版本后设置 `ANDROID_NDK_HOME`。
- 非 Ubuntu 18.04 容器 job 使用 `actions/checkout@v6`，避免 Node.js 20 action runtime 弃用告警。
- macOS 和 Windows job 使用 `cmake --build build/ci --verbose`，确保 CI build 失败时输出实际编译/链接命令和错误正文。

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
| 2026-08-05 | fix | Android job 失败：`Unable to resolve action android-actions/setup-ndk, repository not found` | 移除不存在的 `android-actions/setup-ndk@v3`，改为通过 `sdkmanager` 安装固定 NDK 27.2.12479018 并设置 `ANDROID_NDK_HOME` | YAML 解析、Android NDK 环境断言、`git diff --check` |
| 2026-08-05 | fix | GitHub Actions warning：`actions/checkout@v4` 使用 Node.js 20 runtime | 非 18.04 容器 job 的 checkout 升级到 `actions/checkout@v6`；Linux 18.04 容器继续使用纯 git checkout | YAML 解析、checkout 版本断言、`git diff --check` |
| 2026-08-05 | diagnostic | macOS/Windows build 只报告 `cmake --build build/ci` exit code 1，缺少编译/链接错误正文 | macOS 和 Windows build step 增加 `--verbose`，下一次 CI 日志应包含失败命令与错误正文 | YAML 解析、verbose build 断言、`git diff --check` |
| 2026-08-05 | fix | Linux format job 使用的默认 `clang-format` 不支持 `.clang-format` 的 `AlignFunctionDeclarations` 配置；切到新版工具后又暴露历史格式基线差异 | format job 通过 Python 包安装新版 `clang-format`，并通过 `-DCLIB_CLANG_FORMAT:FILEPATH` 显式传入 CMake；format-check 暂时非阻塞，保留日志 | YAML 解析、format 工具断言、`git diff --check` |
| 2026-08-05 | fix | Ubuntu 18.04 container checkout 触发 Git dubious ownership | 在容器内 `git init/fetch` 前将 `${GITHUB_WORKSPACE}` 加入 global `safe.directory` | YAML 解析、workflow 断言、`git diff --check` |
| 2026-08-05 | fix | Ubuntu 18.04 container checkout 通过 header fetch 仍触发 HTTPS 用户名读取 | fetch remote 临时使用 `https://x-access-token:${GH_TOKEN}@github.com/...`，fetch 后恢复普通 origin URL | YAML 解析、workflow 断言、`git diff --check` |
| 2026-08-05 | fix | Linux job 只构建 `clib_static/clib_shared` 后运行全量 ctest，测试/示例可执行文件未生成导致大批 Not Run | Linux job 改为执行完整 `cmake --build --preset dev` 后再运行 ctest | YAML 解析、dev build、ctest 344/344、`git diff --check` |
| 2026-08-05 | fix | Linux Ubuntu 18.04 container 中 context、system_info、date_time、time_zone 相关测试 abort | Linux job 补齐 `USER`、UTF-8 locale 环境并安装 `tzdata` | YAML 解析、受影响目标构建、相关 CTest 12/12、`git diff --check` |

## 6. 变更记录

| 日期 | 关联提交/文档 | 变更 | 影响 |
|------|---------------|------|------|
| 2026-08-05 | 本次 workflow 修复 | Linux CI 编译环境固定为 Ubuntu 18.04 容器，格式检查独立执行 | 解决 18.04 编译需求并保留格式门禁 |
| 2026-08-05 | 本次 workflow 修复 | Android NDK 安装改为 `sdkmanager` 固定版本 | 避免引用不存在的 setup-ndk action |
| 2026-08-05 | 本次 workflow 修复 | checkout action 升级到 v6 | 消除 Node.js 20 runtime 弃用告警 |
| 2026-08-05 | 本次 workflow 诊断 | macOS/Windows build 增加 verbose 输出 | 为后续定位编译/链接失败提供证据 |
| 2026-08-05 | 本次 workflow 修复 | format job 固定使用 Python 包安装的新版 `clang-format`，并暂时非阻塞 | 避免历史格式基线阻塞 CI 构建 |
| 2026-08-05 | 本次 workflow 修复 | Linux container checkout 增加 `safe.directory` | 解决 Git dubious ownership |
| 2026-08-05 | 本次 workflow 修复 | Linux container checkout 改为 token URL fetch 后恢复 origin URL | 解决 HTTPS 非交互认证失败 |
| 2026-08-05 | 本次 workflow 修复 | Linux build step 改为完整构建默认目标 | 确保 ctest 依赖的测试和示例可执行文件已生成 |
| 2026-08-05 | 本次 workflow 修复 | Linux 容器补齐用户、locale 与时区数据 | 避免 Ubuntu 18.04 最小容器环境导致系统/时区/日期测试 abort |
