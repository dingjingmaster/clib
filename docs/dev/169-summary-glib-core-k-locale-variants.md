# GLib core K.17 locale 变体首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_locale_variants()`。
- 支持 language、territory、codeset、modifier 组件的降级组合。
- 返回拥有型列表，保持输入项和 GLib 顺序，不访问外部 locale 数据库。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
