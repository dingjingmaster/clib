# M12 CThreadPool 调研

线程池可复用 `CThread` 生命周期和条件变量版 `CAsyncQueue`：固定数量 worker 等待任务，close 后 drain 已入队任务并退出，join 后释放线程对象。首切片不提供取消、动态扩容、优先级、任务返回值或异常传播。

线程池回调在 worker 线程执行，任务数据为借用指针；调用方负责保证任务数据在执行完成前有效。线程库依赖由 CMake `Threads::Threads` 传递。
