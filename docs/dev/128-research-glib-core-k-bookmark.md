# GLib core K.4 Bookmark 查询能力调研

## 状态

Research 完成，选择不涉及复杂元数据的 URI 查询首切片。

## 现状与差距

clib `CBookmarkFile` 已支持 UTF-8 XBEL 子集、URI、标题和描述，但缺少条目数量和 URI 快照；GLib 还提供应用、分组、图标、MIME、访问时间等大量元数据。

## 决策

- 先增加 `size` 和 URI 快照查询，复用现有条目顺序。
- 快照字符串由 clib 分配，调用方使用 `c_strv_free()` 释放；失败不修改输出参数。
- 不引入时间、应用、分组、图标、MIME 或文件读写契约。
