# GLib core J.4 KeyFile double 与字符串列表首切片

## 状态

已完成。该切片继续使用 clib 自有内存和 ASCII 转换实现，不引入系统运行时依赖。

## 实现内容

- 新增 `c_key_file_get_double()` / `c_key_file_set_double()`，使用项目已有的 C locale 文本转换；读取要求整个值严格匹配 double 文本。
- 新增 `c_key_file_get_string_list()` / `c_key_file_set_string_list()`，使用分号分隔列表。
- 列表仅支持 `\;` 表示分号、`\\` 表示反斜杠；非法转义和末尾孤立反斜杠返回 `EILSEQ`。
- 列表结果为调用方拥有的字符串向量，使用 `c_strv_free()` 释放；空列表序列化为空文本，读取为空文本得到一个空字符串元素。
- double/列表读取失败时不修改调用方输出参数。

## 明确不实现

- 不实现 locale 变体、复杂 KeyFile 类型列表、注释保留或 GLib 全部转义兼容语义。

## 验证

- KeyFile 静态/共享测试、安装头文件测试和共享库导出检查通过。
- 覆盖 double round-trip、列表转义、空列表、非法转义及失败输出保护。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
