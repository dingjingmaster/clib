# Plan：容器和 KeyFile/Bookmark 补齐

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | public-contract, memory, config-format, release |
| 验证范围 | 容器/KeyFile/Bookmark 关键链路，最终全量 CTest、Sanitizer、Valgrind、格式、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 最小修改边界

- 允许修改 `src/core/array|sequence|queue|list` 仅用于必要契约补齐，及 `key-file`、
  `bookmark-file` 头/实现、对应测试、导出/安装接线和 230 文档。
- 禁止更改既有比较回调、destroy 回调、序列化分隔符、URI 约束和已有错误码语义。
- 不引入 locale 数据库、第三方 XML/URI 依赖或隐式文件系统加载。

## 执行步骤

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| L6.1 | Research：核对容器排序/边界/批量操作并冻结 KeyFile/Bookmark 格式边界 | GLib 头文件、现有 API/测试和失败原子性审查 | 完成 |
| L6.2 | 容器缺口收口；若审计确认已有能力覆盖，则只补契约测试和文档 | 定向容器测试、ASan/UBSan/TSan、Valgrind | 完成 |
| L6.3 | KeyFile groups/keys 快照与 locale 字符串能力 | 顺序、转义、错误偏移、失败原子性和 round-trip | 完成 |
| L6.4 | Bookmark MIME/应用/分组/private/删除与 Unix 秒字段 | XBEL round-trip、XML 转义、URI 错误和稳定顺序 | 完成 |
| L6.5 | 阶段级全量验证与 Summary | 全量 CTest、ASan/UBSan/TSan、Valgrind、格式、静态分析、导出和安装消费者 | 进行中 |
| L6.5 | L6 全量收口 | 全量 CTest、Sanitizer、Valgrind、format、静态、导出和安装消费者 | 待开始 |

每个 L6.2–L6.5 步骤独立提交。
