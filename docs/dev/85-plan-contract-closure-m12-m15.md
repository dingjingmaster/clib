# M12–M15 未决契约闭合审计计划

| 步骤 | 内容 | 验证 | 状态 |
|---|---|---|---|
| 1 | 研究 M14 wait/terminate/free/管道和 M12 任务所有权/失败传播 | 源码、头文件、测试、历史 Research/Plan | 完成 |
| 2 | 将矩阵的契约缺失细分为禁止/不支持、内部未承诺、需要新 API、暂不实现 | 矩阵审阅 | 完成 |
| 3 | 补 M14 关闭幂等和关闭后句柄状态正向测试 | Process 静态/共享定向测试 | 完成 |
| 4 | 更新 M12/M14 公共契约、模块文档和开发索引 | 文档一致性、`git diff --check` | 完成 |
| 5 | 运行 Linux 验证并总结 | CTest、TSan、ASan/UBSan、Valgrind、format-check、analyze | 完成 |

## 边界

- 不新增公共 ABI，不设计本轮 API。
- 不测试 M15 已明确禁止/不支持的调用，不实现公平性、attach/detach 或回调内 destroy。
- 不实现 M13 非阻塞/异步 I/O、文件通知或独立时区数据库。
- 不执行 Windows/macOS/Android 和远端 CI。
