# CNode 节点树 Research

## 1. 路由结论

- 需求级别：L3。
- 风险标签：`memory,lifecycle,public-contract,performance-critical`。
- 验证范围：节点结构定向测试、确定性树模型、ASan/UBSan/LSan、独立头、聚合头、C++、安装消费和精确导出。
- 记录级别：独立文档，编号 4。

## 2. 背景与边界

M5 已完成哈希表、AVL 有序树和位置序列。下一项是覆盖 GLib `GNode` 核心能力的
通用多叉节点树。节点句柄必须可用于子树插入、摘链和遍历，但不公开结构体布局。
本阶段只实现 CNode；进程级关联数据和 Hook 回调链分别建立独立的全局状态和
回调生命周期模型，不能与节点树共享未经设计的隐式机制。

## 3. 对照调研与推荐方案

本地 GLib `gnode.h/.c` 的核心结构是父指针、首个子节点、前后兄弟链，插入和
摘链为 `O(1)`，节点数、深度和遍历为 `O(n)`。clib 保留这种适合多叉树的链式
表示，但不公开字段、不复制 GLib 的整数类型和宏 ABI。

推荐每个 `CNode` 保存自己的数据析构回调。这样一个已摘链子树可以安全移动到
其他树，而不需要修改整棵子树的 owner 状态；销毁节点时按节点自身回调恰好
析构一次。插入要求节点处于 detached 状态，并拒绝把祖先插入到自身后代下，
避免形成环。

遍历使用显式顺序和最大深度参数；回调只接收借用节点，不允许当前遍历期间
结构性修改。需要修改结构时，调用方应先结束遍历。复制分为浅复制（复制节点
结构并借用数据）和深复制（由调用方回调生成数据），失败时回滚已创建子树。

## 4. 推荐公共能力

- 构造、销毁、读取/替换数据、获取 root/parent/first-child/next/previous。
- append、prepend、按位置插入、before/after 插入和 unlink。
- root、leaf、ancestor、depth、child count、nth child、child position 查询。
- pre-order、post-order、in-order、level-order 遍历，以及 leaves/non-leaves/all
  过滤和最大深度限制。
- shallow copy 与带 `CCopyFunc` 的 deep copy。

不纳入首版：公开可写字段、引用计数、并发访问、隐式全局 owner、排序子节点、
持久化序列化和与 CTree/ CSequence 的节点互操作。

## 5. 关键契约与风险

- `CNode` 是不透明但稳定的节点句柄；父节点必须比子节点存活更久，或由调用方
  先 unlink 子树再销毁父树。
- 新建节点失败不接管数据；成功后节点拥有数据及其析构回调。
- 插入失败保持双方树不变；跨树插入不分配节点，不改变节点数据所有权。
- `unlink` 只改变链接，不析构节点或子树。
- 销毁、替换数据和 deep copy 的回调执行线程为调用线程；回调不得重入当前树。
- 普通节点树不保证线程安全；同一树的读写由调用方同步。
- Linux 是当前验证平台；Windows、macOS、Android 保持未验证。

## 6. 后续拆分

完成 CNode 发布门禁后，再分别调研并细化：

1. 以 `CQuark + void*` 为键的数据关联表，明确全局锁、析构回调和静态退出策略。
2. 以不透明 Hook 节点和引用保护为核心的回调链，明确 may-recurse、延迟销毁和
   marshaller 错误/停止语义。

