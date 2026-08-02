# M15 Timer Source 调研

Timer 首切片提供一次性超时：独立平台线程等待毫秒间隔，到期后把回调投递到绑定的 Context，实际回调仍由 Context/Loop 所在线程执行。调用方可在到期前 destroy，Timer 线程必须 join 后释放，排队任务通过 Source 引用计数完成最终回收。

本切片不把 Timer 回调直接放在线程中执行，不提供重复周期、漂移修正或平台事件后端；周期 Timer 和更高阶调度策略留待后续设计。
