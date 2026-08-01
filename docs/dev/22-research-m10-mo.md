# M10 GNU MO 内存目录调研

参考 GNU MO 二进制目录格式与本地 GLib gettext 入口，首切片只实现内存加载和查询，不调用系统 gettext、不读取 locale 或文件系统。

支持 little/big endian、版本 0、原文/译文表边界校验、UTF-8 调用方视图和带 NUL 分隔的复数译文。未命中时返回调用方 msgid 副本；复数首版采用 `n == 1` 选择第一项，否则第二项。
