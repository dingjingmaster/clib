# M12 CTls 阶段总结

已完成 CTls 固定槽位首切片：增加 `CTlsKey`、`c_tls_key_new()`、`c_tls_key_free()`、`c_tls_get()` 和 `c_tls_set()`。键位图使用内部原子 CAS 管理，值使用编译器线程本地存储；首切片固定 32 个键槽，不提供析构回调、线程退出清理或动态扩容。

无效键操作返回 `EINVAL`，键槽耗尽返回 `ENOSPC`；释放键前必须停止所有访问者。clib 运行时不链接 pthread，Threads 仅用于线程隔离测试。

验证结果：全量 CTest 221/221、TSan 13/13、定向 ASan/UBSan 28/28、格式检查、导出检查和安装消费者通过；`ldd build/libclib.so` 仅显示 libc 与动态加载器。
