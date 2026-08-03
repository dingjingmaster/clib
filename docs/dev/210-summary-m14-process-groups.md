# M14 进程组与作业控制总结

已确认进程组/作业控制需要独立的跨平台 owning group/job 生命周期设计；当前
不修改 `CProcess`、默认 spawn 或 terminate 语义，后续再单独进入实现阶段。
