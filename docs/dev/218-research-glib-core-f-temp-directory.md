# Research：GLib core F.11 临时目录

## 结论

现有 `c_file_create_temp()` 只覆盖临时文件；`c_directory_create()` 与
`c_directory_create_parents()` 不能提供唯一且竞争安全的临时目录。F.11 适合增加一个
独立的 `c_directory_create_temp()`，不改变既有目录创建语义。

## 约束

- POSIX 使用 `mkdtemp()`，由系统在临时目录下以 `0700` 创建唯一目录。
- Windows 使用临时目录下的候选路径和原子 `CreateDirectoryA()`，碰撞时重试。
- 成功返回调用方拥有的窄字符路径；调用方负责删除空目录并释放路径。
- 不递归删除内容，不解析路径，不跟踪符号链接。
- `path == NULL` 返回 `EINVAL`；任意失败不改写输出位置，也不留下本 API 创建的目录。
- API 不承诺线程间共享目录内容；唯一性由平台原子创建保证。

## 不纳入本切片

递归临时树清理、自动清理生命周期、随机前缀配置和 Unicode/宽字符 Windows 路径留待独立设计。
