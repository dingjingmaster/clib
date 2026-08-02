# M12 CSpinLock 计划

- 增加不透明语义的 `CSpinLock` 公共类型和 init/lock/try_lock/unlock API。
- 复用已有内部原子适配，不在 clib 目标新增 pthread 或其他系统库链接。
- 覆盖单线程状态、try_lock 失败、竞争互斥、静态/共享、TSan/ASan/UBSan、导出和安装消费。
- 不在本切片扩展 mutex、线程、TLS、once 或阻塞等待能力。

执行状态：已完成。全量 CTest 212/212、TSan 4/4、定向 ASan/UBSan 19/19、格式、导出、安装消费者和依赖检查通过；clib 运行时未新增 pthread 链接。
