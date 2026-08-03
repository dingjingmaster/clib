# Summary：Process owning reaper/process group

## 结果

L5.1–L5.4 已完成首轮实现并独立提交。新增独立 `CProcessOwner`，首轮支持无管道
owning spawn、shared wait/wait timeout、terminate、free 和后台 reaper 线程；free 会
显式请求终止、等待唯一回收、join reaper，再释放底层 `CProcess`。既有 `CProcess` 的
wait/free、管道和 Child Source 借用语义未改变。

新增 `c_process_owner_spawn_group()` 作为显式 capability API：POSIX 建立独立 process
group，并使用组级 SIGTERM；Windows 首轮明确返回 `ENOTSUP`，不把 Job Object 行为伪装
成 POSIX 等价语义。Job Object、管道 owner、Child Source 转移和更复杂的取消升级仍需
后续独立设计。

## 验证

- 普通全量 CTest：301/301。
- ASan/UBSan 全量 CTest：301/301。
- TSan 全量 CTest：301/301。
- Valgrind MemCheck：10/10。
- Process 静态/共享、独立头、导出检查、安装消费者和 format-check：通过。
- `analyze`：仍受既有 `time-zone.c`、`variant.c`、`variant-serialize.c` 等历史
  clang-tidy/静态分析诊断阻断；本轮新增 `process.c` 未出现在失败诊断中。

## 未覆盖风险

本地 Linux 环境未执行 Windows Job Object、跨平台退出码矩阵和真实后代进程竞态夹具；
owner 首轮不支持管道和 Child Source 所有权转移。L6 容器/KeyFile/Bookmark 之前，若需
继续扩展 Process，应另建 Research/Plan 冻结这些组合，而不改变当前稳定 ABI。
