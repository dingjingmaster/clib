# M14 进程管道读取超时总结

## 结果

- 新增 `c_process_read_stdout_timeout()` 和 `c_process_read_stderr_timeout()`。
- POSIX 使用 `poll` 等待数据或 EOF；Windows 使用命名管道可读性检查和平台等待。
- 无数据达到截止时间返回 `-1` 并设置 `ETIMEDOUT`，不消费管道数据且不修改输出参数。
- EOF 返回成功并设置传输字节数为 0；既有阻塞读取、stdin 写入和管道所有权保持不变。
- 未引入新的系统依赖库或第三方源码。

## 验证

- `process_static`、`process_shared`、`header_process`：3/3 通过。
- 导出与安装消费者定向链路：5/5 通过。
- ASan、UBSan、TSan 进程关键链路：各 5/5 通过。
- 全量 CTest：263/263 通过。
- `format-check`、`git diff --check` 和动态依赖检查通过。
