# GLib core B.1 基础同步切片总结

> 文档元数据
> - 文件编号：94
> - 文档类型：summary
> - 文件路径：docs/dev/94-summary-glib-core-b1.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

本切片完成 GLib core 对齐路线 B.1 的最小公共同步能力：

- 新增 `CAtomicInt`、`CAtomicUint` 和固定布局 `CAtomicPointer`。
- 新增顺序一致的原子读写、CAS、交换、加减和按位运算。
- 新增基于无符号整数位的 `c_bit_lock()`、`c_bit_try_lock()` 和 `c_bit_unlock()`。
- 接入静态库、共享库、聚合头、独立头、安装树和导出白名单。
- 位锁测试覆盖多线程竞争、同位互斥、不同位并存和无效位边界。

## 2. 公共契约

- 所有 B.1 原子操作使用顺序一致内存序，当前不暴露内存序枚举或 C11 原子类型。
- 原子指针只保证指针值访问，不管理指向对象的生命周期。
- 位锁仅支持 32 位整数的 `0..31` 位；无效参数为无副作用操作。
- 同一位不支持递归获取；Mutex、Cond、RWLock、RecMutex 和线程私有值不在本切片中。

## 3. 验证结果

- Linux 普通全量 CTest：271/271。
- B.1 ASan/UBSan 定向测试：6/6。
- B.1 TSan 定向测试：4/4。
- Valgrind MemCheck：34/34；同时修正了 `c_steal_pointer()` 测试中未释放窃取结果的测试泄漏。
- `format-check`、`analyze`、共享库导出、安装消费者和独立头测试通过。

Windows、macOS、Android 和远端 CI 按当前路线明确不在本次验证范围内。

## 4. 后续工作

下一切片进入 B.2，先冻结并实现 Mutex、Cond、RWLock、RecMutex 和线程私有值的生命周期、超时、递归及跨线程边界，再扩展现有线程池和异步队列。
