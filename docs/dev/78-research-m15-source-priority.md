# M15 Source 调度优先级调研

## 路由结论

- 需求级别：L3。
- 风险标签：`concurrency, lifecycle, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 现状与目标

`CContext` 已定义数值越小越先执行、同优先级 FIFO 的任务优先级，但所有
`CSource` 当前通过默认 `c_context_invoke()` 投递，事件源无法参与同一调度
契约。目标是在不引入事件后端和第三方依赖的前提下，让现有 Source 修改其
后续投递优先级。

## 推荐契约

- 新增 `c_source_set_priority(CSource*, int)`，默认优先级为 0。
- 数值越小越优先；同优先级仍由 Context 保持 FIFO。
- 设置只影响调用时尚未入队的后续 Source 投递；已经进入 Context 队列的任务
  保持原优先级，正在执行的回调不受影响。
- 调用方负责保证 Source 仍有效；函数线程安全，允许从其他线程调用。
- Source 销毁、回调返回值、句柄所有权和现有构造函数保持不变。

## 实现边界与风险

- 使用现有内部原子 uint32 保存编码后的有符号优先级，避免新增锁或平台库。
- 所有 Source 的初始、重复、Timer/I/O/Signal/Child 投递统一经过内部优先级
  投递辅助函数。
- 初始 Idle 任务在构造函数返回前已经入队，因此 setter 不追溯修改该任务；
  该行为写入 API 注释并用后续周期/事件投递覆盖验证。
- 必须检查 Source 引用计数、Context 关闭、跨线程 setter 与投递的竞态，且不
  改变公共对象布局。

## 结论

该 API 是 M15 高级能力的最小可交付切片，复用已有 Context 优先级语义，范围
明确、可回归验证，完成后再评估更复杂的 Source 批量/后端能力。
