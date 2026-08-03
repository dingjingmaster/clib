# GLib core E.2 `CString`/字符串块计划

## 路由结论

- 需求级别：L3
- 风险标签：memory, lifecycle, public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 固化 `CString` 所有权、字节/UTF-8 边界、失败原子性和线程契约 | Research、模块文档审查 | 完成 |
| 2 | 保留并审查现有 `CString` 实现，覆盖构造、接管、扩容、重叠来源、编辑和消费转换 | 定向 CTest、边界代码审查 | 完成 |
| 3 | 补齐独立头、聚合头、静态/共享库、安装消费者和精确导出接线 | CMake 构建、头文件消费者、安装/导出检查 | 完成 |
| 4 | 更新 E 阶段进度、core 模块文档、索引和总结 | 文档一致性检查 | 完成 |
| 5 | 执行普通、ASan/UBSan、TSan、Valgrind、format 和 analyze | 发布验证门禁 | 完成 |

## 最小修改边界

- `src/core/string.h`、`src/core/string.c`：仅修正本契约审查发现的问题；当前
  实现已覆盖 E.2 首切片，无需重写 API。
- `tests/test-string.c`、`tests/headers/string.c`：补充字节串/非法 UTF-8、失败
  保持和消费边界回归。
- `CMakeLists.txt`、`cmake/install.cmake`、`src/clib.h`：仅确认现有接线持续覆盖
  静态库、共享库、聚合头、安装头和导出白名单。
- `docs/dev/201-*.md`、`docs/dev/modules/core.md`、`docs/dev/91-plan-glib-core-gap.md`、
  `docs/dev/README.md`：沉淀稳定契约、进度和验证结果。

禁止范围：不引入新依赖、不修改公共命名规则、不改变现有 `CString` ABI、不做
无关容器或字符串格式化重构，不修改 `AGENTS.project.md`。
