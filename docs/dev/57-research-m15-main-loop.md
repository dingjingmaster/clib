# M15 CMainLoop 调研

在任务 Context 之上增加最小主循环：循环阻塞等待 Context 任务，逐个执行任务，直到调用方请求退出。退出请求必须能从其他线程唤醒阻塞迭代，因此使用 Context 投递一个无操作唤醒任务，并用内部原子状态避免额外系统事件依赖。

本切片的 Loop 不拥有 Context，不加入 timer、source、I/O、signal 或 child watcher；调用方负责保证 Context 在 Loop 生命周期内有效。Loop 停止后才允许释放，未执行的唤醒任务由 Context 的队列生命周期回收。
