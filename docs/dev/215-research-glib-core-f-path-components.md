# GLib core F.8 路径分量调研

## 结论

可在现有 `path` 模块增加纯字符串 `c_path_basename()` 和 `c_path_dirname()`，
返回调用方拥有副本，不访问文件系统。

## 冻结边界

- NULL 参数返回 `EINVAL`；空路径和无目录路径的 dirname 返回 `.`。
- basename 去除尾部分隔符并返回最后分量；根路径返回根分量。
- dirname 去除尾部分隔符，保留根；多个分隔符、`.` 和 `..` 不做语义解析，
  规范化由 `c_path_buf_normalize()` 单独负责。
- Windows 同时识别 `/` 与 `\\`；不解析 UNC、设备路径、短名称或符号链接。
- 返回字符串由调用方使用 `c_free()` 释放。
