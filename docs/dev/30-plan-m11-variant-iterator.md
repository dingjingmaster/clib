# M11 Variant Iterator 计划

- 提供不透明 `CVariantIterator`，创建时校验输入为 Tuple 或 Array。
- 迭代器持有父 Variant 引用，释放时归还父值引用。
- `next()` 顺序返回子值新引用；空值和到达末尾使用 `hasChild` 区分。
- 验证 Tuple、Array、空复合值、父值提前释放、重复释放和无效参数。
- 完成静态/共享、全量 CTest、ASan/UBSan、格式和安装导出检查。

执行状态：已完成。普通全量 CTest 204/204、Variant ASan/UBSan 定向 11/11、格式检查、导出和安装消费者均通过；ASan/UBSan 全量仅保留既有 `node_static`/`node_shared` 泄漏失败。
