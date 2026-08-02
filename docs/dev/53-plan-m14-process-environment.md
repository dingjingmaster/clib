#M14 进程环境传递计划

- 增加 `c_process_spawn_with_environment ()` 公共 API。
        - 固化 `envp
    == NULL` 继承环境和非空数组显式传递语义。 - 接入 POSIX `execve ()`、Windows 环境块、导出检查和行为测试。 -
           运行全量 CTest、TSan、ASan /
               UBSan、格式和安装消费者验证。

               执行状态：已完成。全量 CTest、TSan、ASan
               / UBSan、格式、导出和安装消费者验证均通过。
