# M12–M15 未决契约闭合审计总结

本轮完成 M14 和 M12 的未决契约分类，并将矩阵中的原“契约缺失”拆分为：已明确禁止/不支持、已有内部行为但公共契约未承诺、确实需要新 API、暂不实现。

M14 结论：`wait`/`wait_timeout` 与 `is_running` 必须由调用方串行协调；`terminate` 可与 `wait`/`is_running` 并发；`free` 必须在成功 wait 后且无其他并发操作时调用。管道读写和关闭由内部锁串行化，重复 close 成功，关闭后不再访问底层句柄。关闭后的具体平台 errno 不作为公共承诺。

M12 结论：close 后 push 失败且任务仍归调用方；`cancel_pending` 只处理尚未被 worker 取出的任务；任务最多执行或取消一次。任务失败传播因现有 `void` 回调无法表达，确实需要独立 API 设计，暂不实现。detach、强制取消和动态 worker 同样暂不实现。

M15 和 M13 的已明确边界保持不变，不为禁止或暂不实现能力增加测试或 ABI。

本轮仅增加 M14 管道重复 close 正向测试和相关文档。Process/ThreadPool 静态与共享定向测试 4/4、TSan 4/4、ASan/UBSan 4/4、全量 CTest 265/265、format-check 和 analyze 均通过；Process 与 ThreadPool Valgrind 均无 definite leak/error。Windows/macOS/Android 与远端 CI 未执行。
