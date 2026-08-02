# M13 环境变量计划

- 增加 `c_environment_get/set/unset` 公共 API。
- 提供 POSIX/Windows 实现，统一变量名校验、缺失变量 `ENOENT` 和覆盖语义。
- 接入聚合头、构建、安装、导出和独立头测试。
- 验证静态/共享、空值、覆盖、删除、格式和安装消费者。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
