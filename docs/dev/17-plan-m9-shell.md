# M9 Shell 参数处理开发计划

> 文档元数据
> - 文件编号：17
> - 文档类型：plan
> - 最后更新：2026-08-02
> - 关联调研：[17-research-m9-shell.md](17-research-m9-shell.md)

## 1. 目标与成功标准

- 实现 quote/unquote 和 argv 分词；支持单引号、双引号、反斜杠、空白和空参数。
- 不执行命令、不访问系统 Shell、不展开变量或通配符；失败不返回部分输出。
- 接入聚合头、安装、静态/共享构建、独立头、精确导出和 C++/安装消费。

## 2. 修改边界

- 文件范围：`src/core/shell.h/.c`、聚合头、CMake/安装/导出、Shell 测试、模块文档、M9 索引和本任务文档。
- 不修改 Scanner 行为，不实现 Markup、Key File、Bookmark、Option 或进程执行。

## 3. 执行与验证

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 定义 Shell 错误和拥有型输出契约 | 头文件/失败路径审查 | 完成 |
| 2 | 实现 quote、unquote、argv 分词 | round-trip、坏引号、空参数测试 | 完成 |
| 3 | 接入构建、安装、导出和聚合头 | format-check、独立头、exports/install | 完成 |
| 4 | 执行发布门禁并记录 Summary | 全量 CTest、ASan/UBSan、依赖检查 | 完成 |

## 4. 已知边界

- 反斜杠只表示字面转义；不支持 `$()`、反引号、变量、glob、重定向或平台 Shell 差异。
- 输出参数必须由调用方按 API 约定释放；Shell API 不保证线程共享对象安全。
