# Research：容器和 KeyFile/Bookmark 补齐

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | public-contract, memory, config-format, release |
| 验证范围 | 受影响容器/格式模块、全量 CTest、ASan/UBSan、TSan、Valgrind、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 基线与对照

`/data/source/glib/glib` 的 GArray/GSequence/GQueue 已覆盖排序、边界、查找、批量移动和
destroy 组合；clib 的 `CArray`、`CSequence`、`CQueue`、`CList` 已有对应低层操作，
优先补测试和契约核对，不重复增加同义 ABI。

clib 的 KeyFile 已有字符串、布尔、int64、double 和转义字符串列表；主要差距是 groups/keys
快照、locale 选择、include/加载来源和错误分类。Bookmark 已有 URI、标题、描述、XBEL 子集
编解码；主要差距是 MIME、应用、分组、private、icon、added/modified/visited 时间和删除。

## 冻结边界

- 容器首轮只补缺口验证和失败原子性；已有排序/查找/移动 API 不改所有权和比较回调 ABI。
- KeyFile 首轮增加 groups/keys 拥有型快照和显式 locale 字符串；include/file search、注释
  保留和完整 locale fallback 另行定义，不把本地文件系统读取隐式加入内存 API。
- Bookmark 首轮增加 MIME、应用、分组、private 和删除；时间使用 Unix 秒快照，避免引入
  DateTime 所有权循环；XBEL 输出保持稳定顺序和 XML 转义。
- 所有格式加载失败保持原对象不变；输出参数只在成功时提交；URI 必须保持非空、绝对/合法
  约束，不把相对路径静默转成 URI。

## Research 结论

L6 先完成容器契约审计，再按 KeyFile、Bookmark 分开实现，最后执行格式、内存、并发和发布
门禁。现有代码已覆盖的能力不新增重复公共函数。
