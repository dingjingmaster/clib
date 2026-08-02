# M12 CTls 调研

首切片使用编译器线程本地存储（GNU/Clang `__thread`、MSVC `__declspec(thread)`）保存固定 32 个键槽，键位图复用内部原子 CAS 管理。这样不调用 pthread TLS 或 Windows TLS 系统 API，clib 运行时不增加系统线程库依赖。

本切片不提供析构回调、线程退出清理、动态扩容或跨线程释放期间访问；释放键前必须停止所有访问者。键槽耗尽返回 `ENOSPC`，无效键操作返回 `EINVAL`。
