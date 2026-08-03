# Summary：GLib core F.11 临时目录

## 结果

已增加 `c_directory_create_temp()`。POSIX 使用 `mkdtemp()` 创建 `0700` 唯一目录，Windows 使用
`CreateDirectoryA()` 原子创建并在名称碰撞时重试。调用方拥有返回路径并负责删除空目录。

## 变更

- 更新独立头、实现、导出检查和目录测试。
- 更新 `docs/dev/modules/core.md`、`docs/dev/91-plan-glib-core-gap.md` 与 `docs/dev/README.md`。

## 验证

普通 CTest 301/301、ASan/UBSan CTest 301/301、TSan CTest 301/301、格式检查通过；
导出检查、安装消费者和内存标签测试 10/10 通过。
