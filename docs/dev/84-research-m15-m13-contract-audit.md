# M15 与 M13 契约调研

## 路由结论

| 项目 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | `memory,lifecycle,concurrency,public-contract,system,performance-critical` |
| 验证范围 | M15 Source/Context 定向规范测试、TSan/ASan/UBSan、Valgrind、全量 CTest；M13 契约与实现审计 |
| 记录级别 | 独立文档（Research/Plan/Summary） |

## M15 现状

- Source 持有调用方拥有的 Context 借用指针；调用方必须先 destroy 所有 Source，再 free Context。
- Source 回调运行期间由 Context 线程执行。周期 Timer/Signal 使用私有条件变量等待回调完成，保证单个 Source 回调不重入。
- `c_source_destroy()` 可从其它线程调用；周期/Signal 回调内调用会等待当前回调完成，因而属于禁止用法，当前不设计自销毁 API。
- 一次性 Timer、I/O、Child Source 在触发前 destroy 会取消后续投递；已经进入 Context 的任务仍由 dispatch 检查 active 状态后丢弃。
- 当前没有 attach/detach 或跨 Context 迁移 API；Source 创建时固定 Context。
- Context 按数值优先级排序并保持同优先级 FIFO；当前没有公平性、老化或优先级饥饿上限承诺。

## M15 契约结论

本轮只增加正向规范测试：Source 生命周期顺序、同优先级 FIFO 和显式优先级排序。回调内 destroy、Context 释放期间仍有活动 Source、attach/detach 和无饥饿保证继续记录为契约缺失或暂不实现。

## M13 现状

- `CChannel` 基于标准 C `FILE*` 二进制流，提供同步单次 read/write/close；没有非阻塞、poll/select、pipe/socket 或跨线程共享承诺。
- `CFile` 接口是每次调用独立打开/关闭文件的同步操作；没有对象级共享状态，因此同一路径并发读写只遵循底层文件系统语义，不提供事务或互斥。
- `c_file_write_all_atomic()` 使用同目录临时文件和 rename/MoveFileEx 替换；保证单次调用的失败回滚边界，不保证多个并发 writer 的业务顺序。
- 文件变化通知和异步 I/O 没有 API 或平台适配层，本阶段继续暂不实现。
- `c_timezone_current_offset()` 只查询当前时刻偏移，依赖平台时区数据库和当前 DST 状态；不复制 IANA 数据，不提供历史查询、名称或独立更新机制。

## M13 契约结论

保留同步 Channel/文件 API；非阻塞 Channel、异步 I/O、文件变化通知和跨线程共享对象先标记为契约缺失或暂不实现。时区数据更新继续交给平台数据库，clib 只返回查询时刻的偏移。
