# CHook 回调链 Research

## 1. 路由结论

- 需求级别：L3。
- 风险标签：`memory,lifecycle,public-contract,performance-critical`。
- 验证范围：Hook 生命周期、重入/延迟销毁、停止语义、ASan/UBSan、独立头、聚合头、C++、安装消费和精确导出。
- 记录级别：独立文档，编号 6。

## 2. 问题与边界

M5 的 CDataSet 已完成，最后需要提供可拥有的 Hook 回调链。节点必须是不透明句柄，
支持追加、按 ID 销毁、调用中引用保护和回调重入。首版不引入线程安全承诺、全局 Hook
注册表、marshaller、排序插入、持久化或对象系统集成。

## 3. 对照与推荐语义

本地 GLib `ghook.h` 的关键语义是 HookList 持有链表节点，节点通过引用计数延迟释放；
调用中销毁只摘除 active 节点，待当前调用和外部引用结束后再执行 destroy notify。`may_recurse`
控制同一列表是否允许嵌套 invoke；check invoke 中回调返回 false 时销毁当前 Hook。

本项目采用不透明 `CHookList`/`CHook`，列表为单一所有者，Hook 数据拥有可选析构回调。
回调接收当前 Hook、数据和用户参数；调用前为节点增加临时引用，确保回调中销毁自身
不会悬空。回调不在内部锁中执行，列表不承诺线程安全，调用方负责外部同步。

## 4. 公共能力

- `c_hook_list_new/free`：创建和释放列表。
- `c_hook_append`：追加 Hook，返回列表借用句柄。
- `c_hook_id/ref/unref`：读取稳定 ID 和管理调用方持有的引用。
- `c_hook_destroy`：按 ID 摘除并延迟释放；不存在 ID 视为成功。
- `c_hook_list_invoke`：调用全部 active Hook。
- `c_hook_list_invoke_check`：回调返回 false 时销毁当前 Hook，并继续调用其余快照。

## 5. 关键约束与取舍

- Hook ID 从 1 开始递增，列表内唯一；溢出时新建失败且不修改列表。
- list free 摘除全部节点，在无调用栈引用后执行数据析构；未显式 ref 的列表借用 Hook
  不得在 free 后继续使用。
- `may_recurse=false` 且列表正在 invoke 时，嵌套调用返回 0 且不触发回调；true 才递归。
- invoke 使用链表逐项加临时引用，不持有锁；当前回调可销毁当前/后续 Hook，也可追加新 Hook，
  新增 Hook 不进入本次调用，避免无限扩展。
- 首版不做并发安全；跨线程调用/修改由调用方同步。后续若需要并发 Hook，另立任务定义
  回调期间的读写和列表销毁协议。
