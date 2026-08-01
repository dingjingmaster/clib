# CAlgorithm 排序与搜索实施计划

## 1. 目标与边界

- 需求级别：L2；风险标签：`memory,public-contract,performance-critical`。
- 目标：实现连续数组的 `c_sort()` 与 `c_binary_search()`，完成 core 发布接线。
- 必要文件：`src/core/algorithm.h/.c`、测试、独立头、聚合头、构建/安装/导出接线、
  `docs/dev/modules/core.md` 和 `docs/dev/README.md`。
- 禁止触碰：Hook、CDataSet、既有容器实现；不新增第三方依赖，不修改项目覆盖层。

## 2. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 公共契约、RED 测试和独立头 | 缺失实现时编译/链接失败 | 完成 |
| 2 | qsort 包装与迭代二分查找 | 模型、边界、无效参数和失败原子性测试 | 完成 |
| 3 | 构建、安装、聚合头和精确导出 | 静态/动态、C99/C++、安装消费者、ABI | 完成 |
| 4 | 发布门禁、模块文档和提交 | dev/ASan/UBSan、格式、cppcheck、clang-tidy | 完成 |

## 3. 验证与残余风险

- 必须覆盖 dev 全量 CTest、ASan/UBSan、独立头、聚合头、C++、安装消费和导出检查。
- LSan 若受当前 ptrace 环境限制则记录并使用 `detect_leaks=0`；Windows、macOS、Android、Valgrind 未验证。
- libc qsort 的稳定性和比较器合法性不由本 API 保证；大型数据性能基准留待后续。
