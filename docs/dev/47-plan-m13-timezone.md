# M13 时区基础计划

- 增加 `c_timezone_current_offset()` 公共 API。
- 提供 POSIX/Windows 当前本地时区偏移实现，使用平台时区数据库处理夏令时。
- 接入聚合头、构建、安装、导出和独立头测试。
- 验证静态/共享、参数错误、偏移范围、CTest、sanitizer、格式和安装消费者。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
