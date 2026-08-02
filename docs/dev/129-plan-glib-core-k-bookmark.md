# GLib core K.4 Bookmark 查询首切片计划

## 目标

为现有内存 Bookmark 子集增加条目数量和 URI 快照查询。

## 公共契约

- `c_bookmark_file_size()` 对 NULL 返回 0；有效对象返回当前条目数。
- `c_bookmark_file_get_uris()` 返回按文件顺序排列的拥有型 URI 数组。
- URI 数组使用 `c_strv_free()` 释放；失败时不修改 `values` 和 `count`。
- 查询不改变 Bookmark 对象，不访问文件系统，不承诺并发修改安全。

## 明确排除

- 暂不实现 GLib 的应用、分组、MIME、图标、访问时间、私有标志和文件读写。
