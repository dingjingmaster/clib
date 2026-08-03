# GLib core E.1–E.3 字符串能力复核

## 复核范围

本次复核覆盖 `CString`、`CStringArray`、`CStrvBuilder`、`CStringPool` 和
`CStringChunk` 的公共头、实现、独立头测试、静态/共享库测试、安装消费者、
导出检查，以及 `docs/dev/3-plan-glib-foundation.md`、模块文档和 E.1–E.3
Research/Plan/Summary。

## 结论

E 阶段当前范围已满足，不新增 E.4 功能切片。原始 M3 规划中的
`CStringPool` 已具备批量存储、清空和按字节去重；E.3 新增的 `CStringChunk`
是一个更小的追加型稳定地址池，保留“不清空、不去重”的明确边界。两者存在
插入能力重叠，但语义不同：需要清空或 intern 使用 `CStringPool`，只需单一
所有者和追加借用指针使用 `CStringChunk`。

## 契约审计

- `CString`：单一所有者、可变 NUL 终止字节串；允许内嵌 NUL，不隐式验证
  UTF-8；接管和消费仅在成功时转移；需要分配的修改操作保持强失败保证。
- `CStringArray`：数组拥有元素；普通追加复制、`append_take` 仅成功接管，
  `append_many` 和导出失败保持原对象；`to_strv` 成功消费数组。
- `CStrvBuilder`：引用计数增减线程安全；内容修改不承诺并发安全；追加复制/
  接管和 `end` 导出边界清晰。
- `CStringPool`：单一所有者、按需固定块、清空使借用指针失效，普通插入不去重，
  intern 按完整字节值去重；不承诺并发修改安全。
- `CStringChunk`：单一所有者、按需固定块、插入返回 chunk 释放前稳定的借用
  指针；允许内嵌 NUL、不去重、不验证 UTF-8，失败不改变已有内容。
- 所有上述公共对象均为不透明 C99 ABI；独立头、聚合头、安装消费者和共享库
  精确导出均已有覆盖。

## 缺口与处理

发现的缺口仅为文档一致性：此前 `CStringArray`、`CStringPool` 的模块级契约
未与 `CString`/`CStringChunk` 并列记录，原始 M3 路线也未标明 `CStringChunk`
这一追加型变体。已在模块文档和路线说明中补齐。未发现需要新增 ABI、修改
所有权语义或增加 UTF-8 校验的实现缺口。

## 证据与残余风险

字符串定向静态/共享、独立头、导出和安装消费者共 17/17 通过；此前普通、
ASan/UBSan、TSan 全量 CTest 均为 301/301，Valgrind 10/10，format-check、
cppcheck 和 clang-tidy 通过。当前验证仍为 Linux；LSan 受 ptrace 环境限制，
未启用 leak 检测。不同可变对象实例可跨线程独立使用，同一对象仍需调用方同步。
