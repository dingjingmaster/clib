# M15 Signal Source 阶段总结

已完成 Signal `CSource` 首切片：新增 `c_source_new_signal()`，使用平台信号处理器只记录待处理信号，由后台线程等待并投递到绑定 `CContext`；用户回调始终在 Context 线程执行。回调返回 `true` 时继续监听，返回 `false` 或显式 destroy 后停止；destroy 会 join 等待线程并恢复创建 Source 前的处理器。每个信号号同时只允许一个活动 Source，避免处理器恢复和分发歧义。

验证结果：全量 CTest 263/263；Context/Loop/Source、导出和安装消费者 TSan 11/11、ASan/UBSan 11/11 通过；格式检查、静态/共享构建和安装消费通过。TSan 曾发现信号处理器标记与等待线程的非原子访问，已改为内部原子标记并回归通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：当前仅在 Linux 上执行运行时验证，Windows 信号兼容接口和平台行为仍待平台 CI 覆盖；实时信号队列和统一分发器不在本切片范围。
