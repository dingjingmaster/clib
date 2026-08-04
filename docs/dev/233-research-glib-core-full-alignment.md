# Research：GLib core 完整能力对齐

## 路由结论

- 需求级别：L4
- 风险标签：`memory,lifecycle,concurrency,public-contract,config-format,data-migration,system,performance-critical,release`
- 验证范围：全量；每个工作包增加受影响模块、静态/共享、安装消费者、导出和相应 sanitizer/Valgrind 验证
- 记录级别：独立 Research/Plan/Summary 文档
- 目标基线：`/data/source/glib/glib` 当前公开 core 头文件

## 目标边界

本需求将 clib 的 GLib core 参考子集从“首切片/高级切片”推进到可复用的完整语义模型。完整对齐指功能、所有权、错误、线程和格式语义对齐，不指函数名、对象布局、二进制 ABI 或所有历史 deprecated API 兼容。

继续保持：C99、`c_` 命名、C ABI、不依赖系统 GLib/ICU/libidn/PCRE2 运行时、现有 ABI 默认不变、现有 clib canonical Variant 格式不改写为 GLib wire format。

明确不包含：GObject/GType、GIO 文件对象和网络栈、GLib 测试框架、私有头、deprecated 兼容别名、非 Linux 实际验证；本轮纳入 GIOChannel 这一独立的同步流/编码/缓冲能力，不纳入完整 GIO。

## 现状与主要差距

1. GVariant 已有基本值和容器，但类型签名、类型兼容、字典视图、完整迭代器、canonical 序列化和 normal-form 仍不完整。
2. DateTime 已有 Unix 微秒和 TZif 历史偏移，但缺少解析、格式化、时区区间、名称/缩写和完整时区转换。
3. Context/Source 已有任务、timer、poll 和 custom source，但仍缺少统一 prepare/query/check/dispatch、thread-default、source 生命周期和可迁移模型。
4. File/Directory/PathBuf 已有安全类型查询、符号链接读取和递归删除，但缺少目录定位、完整临时文件、路径操作、权限/文件工具和平台编码语义。
5. Regex/Scanner/Markup/Option 只有稳定子集，缺少配置、增量、回调、替换、完整错误和命令行上下文模型。
6. KeyFile/BookmarkFile 已有内存模型和部分 XBEL/KeyFile round-trip，但缺少文件 I/O、格式注释/include、完整错误域和剩余字段语义。
7. Checksum 只有 SHA-256/HMAC 子集；字符集转换是固定编码子集；日志只有显式 router；随机和 locale/gettext 仍缺少 GLib 风格完整模型。

## 推荐技术路线

### GVariant

先建立不可变类型签名树，支持基本类型、数组、tuple、dict-entry、maybe、variant 和 dictionary；再让 builder、iterator、lookup 和 serializer 统一消费该类型树。序列化继续使用 clib 自有 canonical 格式，新增版本/校验边界但不声称 GLib GVariant wire compatibility。

### DateTime/TimeZone

复用现有 TZif 解析器，增加 transition interval 查询和命名时区对象；DateTime 继续用 Unix 微秒作为瞬时值，另存时区/offset 展开信息。解析和格式化先固定 ISO-8601/C locale 子集，locale 本地化格式另作为明确能力，不依赖全局 locale 状态。

### Checksum/Charset/GIOChannel

Checksum 采用 clib 自有算法上下文和追加式 API，补齐 MD5、SHA-1、SHA-384、SHA-512、CRC32 及统一 digest 输出；保留既有 SHA-256/HMAC API。Charset 继续使用显式编码名，不把进程全局 locale 隐式引入公共 API。GIOChannel 仅实现同步文件/FD 流、缓冲、编码和行读取模型，保留与 CChannel 的边界，不扩展为 GIO 文件对象或网络栈。

### MainContext/Source

在现有 Context/Source 上增加统一 source vtable、pollfd 快照和生命周期引用；保留旧构造函数 ABI，通过扩展构造函数接入 prepare/check/dispatch、ready time、attach/detach、destroy notify 和 thread-default 查询。跨线程销毁使用显式同步契约。

### 文件系统

按 FileUtils、Directory、PathBuf 分包。优先补纯路径和目录定位 API，再补临时文件/目录、读写全部内容、权限和目录迭代控制；保持 no-follow 安全默认，不把 POSIX 和 Windows reparse point 静默伪装成同一能力。

### 解析器和配置

Regex 增加编译 flags、match info、replace/split；Scanner 增加配置和 symbol table；Markup 增加增量 context 和 destroy/error 回调；Option 增加完整类型、context/group/help 和 callback。每个模型独立错误枚举和失败输出不变契约。

### KeyFile/Bookmark/系统能力

增加文件加载/保存前先冻结错误域、原子写入和注释/include 保留策略；Bookmark 完善 XBEL 字段和 URI 文件 I/O。HMAC 增加可复用对象；日志增加 writer 链；随机增加对象状态和系统源边界；locale/gettext 先提供显式命名查询和仓库内 mo/plural 能力，不伪造完整系统 locale 数据库。

## 关键风险

- 公共 ABI 增加必须采用追加式 API，不能修改现有结构体布局或函数语义。
- 序列化和配置格式属于持久化边界，必须保留旧格式读取并为新格式增加 round-trip 向量。
- Source、HMAC、日志和随机对象均涉及生命周期或并发；不得把回调执行期间的销毁隐式安全化。
- 文件系统操作存在路径竞态和平台差异；无法证明安全的能力应标记为受限，而不是扩大承诺。
- “完整”按本 Research 列出的稳定子集定义；GObject/GIO 文件对象和网络栈、deprecated 和跨平台验证继续排除；GIOChannel 按新增稳定子集纳入。

## Research 结论

七个方向可以按既定顺序独立实现，但不能作为一个不可分割的大补丁交付。每个方向必须先有对应 Plan、契约测试和安装/导出接线，再单独提交；任何无法稳定冻结的 GLib 边缘语义保留为明确非目标。
