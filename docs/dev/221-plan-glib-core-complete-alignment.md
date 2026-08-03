# Plan：GLib core 完整能力对齐下一阶段

## 路由结论

- 需求级别：L3
- 风险标签：`public-contract, memory, concurrency, system, security, lifecycle, release`
- 记录级别：独立文档
- 验证范围：每个子阶段定向 + 受影响套件；阶段完成时普通/ASan/UBSan/TSan/Valgrind、格式、导出和安装消费者
- 本计划范围：Research/Plan 和六方向执行入口；本轮不修改源码、不新增公共 ABI、不提交代码

## 总体成功标准

“完全对齐”定义为本计划列出的 clib 目标子集在功能、所有权、错误、线程和跨平台语义上稳定可用；不承诺
GLib 函数名、ABI、对象布局、全部边缘 API、GObject/GIO 或 GVariant 二进制兼容。

每个方向必须完成：

1. 独立 Research/Plan，冻结接口、所有权、错误、线程边界和 ABI。
2. 独立头、聚合头、静态/共享库、安装消费者和导出白名单接线。
3. 正向、失败原子性、边界和并发测试；必要时加入 fuzz/规范向量。
4. 普通 CTest、ASan/UBSan、TSan（涉及并发时）、Valgrind、格式和静态分析。
5. 更新 `docs/dev/modules/core.md`、`docs/dev/README.md`、91 gap 计划和长期开发事实。

## 依赖顺序与执行阶段

| 阶段 | 方向 | 主要修改范围 | 必须先冻结的关键问题 | 状态 |
|---|---|---|---|---|
| L1 | GVariant 完整类型系统 | `variant*.[ch]`、序列化、builder/iterator、测试 | 完整类型集合、签名语法、引用/借用、Maybe/Dictionary/Variant、深度/宽度限制、canonical 格式 | 已完成 |
| L2 | DateTime/TimeZone 历史规则 | `date*.[ch]`、时区后端、数据/许可证、测试 | 数据来源/版本、时区对象所有权、DST、歧义本地时间、格式化/解析、更新策略 | 已完成；详见 226 Research/Plan |
| L3 | MainContext/Source 可扩展模型 | `context/main-loop/source/poll`、内部调度、测试 | Source 状态机、prepare/query/check/dispatch、attach/detach、ready time、thread-default、句柄所有权 | 已完成首轮；详见 227 Research/Plan |
| L4 | 文件类型/符号链接安全模型 | `file/directory/path`、POSIX/Windows portability、测试 | follow/no-follow、lstat/openat 与 reparse point、特殊文件、竞态、根路径和错误映射 | 已完成首轮；详见 228 |
| L5 | Process owning reaper/process group | `process/source`、wait/reaper portability、测试 | 所有权转移、取消、回收线程、group/job 生命周期、退出状态、free/close 并发 | 已完成首轮；详见 229 |
| L6 | 容器和 KeyFile/Bookmark 补齐 | 容器、`key-file`、`bookmark-file`、格式测试 | 低风险纯内存 API、格式兼容边界、locale/include、应用/分组/时间字段、排序稳定性 | Research 已完成；详见 230 |

## L1：GVariant 完整类型系统

### 目标

扩展当前 `CVariantTypeSpec` 与 `CVariant`，覆盖 GLib core 中有直接基础价值的完整类型模型，
但保持 clib 自有 canonical 文本/二进制格式。

### 实施边界

- 增加 byte、定宽有符号/无符号整数、double、boolean、string、object-path、signature 等基本类型。
- 增加 Maybe、Variant 包装、Tuple、Array、Dictionary；明确字典 key 类型限制。
- 扩展 builder、iterator、精确类型查询和深度/宽度/总大小限制。
- 保持所有失败构造不泄漏、不修改输出；保留现有类型 API 兼容性。
- 禁止直接承诺 GLib GVariant wire format 或对外暴露内部布局。

### 验证

类型签名规范向量、嵌套深度/宽度、非法签名 fuzz、所有权失败路径、文本/二进制 canonical round-trip、
静态/共享/安装/导出、ASan/UBSan/Valgrind。

## L2：DateTime/TimeZone 历史规则

### 实施边界

- 先完成数据后端 Research，未冻结数据版本前不编码公共时区名称 API。
- 优先支持 UTC、固定偏移、当前本地和明确命名时区；定义历史转换与 DST 边界。
- 明确歧义/不存在本地时间的选择或错误，不隐式采用平台未记录行为。
- 增加格式化/解析前先冻结 locale、语言和时区格式边界。

### 验证

固定时区向量、DST 前后、闰年、Unix 边界、歧义/不存在时间、数据版本哈希、内存和跨平台后端测试。

## L3：MainContext/Source 可扩展模型

### 实施边界

- 设计新的扩展 Source 接口，与现有固定 Source 并存，避免改变现有 ABI。
- 明确 Source 是否拥有 Context、poll FD、用户数据和 destroy notify。
- 定义一次 dispatch/重复 dispatch、attach/detach、跨线程 invoke 和销毁同步。
- 只有在公平性和优先级饥饿边界可测试时，才增加调度承诺。

### 验证

自定义 Source 状态机、poll readiness、超时/ready time、跨线程 invoke、attach/detach、销毁竞态、TSan、
ASan/UBSan、Valgrind 和全量 CTest。

## L4：文件类型/符号链接安全模型

### 实施边界

- 先设计不跟随链接的查询和显式 follow 版本；默认不得把链接目标当普通文件。
- POSIX 优先使用目录句柄/`openat` 风格安全操作；Windows 单独处理 reparse point/junction。
- 递归删除必须有根路径拒绝、深度/数量限制、部分失败报告和竞态策略；未满足时不实现递归删除。
- 文件类型枚举、特殊文件、权限和 errno/Windows 错误映射写入契约。

### 验证

普通文件/目录/链接/断链/特殊文件、权限失败、竞态夹具、根路径保护、Windows reparse point 交叉验证。

## L5：Process owning reaper/process group

### 实施边界

- 新建 owning Process/reaper API，与现有借用 Child Source 和同步 Process 并存。
- 明确谁负责 wait、退出码、句柄关闭、取消、超时和后台回收。
- POSIX process group 与 Windows Job Object 不强行统一成虚假等价语义；公共层报告能力差异。
- 所有并发操作建立状态机，禁止 free 与回收/等待竞态下的悬空句柄。

### 验证

多调用者 wait、超时/取消、子进程退出竞态、管道关闭、group/job 终止、重复 free/close、TSan、进程资源泄漏、
ASan/UBSan/Valgrind。

## L6：容器和 KeyFile/Bookmark 补齐

### 实施边界

- 容器优先补纯内存、低风险的排序、查找、批量移动、边界和 destroy 组合。
- KeyFile 先补 include/locale/list/typed value，明确是否保留注释和原始格式。
- Bookmark 先补应用、分组、时间、访问次数和 URI 错误查询，再决定完整序列化。
- 不把 GLib 私有格式、deprecated 行为和 locale 数据库隐式纳入。

### 验证

容器排序稳定性/失败原子性、KeyFile 错误偏移/include 环、locale/list 转义、Bookmark 时间与分组 round-trip、
静态/共享/安装/导出和全量 CTest。

## 禁止提前实现的事项

- 未完成对应 Research/Plan 时，不新增上述方向的公共 ABI。
- 不使用路径拼接实现递归删除，不把平台时区或 Job Object 行为静默伪装成跨平台等价。
- 不修改现有 ABI、序列化格式或所有权语义来追求名称级 GLib 兼容。
- 不引入系统 GLib、ICU、libidn 或未审计运行时依赖。

## 当前执行状态

本计划只完成了 Research/Plan 落盘；L1–L6 均待按顺序独立进入 Research/Plan/Code/Summary。
