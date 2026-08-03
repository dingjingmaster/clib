# Summary：MainContext/Source 可扩展模型

## 结果

L3.1–L3.3 已完成首轮实现并独立提交。扩展 Source 现在具备 prepare/check/dispatch 回调、attach/detach、ready time、活动状态检查和跨线程 trigger 边界；既有 idle/timer/poll/custom Source ABI 保持不变。

本轮同时完成独立头、聚合头、导出检查、安装消费者和生命周期回归测试。扩展 Source 的回调仍由现有 Context 投递路径执行；完整的 Context poll 查询整合、thread-default 语义和跨平台句柄模型不在本轮首切片承诺范围，后续如需继续对齐应单独 Research/Plan。

## 验证

- 普通构建、format-check、全量 CTest：301/301。
- ASan/UBSan 全量 CTest：301/301。
- TSan 全量 CTest：301/301。
- Valgrind 等价 memory 标签测试：10/10。
- Source 静态/共享库、导出检查和安装消费者：通过。

## 后续

进入 `docs/dev/221-plan-glib-core-complete-alignment.md` 的 L4 文件类型/符号链接安全模型，先完成独立 Research/Plan，冻结 follow/no-follow、特殊文件和竞态错误映射后再实现。
