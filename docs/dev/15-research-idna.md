# M8 IDN/IDNA2008 能力调研

> 文档元数据
> - 文件编号：15
> - 文档类型：research
> - 文档版本：v1.0.0
> - 最后更新：2026-08-01
> - 关联需求：完成 M8 主机名与 IDN 能力

## 1. 路由结论

| 字段 | 结论 |
|------|------|
| 需求级别 | L4 |
| 风险标签 | public-contract, security, performance-critical, release |
| 验证范围 | IDNA 规范向量、静态/共享、安装消费、精确导出、全量 CTest、ASan/UBSan |
| 记录级别 | 独立文档 |

## 2. 背景与边界

- 当前 `c_hostname_validate()` 只接受 ASCII LDH 标签，不执行 IDN 转换；M8 仍缺少 Unicode 域名到 A-label 的安全转换能力。
- 本任务目标是定义无系统依赖的 IDNA2008/非过渡 UTS #46 处理边界，不把 DNS 查询、注册策略、同形异义词检测或 UI 展示混入转换 API。
- 不接受“只实现 Punycode”的方案：Punycode 只是编码步骤，不能替代 IDNA 字符许可、上下文和双向规则。

## 3. 官方规范证据

- [RFC 5891](https://www.rfc-editor.org/rfc/rfc5891.html) 定义 IDNA2008 注册/查询协议、标签验证、Punycode 转换和 A-label 规则；IDNA 只处理域名，不处理任意自由文本。
- [RFC 5892](https://www.rfc-editor.org/rfc/rfc5892.html) 定义 IDNA 派生属性，包括 PVALID、CONTEXTJ、CONTEXTO、DISALLOWED 和 UNASSIGNED；Join Control 必须满足上下文规则。
- [RFC 5893](https://www.rfc-editor.org/rfc/rfc5893.html) 定义包含 RTL 字符的标签的 Bidi 规则，不能仅依赖普通 Bidi_Class 查询的默认值。
- [RFC 3492](https://www.rfc-editor.org/rfc/rfc3492.html) 定义 Punycode Bootstring 编码；它只负责 U-label 与 A-label 的编码转换。
- [UTS #46 Unicode 17.0.0](https://www.unicode.org/reports/tr46/) 定义非过渡映射、标签分隔符、ToASCII/ToUnicode 和 `IdnaTestV2.txt` 一致性测试；UTS #46 的兼容映射与严格 IDNA2008 允许集需要明确区分。

## 4. 当前仓库能力与缺口

- 已有 Unicode 17.0.0 的 UTF-8 解码、NFC/NFD/NFKC/NFKD 规范化、General_Category、Bidi_Class、Join_Control、Script 和相关二进制属性查询。
- 已导入并审计 Unicode 17.0.0 `Idna2008.txt` 与 `IdnaTestV2.txt`；前者提供 RFC 5892 派生属性快照，后者保留 UTS #46 一致性向量。两份原始数据位于 `src/3thrd/unicode-idna`，普通构建不读取。
- 缺少 Punycode 编码/解码、label separator 统一、A-label 往返校验、RTL 标签规则和 `IdnaTestV2.txt` 测试导入。
- 现有公共构建不依赖系统 ICU、libidn 或 libc locale；引入这些系统库会破坏当前发布策略。

## 5. 候选方案与取舍

| 方案 | 内容 | 结论 |
|------|------|------|
| A | 仅实现 Punycode，再接受任意 UTF-8 标签 | 拒绝；会把非法 Unicode 标签伪装成可解析域名 |
| B | 直接依赖系统 ICU/libidn | 拒绝；跨平台、版本和发布结果不一致，违反不引入系统依赖 |
| C | 固定 Unicode 17.0.0 IDNA 数据，内置 Punycode 和 IDNA2008 校验 | 推荐；可复现，但需要数据许可证、版本、生成脚本和完整规范向量审计 |
| D | 固定 Unicode 17.0.0 数据并提供非过渡 UTS #46 映射，再执行 IDNA2008 校验 | 后续可选；兼容性更好，但公共 API、映射错误和测试面更大，不作为第一步默认行为 |

## 6. 推荐的第一步公共契约

- 增加独立 `idna.h`，不要改变现有 ASCII hostname 校验语义。
- 第一阶段只承诺严格 IDNA2008 ToASCII/ToUnicode：输入按 UTF-8 处理，标签分隔符按 UTS #46 四种分隔符识别，输出为无隐含 NUL 的 ASCII 字节视图。
- 输出采用调用方提供的缓冲区和“容量不足返回 `ERANGE` 并报告所需长度”语义；错误偏移以输入 UTF-8 字节偏移报告。
- 严格拒绝未分配码点、DISALLOWED、未满足 CONTEXTJ/CONTEXTO、违反 RFC 5893 Bidi、NFC 不稳定或 A-label 往返不一致的输入。
- 不做 DNS、大小写显示、同形异义词检测、注册表策略、过渡 UTS #46 映射或 locale 依赖。

## 7. 数据与安全门禁

- 需要固定 Unicode 17.0.0 的 IDNA 派生数据与官方 `IdnaTestV2.txt`，记录下载来源、版本、SHA-256、许可证/使用条款和生成方式。
- 生成后的 C 静态范围表应进入仓库的 Unicode 数据目录，生成工具与原始数据不应在普通构建时联网下载。
- 需要为 ASCII、中文/日文/韩文、组合字符、RTL、Join Control、CONTEXTO、A-label 非法前缀、超长标签、超长域名和分隔符变体建立测试。
- 需要 fuzz UTF-8 输入、标签拆分、Punycode整数溢出、输出容量计算和 A-label 解码往返；所有失败路径必须有界且不分配无限内存。
- 数据来源和 Unicode License v3 审计已完成；在 Punycode、上下文和 Bidi 实现及规范测试通过前，不把不完整转换 API 暴露为“IDN 已支持”。

## 8. 待确认事项与下一步

- 需要确认产品默认采用“严格 IDNA2008”还是“非过渡 UTS #46 + IDNA2008”；两者对映射、Deviation 字符和兼容性有不同公共行为。
- Unicode 数据按 Unicode License v3 记录并随源码保留；这与已经明确授权的 PCRE2 源码内置是不同的第三方数据审计项，后续升级必须重新核对版本与哈希。
- Plan 阶段先固定严格 IDNA2008 API，再实现 Punycode、标签验证、域名转换、测试接线和安装/导出验证。

## 9. 研究结论

推荐方案为 C：固定 Unicode 17.0.0 数据，先实现严格 IDNA2008 ToASCII/ToUnicode；UTS #46 非过渡映射作为后续显式能力。当前不提交 IDN 代码，避免在派生属性和上下文规则缺失时产生不安全的伪支持。
