# GLib core E.1 `CStrvBuilder` 调研

## 结论

GLib `GStrvBuilder` 提供字符串向量的增量构建、引用计数和最终导出。clib 已有 `c_strv_copy()`、`c_strv_free()` 和 `CStringArray`，但没有可引用的专用 builder。新增不透明 `CStrvBuilder` 可复用既有字符串所有权规则，不需要第三方依赖。

## 契约

- 引用计数增减线程安全；同一 builder 的 add/end 修改不承诺并发安全。
- `add()` 复制输入，`add_take()` 仅成功时接管输入；builder 销毁时释放未导出元素。
- `add_many()` 先复制并预留容量，失败时不改变 builder。
- `end()` 转移当前 NUL 终止向量并清空 builder，builder 可继续追加；结果由 `c_strv_free()` 释放。
- NULL 参数和整数溢出返回 `-1` 并设置 `errno`；不使用 GLib 的全局 fatal 断言。
