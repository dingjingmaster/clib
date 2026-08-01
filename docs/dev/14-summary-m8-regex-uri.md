# M8 基础文本组件开发结论摘要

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
- 最终方案：交付原始字节 glob、PCRE2 UTF-8 正则、严格 IDNA2008 ToASCII、RFC 3986 通用 URI/percent 编解码和 ASCII hostname 校验；PCRE2 与 Unicode IDNA 数据固定源码私有内置。
- 完成状态：部分完成（glob/URI/hostname/PCRE2/严格 IDNA 双向转换和非过渡 UTS #46 ToASCII 已实现，完整规范向量扫描仍待完成）。
- 需求变更：用户明确授权 PCRE2 10.47 源码放入 `src/3thrd/pcre2`，不引入系统依赖。

## 2. 关键改动

- 新增 `c_glob_match()`：支持 `*`、`?`、字符类、否定类和反斜杠转义，采用迭代式星号回溯，不分配内存。
- 新增 `CUri`、`c_uri_parse()`、`c_uri_percent_encode()` 和 `c_uri_percent_decode()`：返回输入视图切片，区分未定义/空组件，严格校验 percent 编码。
- 新增 `c_hostname_validate()`：校验 ASCII LDH、标签长度 63、名称主体长度 253 和可选末尾根点，不执行 DNS/IDN。
- 新增 `c_idna_to_ascii()`：使用 Unicode 17.0.0 IDNA 派生属性、NFC、上下文/Bidi 校验和 Punycode 转换 UTF-8 域名。
- 新增 `CRegex`：使用私有 PCRE2 10.47 8-bit Unicode 静态库，提供 UTF-8 编译、布尔匹配和捕获范围查询；配置 match/depth/heap 限制，编译错误报告偏移，PCRE2 符号不进入公共导出表。
- 第三方记录：官方 release tarball，SHA-256 `47fe8c99461250d42f89e6e8fdaeba9da057855d06eb7fc08d9ca03fd08d7bc7`；启用 Unicode/PIC，关闭 JIT、16/32-bit、工具和上游测试；许可证见 `src/3thrd/pcre2/LICENCE.md`。
- 完成聚合头、安装头、静态/共享构建、独立头、导出白名单和 C++ 消费接线。
- 计划偏差：无；后续修正了既有 UTF-16 读取表达式的类型转换告警，使 sanitizer 可在严格告警模式下运行。
- 后续修正：补初始化 glob 字符类预校验状态，消除空文本模式路径的未定义读取风险。

## 3. 安全门禁结果

| 项 | 结论 |
|----|------|
| 风险矩阵 | L4 |
| 风险标签 | public-contract, security, performance-critical, release |
| 验证范围 | 全量 |
| 命令权限 | C0/C1；源码导入经用户授权，未执行 push |
| 高风险项 | 有：glob 模式边界、URI 转义和公共导出；已覆盖错误路径、容量和安装消费 |
| 破坏性操作 | 无 |
| 用户已有修改 | 无；开始前工作区干净 |
| 用户确认事项 | 不引入系统依赖；已授权 PCRE2 源码私有静态内置 |
| 副作用/风险 | 有：URI 仍不解析 scheme-specific 语义，hostname/URI 不支持 IDN，glob 仅按原始字节匹配 |

## 4. 验证结果

- 验证环境：Linux，CMake 3.20+，`/tmp/clib-validation`，测试和示例构建开启。
- 执行验证：`format-check`、完整静态/共享构建、导出/安装消费、独立头、C++ 消费和全量 CTest 162/162 均通过。
- 高风险验证：已有 `/tmp/clib-pcre2-sanitize` 的 glob/hostname/URI/regex 静态定向测试 4/4 通过；捕获 API 增量 regex 静态/共享/独立头 3/3 通过，完整发布验证待增量完成。
- 未执行验证项：Windows、macOS、Android 工具链；IDNA2008 规范测试。
- 残余风险：PCRE2/Unicode 数据升级和跨平台行为仍待后续任务；IDNA 完整规范向量扫描和 UTS #46 ToUnicode 兼容性仍待评估。

## 5. 后续事项

- 技术债：补充 URI scheme-specific 组件语义和更系统的 RFC 3986 规范向量；评估 glob 的 Unicode/路径分隔符策略。
- 后续建议：补充正则捕获范围/更完整资源耗尽向量；IDN 单独按固定 Unicode 数据、Punycode 和 IDNA 规范立项。
- 关联提交：`701e456`、`56783d2`、`1ef3d86`；PCRE2 适配提交待本次提交生成。
