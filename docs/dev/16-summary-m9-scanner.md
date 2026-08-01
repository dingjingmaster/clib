# M9 CScanner 首切片阶段总结

> 文档元数据
> - 文件编号：16
> - 文档类型：summary
> - 完成日期：2026-08-02
> - 关联调研：[16-research-m9-scanner.md](16-research-m9-scanner.md)
> - 关联计划：[16-plan-m9-scanner.md](16-plan-m9-scanner.md)

## 1. 完成结果

- 新增不透明 `CScanner`，借用 UTF-8 输入视图，不复制输入或访问文件/环境。
- 新增 EOF、错误、标识符、整数、浮点数、字符串、字符和单字节符号 token；token 携带输入字节范围、1-based 行列和数值字段。
- 默认跳过 ASCII 空白、`#` 单行注释和 `/* */` 多行注释；非法 UTF-8、未闭合结构、非法转义和数值错误终止扫描。
- 接入聚合头、安装头、静态/共享库、独立头、精确导出和安装消费者；未引入系统依赖。

## 2. 已知边界

- 首切片不提供 GLib Scanner 的可变配置、符号表、文件流、完整转义解码或兼容 ABI。
- 字符串 token 返回引号内的原始视图；后续若需要解码输出，单独设计容量和失败原子性 API。
- Scanner 对象不可重入、不可跨线程共享；输入视图必须在 Scanner 生命周期内保持有效。

## 3. 验证

- `format-check` 通过。
- 静态/共享 Scanner、独立头、导出和安装消费定向验证 5/5 通过。
- 完整 Linux CTest 168/168 通过。
- ASan/UBSan Scanner 静态定向测试 1/1 通过。
- 动态库导出检查未发现系统 PCRE2、ICU 或 libidn 运行时依赖。

## 4. 后续

- Shell 已由 17 号子项目完成；Markup、Key File/Bookmark 和 Option 仍保持独立切片边界，不扩大 Scanner 的隐式兼容承诺。
