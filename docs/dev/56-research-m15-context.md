# M15 CContext 调研

首个 M15 切片先固定任务 Context，而不是直接引入平台事件循环：Context 持有线程安全任务队列，调用方可跨线程投递回调，并在拥有 Context 的线程中以阻塞或非阻塞方式执行单个任务。任务回调不额外拥有 userData，Context 释放时丢弃尚未执行的任务记录。

实现复用现有 `CAsyncQueue` 的 mutex/condition、关闭和剩余元素析构语义，不引入系统事件库、第三方依赖或新的线程运行时。Timer、I/O、Signal、Child 和 Loop 生命周期留待后续切片定义。
