# M8 严格 IDNA2008 开发计划

> 文档元数据
> - 文件编号：15
> - 文档类型：plan
> - 文档版本：v1.0.0
> - 最后更新：2026-08-01
> - 关联调研：[15-research-idna.md](15-research-idna.md)

## 1. 路由结论

| 字段 | 结论 |
|------|------|
| 需求级别 | L4 |
| 风险标签 | public-contract, security, performance-critical, release |
| 验证范围 | IDNA 规范向量、静态/共享、安装消费、导出、全量 CTest、ASan/UBSan |
| 记录级别 | 独立文档 |

## 2. 目标与契约

- 默认实现严格 IDNA2008 ToASCII/ToUnicode；另提供显式非过渡 UTS #46 映射接口，ToUnicode 映射后复用严格 IDNA2008；输入和错误偏移均按 UTF-8 字节视图处理。
- 增加独立 `idna.h`，不改变 `c_hostname_validate()` 的 ASCII 行为；输出由调用方提供缓冲区，容量不足返回 `ERANGE` 并写入所需字节数。
- 固定 Unicode 17.0.0 IDNA2008 派生属性和 `IdnaMappingTable.txt`；普通构建只使用生成的静态 C 表，不联网、不依赖 ICU/libidn/locale。
- 支持 U+002E、U+FF0E、U+3002、U+FF61 标签分隔符；严格执行 NFC、IDNA 类别、CONTEXTO/CONTEXTJ、RFC 5893 Bidi、A-label 往返和 63/255 字节限制。

## 3. 执行步骤

| 步骤 | 内容 | 验证 | 状态 |
|------|------|------|------|
| 1 | 导入 Unicode 17.0.0 IDNA 数据、生成范围表和元数据审计 | 哈希、许可证、生成结果和数据覆盖检查 | 完成 |
| 2 | 实现无分配上限的 Punycode 编码核心，覆盖整数溢出和标签容量 | RFC 3492 向量、边界和 Sanitizer | 完成；中文/日文标签向量通过 |
| 3 | 实现 IDNA2008 标签类别、NFC、连字符、前导组合标记和上下文规则 | RFC 5891/5892、Join Control、Middle Dot、Greek Keraia、Katakana Middle Dot 向量 | 完成；严格 ToASCII/ToUnicode 和 UTS #46 映射接口已接线 |
| 4 | 实现 RFC 5893 RTL Bidi 标签规则及 A-label/ U-label 往返 | RTL、数字混合、非法 A-label 和大小写边界 | 完成；ToASCII/ToUnicode 往返已接入 |
| 5 | 接入域名分隔、输出容量、聚合头、安装、导出和 CMake | 静态/共享、安装消费者、精确导出 | 完成；全量发布链路通过 |
| 6 | 扫描 `IdnaTestV2.txt` 的严格适用向量并执行全量发布验证 | IDNA 定向、ASan/UBSan、全量 CTest | 完成；非过渡 ToASCII 6391 条向量全部通过 |

## 4. 明确非目标

- 不执行 DNS 查询，不实现注册表策略、脚本混合策略、同形异义词检测和 UI 安全显示。
- 不把 UTS #46 Transitional Processing 混入严格 API；当前只提供显式非过渡 ToASCII 映射，不承诺过渡行为。
- 不在普通构建时解析原始 Unicode 文本，不引入系统 ICU、libidn、IDN libc 扩展或网络下载。

## 5. 风险与止损

- 任何派生属性、上下文、Bidi 或 A-label 往返失败都应拒绝输入；不能降级为“尽量转换”。
- 发现 Unicode 数据快照、许可证或规范向量不一致时，停止 Code 阶段并保留当前 ASCII hostname 行为。
- 每一步独立验证并提交；不使用 reset/checkout 覆盖工作区。
