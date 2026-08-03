# Plan：GLib core F.11 临时目录

1. 在 `directory.h/.c` 增加 `c_directory_create_temp(char**)`。
2. POSIX 采用 `mkdtemp()`；Windows 采用 `CreateDirectoryA()` 原子竞争重试。
3. 在目录测试中覆盖成功打开、删除、空输出参数和导出符号。
4. 更新 core 模块文档、GLib core 缺口计划和开发索引。
5. 执行静态/共享库、安装消费者、全量 CTest、Sanitizer、格式和导出检查。

## 冻结契约

路径由调用方使用 `c_free()` 释放；目录由调用方使用 `c_directory_remove()` 删除。创建成功后目录为空。
失败保持 `*path` 原值不变；不存在递归清理或跨线程内容同步保证。
