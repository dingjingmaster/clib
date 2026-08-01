# CNode 节点树实施计划

## 路由与最小边界

- 需求级别：L3。
- 风险标签：`memory,lifecycle,public-contract,performance-critical`。
- 记录级别：独立文档，编号 4。
- 仅新增 CNode 头、实现、测试和必要的构建/安装/聚合头/导出/示例/文档接线。
- 不修改既有容器实现，不引入第三方依赖，不同时实现关联数据或 Hook。

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 新增 `CNode` 公共/私有契约和 RED 测试 | 缺失接口编译/链接失败；头文件消费检查 | 待开始 |
| 2 | 实现构造、数据所有权、父子/兄弟链接、unlink 和位置操作 | 所有权、环检测、边界和失败原子性测试 | 待开始 |
| 3 | 实现复制、深度/数量查询和四种遍历 | 确定性树模型、过滤、最大深度和 deep-copy 回滚测试 | 待开始 |
| 4 | 接入聚合头、安装、示例、导出和文档 | 静态/动态、C99/C++、安装消费、精确导出 | 待开始 |
| 5 | 完成发布门禁并提交 | dev/ASan/UBSan/LSan、格式、clang-tidy、cppcheck | 待开始 |

## 拟定文件边界

- `src/core/node.h/.c`、`src/core/node-private.h`
- `tests/test-node.c`、`tests/headers/node.c`
- `examples/node.c`
- 必要的 `CMakeLists.txt`、`examples/CMakeLists.txt`、`cmake/install.cmake`、
  `src/clib.h`、`tests/check-exports.cmake`
- `README.md`、`docs/dev/modules/core.md`、`docs/dev/README.md`、
  `docs/dev/3-plan-glib-foundation.md`

## 完成标准

- 节点结构保持不透明，detached/attached 状态和环检测可证明。
- 数据析构恰好一次；unlink 不析构；销毁整棵子树不泄漏。
- 遍历顺序、过滤和最大深度在模型测试中稳定。
- deep copy 任一分配/复制失败时，源树不变且目标临时树完整回滚。
- 所有公共符号精确导出，私有节点辅助不导出。

