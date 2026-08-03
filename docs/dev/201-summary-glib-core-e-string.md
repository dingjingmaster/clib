# GLib core E.2 `CString`/字符串块总结

## 结果

E.2 已完成。现有 `CString` 首切片经过契约审查并补充回归测试，固化为
拥有型、可变、NUL 终止的任意字节串：支持内嵌 NUL，不隐式验证 UTF-8，
修改失败保持对象状态和所有权不变，同一对象不承诺并发修改安全。

本阶段确认并保留了既有静态/共享库、聚合头、独立头、安装消费者和精确导出
接线；未新增依赖或改变公共 ABI。测试增加非法 UTF-8 原样保存与内嵌 NUL
追加覆盖。

## 验证

- 普通构建与全量 CTest：298/298。
- ASan/UBSan：298/298；默认 LSan 因本环境 ptrace 限制无法启动，使用
  `ASAN_OPTIONS=detect_leaks=0` 完成 ASan/UBSan 验证。
- TSan：298/298。
- Valgrind MemCheck：10/10。
- `format-check`、`analyze`：通过。

Windows、macOS、Android 和远端 CI 未执行。
