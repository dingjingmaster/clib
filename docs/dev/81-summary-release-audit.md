# 81 Summary：发布审计

已完成安装许可证接线、PCRE2 第三方声明、CPack TGZ 分发包和四平台 CI 工作流。CI 使用仓库内
PCRE2 源码，不引入运行时系统依赖；Android 只做 NDK 交叉构建，桌面平台运行
CTest。Linux 本地全量 CTest 265/265、导出/安装消费者、格式、静态分析和
Valgrind 已通过；远端工作流尚未执行。
