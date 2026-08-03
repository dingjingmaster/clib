# GLib core E.3 `CStringChunk` 计划

## 路由结论

- 需求级别：L3
- 风险标签：memory, lifecycle, public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 冻结块增长、借用生命周期、字节/UTF-8、失败和线程契约 | Research 与模块边界审查 | 完成 |
| 2 | 新增 `CStringChunk` 头文件和按需固定块实现 | C99 编译、边界代码审查 | 完成 |
| 3 | 接入聚合头、静态/共享库、安装头、导出白名单和测试 | CMake 构建、独立头、安装消费者、导出检查 | 完成 |
| 4 | 更新 E 阶段进度、core 文档、索引和 Summary | 文档一致性检查 | 完成 |
| 5 | 执行全量普通、ASan/UBSan、TSan、Valgrind、format 和 analyze | 发布验证门禁 | 完成 |

## 最小修改边界

- 新增 `src/core/string-chunk.h/.c`、`tests/test-string-chunk.c` 和独立头测试。
- 修改 `CMakeLists.txt`、`cmake/install.cmake`、`tests/CMakeLists.txt`、
  `src/clib.h` 完成必要接线。
- 更新 E 阶段计划、core 模块文档、`docs/dev/README.md` 和本任务 Summary。

禁止修改现有 `CString`、`CStrvBuilder` ABI，禁止新增依赖、去重缓存、并发锁或
无关字符串重构；不修改 `AGENTS.project.md`。
