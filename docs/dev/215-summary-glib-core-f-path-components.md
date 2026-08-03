# GLib core F.8 路径分量总结

## 完成内容

- 新增 `c_path_basename()` 和 `c_path_dirname()`。
- 返回调用方拥有的字符串副本，保持纯字符串和跨平台分隔符边界。
- 完成独立头、导出和路径回归测试接线。

## 验证

普通、ASan/UBSan、TSan 全量 CTest 均为 301/301；format-check、导出检查和安装消费者通过。
