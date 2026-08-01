# M8 第一切片开发结论摘要：glob、URI 与 ASCII 主机名

> 文档元数据
> - 文件编号：14
> - 文档类型：summary
> - 文档版本：v1.0.0
> - 完成日期：2026-08-01
> - 关联需求：M8 无第三方基础文本组件
> - 关联调研：[14-research-m8-regex-uri.md](14-research-m8-regex-uri.md)
> - 关联计划：[14-plan-m8-regex-uri.md](14-plan-m8-regex-uri.md)

## 1. 最终结果

- 原始需求：启动 M8 简单模式、PCRE2 正则、URI、主机名和 IDN 能力。
- 最终方案：先交付无第三方的原始字节 glob、RFC 3986 通用 URI/percent 编解码和 ASCII hostname 校验；PCRE2 与 IDN 保留后续门禁任务。
- 完成状态：部分完成（第一切片完成）。
- 需求变更：未变更；按 Research 结论排除了第三方下载和 IDN 实现。

## 2. 关键改动

- 新增 `c_glob_match()`：支持 `*`、`?`、字符类、否定类和反斜杠转义，采用迭代式星号回溯，不分配内存。
- 新增 `CUri`、`c_uri_parse()`、`c_uri_percent_encode()` 和 `c_uri_percent_decode()`：返回输入视图切片，区分未定义/空组件，严格校验 percent 编码。
- 新增 `c_hostname_validate()`：校验 ASCII LDH、标签长度 63、名称主体长度 253 和可选末尾根点，不执行 DNS/IDN。
- 完成聚合头、安装头、静态/共享构建、独立头、导出白名单和 C++ 消费接线。
- 计划偏差：无；后续修正了既有 UTF-16 读取表达式的类型转换告警，使 sanitizer 可在严格告警模式下运行。
- 后续修正：补初始化 glob 字符类预校验状态，消除空文本模式路径的未定义读取风险。

## 3. 安全门禁结果

| 项 | 结论 |
|----|------|
| 风险矩阵 | L4 |
| 风险标签 | public-contract, security, performance-critical, release |
| 验证范围 | 全量 |
| 命令权限 | C0/C1；未执行第三方下载或 push |
| 高风险项 | 有：glob 模式边界、URI 转义和公共导出；已覆盖错误路径、容量和安装消费 |
| 破坏性操作 | 无 |
| 用户已有修改 | 无；开始前工作区干净 |
| 用户确认事项 | 无；PCRE2/IDN 未引入 |
| 副作用/风险 | 有：URI 仍不解析 scheme-specific 语义，hostname/URI 不支持 IDN，glob 仅按原始字节匹配 |

## 4. 验证结果

- 验证环境：Linux，CMake 3.20+，`/tmp/clib-validation`，测试和示例构建开启。
- 执行验证：`format-check`；完整静态/共享构建；CTest 全量 159/159；exports_shared、install_consumer、独立头和 C++ 消费均通过。
- 高风险验证：`/tmp/clib-m8-sanitize` 使用 ASan/UBSan，glob/hostname/URI 静态定向测试 3/3 通过。
- 未执行验证项：Windows、macOS、Android 工具链；PCRE2 适配器和第三方依赖策略；IDNA2008 规范测试。
- 残余风险：本机存在 PCRE2 10.47，但尚未确认跨平台系统依赖策略，因此本次不引入 PCRE2 构建依赖；IDNA 仍未实现。

## 5. 后续事项

- 技术债：补充 URI scheme-specific 组件语义和更系统的 RFC 3986 规范向量；评估 glob 的 Unicode/路径分隔符策略。
- 后续建议：先确认 PCRE2 系统可选依赖或内置源码策略，再实现正则适配层；IDN 单独按固定 Unicode 数据、Punycode 和 IDNA 规范立项。
- 关联提交：`701e456`、`56783d2`、`1ef3d86`。
