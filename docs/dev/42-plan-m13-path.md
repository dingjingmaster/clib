# M13 路径基础计划

- 增加 `c_path_is_absolute()` 和 `c_path_join()` 公共 API。
- 提供 POSIX/Windows 分隔符和绝对路径判断语义。
- 使用 checked arithmetic 保证拼接长度溢出时强失败。
- 接入聚合头、构建、安装、导出和独立头测试。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
