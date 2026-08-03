# GLib core E.2 `CString`/字符串块调研

## 路由结论

- 需求级别：L3
- 风险标签：memory, lifecycle, public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

clib 已有不透明 `CString` 实现和完整的首个可变字符串 API，本阶段补齐其
E.2 公共契约、边界回归和开发记录，不新增第二套字符串对象。实现保持
GLib `GString` 的关键性质，但不承诺 GLib ABI 或序列化兼容。

## 契约

- `CString` 是单一所有者对象，使用 `c_string_new*()` 创建、使用
  `c_string_free()` 释放；`new_take` 仅成功时接管输入缓冲区。
- 正文以字节计数，始终保留结尾 NUL，正文允许包含内嵌 NUL；`data`、`size`
  和 `capacity` 查询不转移所有权。
- 字节 API 不隐式验证 UTF-8，也不修改或替换非法字节；需要 Unicode 语义时
  由调用方使用现有 `c_utf8_*()` API。该选择避免把二进制/协议片段误判为文本。
- `assign`、`append`、`prepend`、`insert`、`erase`、`overwrite`、`replace`、
  `resize` 和 `reserve` 的失败保证为强保证：对象内容、长度、容量和所有权
  保持不变，并返回 `-1`/设置 `errno`。
- 内部正文可作为追加、插入、覆盖和赋值来源；必要时先复制重叠区域，再
  提交修改。借用数据在对象扩容、修改或释放后失效。
- 同一 `CString` 不承诺并发读写或并发修改安全；不同对象可由不同线程独立
  使用。该对象不引入锁、TLS、全局状态或新依赖。

## 已知边界

- 不实现按 Unicode 码点/字素的编辑，不实现 locale 转换，不实现格式化追加，
  不实现字符串块的独立共享引用类型。
- `c_string_free_to_data()` 和 `c_string_free_to_bytes()` 是消费操作，只有
  成功时才释放/转移原对象；失败时原对象保持有效。
