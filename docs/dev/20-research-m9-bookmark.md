# M9 Bookmark 内存 XBEL 调研

本切片参考本地 GLib `GBookmarkFile` 的 URI、标题和描述契约，使用项目已有 XML-like Markup、URI 和 UTF-8 能力实现，不链接 GLib 或系统 XML 库。

首版范围是内存中的 XBEL 子集：URI 项、标题、描述、实体转义、加载和序列化。文件读写、应用注册、分组、图标、时间字段和路径搜索留待后续切片。
