# M13 文件映射调研

文件映射首切片采用只读、不透明对象：打开时完成文件大小检查和映射，调用方通过 getter 获取只读地址与长度，最后显式释放对象。空文件不调用平台映射 API，但仍返回有效对象。

POSIX 使用 `open/fstat/mmap/munmap/close`，Windows 使用 `CreateFileA/GetFileSizeEx/CreateFileMappingA/MapViewOfFile`。本切片不提供可写映射、扩展映射或持久化刷新。
