# Summary：GLib core F.12 临时目录递归清理

## 结果

完成递归临时目录清理的安全与跨平台审计。由于符号链接、Windows reparse point、路径竞态、根路径保护、
部分失败和并发修改语义尚未冻结，本阶段不增加代码或 ABI，F.12 延期。

## 保持的契约

`c_directory_remove()` 仍只删除空目录；`c_directory_create_temp()` 仍要求调用方显式清理内容，
不承诺自动或递归清理。
