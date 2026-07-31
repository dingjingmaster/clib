# clib Core Foundation 开发结论摘要

> 文档元数据
> - 文件编号：1
> - 文档类型：summary
> - 文件路径：docs/dev/1-summary-core-foundation.md
> - 文档版本：v1.0.0
> - 完成日期：2026-07-31
> - 关联需求：建立 clib 0.1.0 的首个可交付 core 构建切片
> - 关联调研：不适用；设计事实见 docs/dev/modules/core.md
> - 关联计划：docs/dev/1-plan-core-foundation.md

## 1. 最终结果

- 原始需求：以纯 ISO C99 和 CMake 实现 GLib 定位的独立 C 库基础，首个
  切片同时提供静态库、动态库、版本 API 和 libc 兼容内存 API。
- 最终方案：同一显式源码列表分别构建 `clib_static`、`clib_shared`，
  生成并安装 `<clib/clib.h>` 视图，通过 `clib::static`、
  `clib::shared` 提供 CMake 消费目标。
- 完成状态：实现完成；Linux 主机要求的构建、测试、安装消费、sanitizer、
  静态分析和格式验证均通过。
- 需求变更：文件名统一为小写字母和中划线；项目启用原地开发和阶段自动
  提交规则。后者由编号 2 的独立工作流任务记录。

## 2. 关键改动

- 修改文件：新增根 CMake、presets、core 公共头与源码、安装/分析模块、
  CTest、外部消费工程、示例和开发配置；更新 README 与长期开发文档。
- 代码逻辑改动：
  - 直接生成自包含 `version.h`，保持编译期和运行时版本一致。
  - `c_malloc`、`c_calloc`、`c_realloc`、`c_free` 直接透传 C Runtime。
  - 动态库默认隐藏符号，只导出八个 `C_API` 公共函数。
  - 显式安装四个公共头、两种库和 CMake package。
  - 提供严格警告、ASan/UBSan/LSan、Valgrind、clang-tidy、cppcheck 和
    clang-format 入口。
- 影响的使用场景：C99/C++11 调用、静态/动态链接、安装后
  `find_package()` 消费、内存交叉释放和版本查询。
- 不影响的使用场景：字符串、字节、容器、平台层、事件循环、I/O、对象
  系统和图形模块尚未实现。
- 计划偏差：
  - 示例目标使用 `example_memory_static/shared`，避免与内存测试目标重名。
  - preset schema 版本 2 显式使用 Ninja，以保持 CMake 3.20 兼容。
  - sanitizer 编译选项保持私有；两种插桩库公开链接要求，使安装消费者能
    正确链接运行时。
  - Valgrind 和非 Linux 平台工具链不可用，仅验证缺失工具路径并记录命令。

## 3. 安全门禁结果

| 项 | 结论 |
|----|------|
| 风险矩阵 | L3：公共 C API/ABI、内存和安装发布链路 |
| 风险标签 | memory, public-contract, release |
| 验证范围 | 模块或关键链路 |
| 命令权限 | C0/C1；阶段提交按项目覆盖层执行 C2 |
| 高风险项 | 内存交叉释放、符号可见性、安装消费和 sanitizer 运行时传播 |
| 破坏性操作 | 无；安装测试只重建 build-tree 下受边界检查的临时目录 |
| 用户已有修改 | `.gitignore` 在 Task 6 出现外部修改，暂停后经用户明确确认一并提交 |
| 用户确认事项 | 已确认原地开发、阶段自动提交和 `.gitignore` 提交范围 |
| 副作用/风险 | 本地产生阶段提交；未推送、改写历史或写入系统安装目录 |

## 4. 验证结果

- 验证环境：Linux 7.1.4 x86_64、CMake 4.3.4、GCC/G++ 15.3.0、
  Ninja 1.13.2、LLVM 22.1.8、cppcheck 2.18.2。

| 验证项 | 命令 | 结果 |
|--------|------|------|
| 严格开发构建 | `cmake --preset dev && cmake --build --preset dev` | 通过 |
| 开发测试 | `ctest --preset dev` | 14/14 通过 |
| sanitizer | `cmake --preset asan && cmake --build --preset asan && ctest --preset asan` | 14/14 通过 |
| Clang 主机构建 | Clang/Clang++ 22.1.8 严格警告构建与 CTest | 14/14 通过 |
| 静态分析 | `cmake --build build/dev --target analyze` | clang-tidy、cppcheck 通过 |
| 格式检查 | `cmake --build build/dev --target format-check` | 通过且未改写文件 |
| 导出符号 | CTest `exports_shared` | 精确导出八个公共函数 |
| 安装消费 | CTest `install_consumer` | C99 静态和 C++11 动态消费者通过 |
| 缺失 Valgrind | `cmake --build build/dev --target memcheck` | 按设计返回明确缺失工具错误 |
| 文档与补丁 | `git diff --check`、Markdown/占位符检查 | 通过 |

- 未执行验证项：真实 Valgrind MemCheck、Windows/MSVC、macOS、Android
  NDK、MSVC ASan。
- 残余风险：未执行的平台不能声明正式验证；Windows 动态 CRT、Mach-O
  导出解析和 Android 交叉编译仍需对应环境证据。

## 5. Bug 修复验证

- 不适用：本需求是新功能实施。实施期间发现的 preset schema 和 sanitizer
  消费链接问题均由原失败路径验证后修正，结果记录在 core 模块文档。

## 6. 后续事项

- 技术债：在 CI 或对应主机补齐 Windows、macOS、Android 和 Valgrind
  验证。
- 后续建议：在当前 core foundation 上按独立计划实现字符串、字节和容器，
  不提前扩展 allocator 抽象。
- 关联提交：
  - `4ee8e36`：双库版本基础。
  - `cc533b7`：libc 兼容内存 API。
  - `cc7f093`：公共头、C++ ABI 与导出符号验证。
  - `2a5f57c`：安装 package 与外部消费。
  - `ee9a84d`：双链接示例与 README。
  - `b932a16`：警告、sanitizer 与泄漏检查入口。
  - Task 7 的分析、格式和最终文档由本摘要所在提交记录。
