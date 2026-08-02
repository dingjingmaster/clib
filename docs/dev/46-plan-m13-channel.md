# M13 Channel 计划

- 增加 `CChannel`、`c_channel_open/read/write/close` 公共 API。
- 支持只读、覆盖写入和追加写入模式，统一参数、传输量和关闭语义。
- 接入聚合头、构建、安装、导出和独立头测试。
- 验证静态/共享、读写 round-trip、CTest、TSan、ASan/UBSan、格式和安装消费者。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
