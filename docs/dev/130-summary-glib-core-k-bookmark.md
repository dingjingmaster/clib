# GLib core K.4 Bookmark 查询首切片

## 状态

已完成。

## 实现内容

- 新增 `c_bookmark_file_size()`。
- 新增 `c_bookmark_file_get_uris()`，返回按条目顺序排列的拥有型 URI 快照。
- 查询结果使用 `c_strv_free()` 释放，失败不修改输出参数。

## 验证

- Bookmark 静态/共享测试和共享库导出检查通过。
- 覆盖条目数量、URI 顺序和快照释放。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
