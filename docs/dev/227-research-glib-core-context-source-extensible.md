# Research：MainContext/Source 可扩展模型

## 当前事实

现有 Context/Source 已支持固定 Idle、Timer、I/O、Child、Signal 和 Custom 首切片，但 Source 状态机与调度回调并未形成可扩展公共接口；Context 以任务队列和唤醒对象驱动主循环。

## 冻结结论

- 新扩展 Source 与现有 Source 并存，不改变既有构造函数、回调和销毁语义。
- Source 只借用 Context 和 poll 句柄；Source 可拥有用户数据 destroy 回调，destroy 只能执行一次。
- 扩展回调分为 prepare/query/check/dispatch，均在 Context 所属线程运行；prepare/query/check 不允许阻塞或修改 Context。
- dispatch 返回继续/停止状态；停止、detach、Context 释放和 Source 释放之间建立单向状态机，禁止回调后使用。
- attach/detach 通过 Context 线程执行；跨线程只提供 invoke/trigger 唤醒，不直接操作调度链。
- poll 句柄由调用方所有，Source 不关闭；超时使用单调时钟，ready time 不承诺墙钟稳定性。

## 验证重点

覆盖重复 dispatch、prepare/query/check 顺序、attach/detach、跨线程 trigger、回调自销毁、Context 关闭竞态、句柄所有权、优先级公平性和 TSan。
