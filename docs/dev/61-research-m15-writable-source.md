# M15 可写 I/O Source 调研

可写 I/O 首切片与可读 Source 使用相同生命周期：独立等待线程等待调用方句柄可写，事件发生后向 Context 投递一次回调，Source 不拥有或关闭句柄。POSIX 使用 `poll(POLLOUT)`；Windows 使用句柄等待，适用于可等待的系统句柄。

本切片不提供写入动作、非阻塞传输、重复可写通知或 socket 专用后端；回调仍在 Context/Loop 线程执行，取消先停止状态再 join 等待线程。
