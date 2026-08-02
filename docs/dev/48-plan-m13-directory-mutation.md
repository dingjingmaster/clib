# M13 目录修改计划

- 增加 `c_directory_create()` 和 `c_directory_remove()` 公共 API。
- 提供 POSIX/Windows 单层目录创建与空目录删除。
- 接入导出和行为测试，覆盖创建、删除和失败路径。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
