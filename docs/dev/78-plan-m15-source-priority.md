# M15 Source 调度优先级计划

## 路由结论

- 需求级别：L3。
- 风险标签：`concurrency, lifecycle, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 最小修改边界

- `src/core/source.h`：新增一个公共 setter 声明和契约注释。
- `src/core/source.c`：增加原子优先级字段、编码读写和统一投递辅助函数；仅
  替换 Source 自身的 Context 投递点。
- `tests/test-source.c`：增加优先级 API 的参数、setter 与事件顺序回归。
- `tests/check-exports.cmake`：登记新增导出符号。
- `docs/dev/modules/core.md`、`docs/dev/README.md` 及本任务文档：记录稳定
  契约、索引和验证结果。

不修改：Context 排序实现、Source 生命周期/构造函数、平台事件后端、公共对象
布局、`AGENTS.project.md`、第三方源码和系统依赖。

## 执行清单

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 增加 Source priority API 与内部原子投递 | 编译、定向 Source 测试 | 完成 |
| 2 | 覆盖 setter 参数、跨线程投递顺序和旧行为兼容 | Source 静态/共享 CTest | 完成 |
| 3 | 接入导出、头文件、模块文档和索引 | 全量 CTest、导出/安装消费者、文档检查 | 完成 |
| 4 | 执行 ASan/UBSan/TSan、Valgrind、静态分析并提交 | 关键链路发布门禁 | 完成 |

## 成功标准

- 默认 Source 行为保持不变。
- setter 对无效参数返回 false 并设置 `EINVAL`。
- 已入队任务不被重排，后续任务使用最新优先级。
- 静态/共享库、导出、安装消费者和 Linux 关键 sanitizer 通过。

执行状态：已完成。Linux 全量 CTest 265/265、Source 静态/共享及导出通过，
ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy 和 clang-format 均通过。
