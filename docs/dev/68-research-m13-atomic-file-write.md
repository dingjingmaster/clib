# M13 原子文件写入调研

`c_file_write_all()` 已能覆盖写入，但写入过程中目标文件可能暂时暴露部分内容。首切片增加 `c_file_write_all_atomic()`：在目标路径同目录创建独占临时文件，完整写入并关闭后使用 POSIX `rename()` 或 Windows `MoveFileExA()` 替换目标。

临时文件创建失败、写入失败、关闭失败或替换失败时删除临时文件，原目标保持不变。输入缓冲区仍由调用方拥有；空数据会原子替换为零长度文件。不实现 fsync/FlushFileBuffers 断电持久化承诺、权限继承策略或备份文件。
