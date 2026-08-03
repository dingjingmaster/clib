# Research：GLib core 完整能力对齐下一阶段

## 基线与目标

基线为 `/data/source/glib/glib` 的 GLib `2.89.3-2-gde87424ab` 公开 core 头文件。
clib 的目标是功能和可复用语义对齐，不复制 GLib 函数名、ABI、对象布局或第三方运行时依赖。

现有首切片已覆盖基础内存/同步、UTF-8/Unicode、固定编码、字符串/容器、路径/目录、
Variant 基础值、Context/Source、Process、解析器和系统工具。当前剩余差距集中在六个完整模型，
而非简单函数数量不足。

## 六方向研究结论

### GVariant 完整类型系统

当前只有 b/d/x/t/s、Tuple、Array 和部分类型签名。需要补齐完整基本类型、Maybe、Dictionary、
Variant 包装、容器类型约束、builder/iterator 和可选 canonical 编解码。必须明确不承诺 GLib
GVariant 二进制兼容，避免把内部序列化格式变成 ABI。

### DateTime/TimeZone 历史规则

当前 DateTime 保存 Unix 微秒和固定偏移，TimeZone 只有 UTC/固定偏移/当前偏移。需要选择平台时区数据库
或内置数据的后端、版本和许可证，定义历史偏移、DST、歧义/不存在本地时间、格式化/解析和对象生命周期。
不能只增加一个“按名称查偏移”函数而不定义数据版本与更新策略。

### MainContext/Source 可扩展模型

当前支持固定 Source、Custom trigger、Poll、优先级和一次性 dispatch。需要冻结 prepare/query/check/
dispatch、ready time、attach/detach、thread-default context、invoke_full、跨线程销毁和 poll FD
所有权；不能把现有固定 Source 强行改成可迁移对象。

### 文件类型/符号链接安全模型

当前文件 API 不提供类型查询或符号链接操作，临时目录递归清理也已延期。需要统一 POSIX lstat/openat
与 Windows reparse point/junction 的语义、follow/no-follow、特殊文件、根路径保护、竞态、权限和错误映射。
路径字符串拼接递归删除不满足安全要求。

### Process owning reaper/process group

当前 Process 支持同步 wait、共享 wait、管道、terminate 和 Child Source 借用边界。需要独立 owning
reaper 生命周期、取消/回收关系、POSIX process group、Windows Job Object、退出状态传播和多调用者关闭规则。
不得让后台线程隐式接管现有普通 Process 的所有权。

### 容器和 KeyFile/Bookmark 补齐

当前容器、KeyFile、Bookmark 已有稳定子集。后续应逐模块补齐低风险纯内存能力：容器排序/边界/批量操作、
KeyFile include/locale/list/错误位置、Bookmark 应用/分组/时间/访问次数/序列化；格式保持和 locale 语义
必须独立冻结，不能以“兼容 GLib”笼统承诺。

## 总体结论

六方向需要按依赖顺序拆成独立 L3 子计划：先 GVariant，再 DateTime/TimeZone 与 MainContext/Source，
随后文件系统安全和 Process 生命周期，最后容器/KeyFile/Bookmark。每个方向在进入 Code 前必须有独立
Research/Plan、公共契约、静态/共享测试、导出/安装消费者和 Linux sanitizer 门禁。
