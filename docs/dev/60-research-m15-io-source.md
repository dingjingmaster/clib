# M15 可读 I/O Source 调研

可读 I/O 首切片支持调用方提供的原生句柄或文件描述符：独立等待线程阻塞等待可读、挂起或错误事件，事件发生后向 Context 投递一次回调。POSIX 使用 `poll()`，Windows 使用 `WaitForSingleObject()`；Source 不拥有或关闭调用方句柄。

取消时先标记 Source inactive，再 join 等待线程，已排队任务通过引用计数安全丢弃。本切片不提供写事件、非阻塞读写、句柄包装、重复 I/O 触发或平台事件循环后端。
