# M14 Process 运行状态查询调研

## 路由结论

- 需求级别：L3。
- 风险标签：`system, lifecycle, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 推荐契约

- 新增 `c_process_is_running(CProcess*)`。
- 进程仍运行返回 true；已退出或已 wait 返回 false。
- 查询不终止进程、不释放对象、不关闭或消费任何管道。
- POSIX 查询使用 `waitpid(WNOHANG)`，Windows 使用零超时等待；已观察到的
  退出码缓存为现有平台无关退出码，后续 `wait/wait_timeout` 继续可调用。
- 无效对象返回 false 并设置 `EINVAL`；平台查询失败保留系统错误转换。

## 结论

该 API 补齐 M14 生命周期可观测性，复用现有 wait/exit-code 契约，不引入线程、
轮询线程或第三方依赖。
