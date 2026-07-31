# Doxygen 与 Makefile 入口设计

## 目标

在项目根目录提供一个轻量 `Makefile` 和一份 `Doxyfile`：

- `make` 复用现有 CMake `dev` preset 完成配置和编译。
- `make docs` 先完成 CMake 配置，再通过 `doxygen Doxyfile` 生成完整的公开
  API 文档。
- 文档包含 CMake 生成的公开 `version.h`，但不展示实现文件、内部接口、
  测试或示例。

## 方案

### Makefile

`Makefile` 只作为现有命令的薄封装，不改变 CMake 构建逻辑：

- 默认目标依赖 `build`。
- `configure` 执行 `cmake --preset dev`。
- `build` 依赖 `configure`，执行 `cmake --build --preset dev`。
- `docs` 依赖 `configure`，执行 `doxygen Doxyfile`。

本次不增加清理、安装、测试或发布目标。

### Doxyfile

文档输入限定为：

- `README.md`
- `src/clib.h`
- `src/core/*.h`
- `build/dev/include/clib/version.h`

配置针对 C 语言输出优化，以 `README.md` 为首页，生成 HTML 到
`build/docs/html/`，禁用 LaTeX。未文档化公开项保留为警告，警告写入
`build/docs/doxygen-warnings.log`。

`make docs` 的 `configure` 前置步骤保证生成的 `version.h` 存在。直接运行
`doxygen Doxyfile` 时，调用方需要已经执行过 `cmake --preset dev`。

## 错误处理

- CMake 或编译失败时，`make` 返回非零状态。
- Doxygen 未安装、配置无效或生成失败时，`make docs` 返回非零状态。
- Doxygen 普通警告写入日志但不作为失败处理，避免把现有注释缺口扩大为
  本次任务范围。

## 验证

1. 运行 `make`，确认 CMake 配置和编译成功。
2. 运行 `make docs`，确认 Doxygen 成功退出。
3. 确认 `build/docs/html/index.html` 和警告日志存在。
4. 检查生成内容包含公开 API 和版本 API，且不包含 `src/internal/` 与
   `.c` 实现详情。

