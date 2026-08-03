# M14 进程取消与后台回收总结

已确认当前范围不实现取消或后台回收。现有 terminate、wait/free 和 Child Source
借用语义保持不变；后续需要独立 owning process/reaper 设计后再进入实现阶段。
