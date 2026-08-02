# M13 文件映射计划

- 增加 `CFileMapping`、`c_file_mapping_open/data/size/free` 公共 API。
- 提供 POSIX/Windows 只读映射实现，统一空文件和失败清理语义。
- 接入聚合头、构建、安装、导出和独立头测试。
- 验证静态/共享、映射内容、长度、释放、CTest、sanitizer 和安装消费者。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
