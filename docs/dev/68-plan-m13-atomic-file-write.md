# M13 原子文件写入计划

- 增加 `c_file_write_all_atomic()` 公共声明。
- 使用 POSIX `open(O_CREAT|O_EXCL)`/`rename` 与 Windows `_open`/`MoveFileExA` 实现同目录临时文件替换。
- 固化 NULL、空数据、唯一临时名、失败清理和目标替换语义。
- 增加静态/共享原子写入回归、导出和安装消费者覆盖。
- 运行格式、全量 CTest、TSan、ASan/UBSan 和动态依赖检查。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
