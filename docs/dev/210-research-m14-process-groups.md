# M14 进程组与作业控制调研

## 结论

当前不实现进程组/作业控制。现有 `CProcess` 只保存单个 POSIX pid 或 Windows
进程句柄，没有组标识、Job Object、创建握手或组级生命周期状态。

## 平台边界

- POSIX 需要冻结子进程 `setpgid()` 的建立时机、父子竞态、组内信号范围和回收
  失败语义；仅将 `terminate()` 改为 `killpg()` 会改变既有单进程契约。
- Windows 需要创建和持有 Job Object，处理句柄继承、进程加入失败、Job 关闭时的
  `KILL_ON_JOB_CLOSE` 选择，以及 Job Object 与单进程退出码的映射。
- 组级终止还必须定义是否影响后代进程、管道 EOF、主进程退出码、wait/free
  顺序，以及与 Child Source 和 shared wait 的组合。

## 建议

后续若进入该主题，新增显式 opt-in 的 owning group/job 对象或 spawn 配置，保持
默认 spawn 和 `c_process_terminate()` 语义不变；先完成跨平台生命周期设计，
再实现单一终止策略。本次不修改 ABI。
