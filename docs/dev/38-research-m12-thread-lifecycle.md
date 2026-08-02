# M12 CThread 生命周期调研

在允许平台线程 API/系统库后，线程创建可用 POSIX pthread 和 Windows 原生线程句柄实现。首切片只冻结 create/join/free：入口回调无返回值，线程对象创建后启动，必须成功 join 后 free；不提供取消、超时、属性、优先级或线程返回值。

线程库依赖通过 CMake `Threads::Threads` 传递给 clib 目标和安装消费者；测试仍覆盖静态/共享两种链接形态。
