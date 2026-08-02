# M13 递归目录创建计划

- 增加 `c_directory_create_parents()` 公共 API。
- 实现 POSIX/Windows 路径分隔符扫描、已有目录复用和普通文件冲突错误。
- 增加嵌套目录、重复调用和失败路径回归测试，接入导出与安装验证。
- 运行格式、全量 CTest、TSan、ASan/UBSan 和动态依赖检查。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
