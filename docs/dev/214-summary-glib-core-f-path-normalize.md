# GLib core F.7 PathBuf 规范化总结

## 完成内容

- 新增 `c_path_buf_normalize()`，提供纯字符串路径规范化。
- 明确相对 `..` 保留、绝对根截断、平台分隔符和失败原子性。
- 完成独立头、导出、静态/共享测试接线。

## 验证

普通、ASan/UBSan、TSan 全量 CTest 均为 301/301；format-check、导出检查和安装消费者通过。
