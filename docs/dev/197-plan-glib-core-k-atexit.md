# GLib core K.27 `c_atexit()` 计划

1. 增加 `CVoidFunc` 和 `c_atexit()` 公共声明及 C99 实现。
2. 接入聚合头、静态/共享库、安装头、导出白名单和 C99 头测试。
3. 覆盖 NULL 参数错误和有效回调注册；不测试破坏进程控制流。
4. 更新 core 模块文档、GLib gap 计划和变更索引。
5. 运行普通全量 CTest、静态/共享安装消费者、导出检查、Sanitizer、Valgrind、format-check 和 analyze。
