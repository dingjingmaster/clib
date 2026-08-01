# M8 严格 IDNA2008 ToASCII/ToUnicode 阶段总结

> 文档元数据
> - 文件编号：15
> - 文档类型：summary
> - 完成日期：2026-08-01
> - 关联调研：[15-research-idna.md](15-research-idna.md)
> - 关联计划：[15-plan-idna.md](15-plan-idna.md)

## 1. 完成结果

- 新增 `c_idna_to_ascii()` 和 `c_idna_to_unicode()`，提供 UTF-8 U-label 与 ASCII A-label 双向转换。
- 固定 Unicode 17.0.0 `Idna2008.txt` 派生属性，构建时使用生成的静态范围表，不读取原始数据、不联网。
- 实现 NFC、PVALID/CONTEXTJ/CONTEXTO/DISALLOWED/UNASSIGNED、常见上下文规则、前导组合标记、连字符规则、RFC 5893 Bidi、Punycode、标签/域名长度和四种 UTS #46 分隔符。
- 保持无系统 ICU/libidn/locale 依赖；ASCII hostname 原有 API 行为不变。
- 新增 `c_idna_uts46_to_ascii()`，使用随源码发布的 Unicode 17.0.0 `IdnaMappingTable.txt` 生成静态映射表，采用非过渡映射后复用严格 IDNA2008 校验。
- 新增 `c_idna_uts46_to_unicode()`，采用非过渡 ToASCII 映射后复用严格 IDNA2008 ToUnicode；任一错误均失败，不引入带警告成功的隐式状态。

## 2. 未完成边界

- 尚未扫描完整 `IdnaTestV2.txt`，当前测试覆盖中文、日文、A-label 往返、非法 A-label、非法大写和容量不足。
- DNS、注册策略、同形异义词检测和 UI 安全显示不属于本 API。

## 3. 验证

- `format-check` 通过。
- 完整静态/共享构建、导出检查、安装消费者和 C++ 消费：CTest 165/165 通过。
- ASan/UBSan 严格定向 `idna_static`：1/1 通过。
- Unicode 数据范围表由 `generate-ranges.awk` 重新生成后与提交版本完全一致。
- `tests/check-idna-uts46.py` 扫描 `IdnaTestV2-17.0.0.txt` 的非过渡 ToASCII 全部 6391 条向量：成功结果和错误状态均通过。

## 4. 后续

- 实现 Punycode 解码、A-label 往返验证和 `c_idna_to_unicode()`。
- 导入并执行适用于严格 IDNA2008 的完整 Unicode 17.0.0 规范向量。
- 当前 UTS #46 ToUnicode 采用“映射后严格 IDNA2008”契约；若未来需要完整警告状态，需要另行设计状态输出 API。
