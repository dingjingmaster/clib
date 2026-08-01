# M8 正则、URI 与主机名能力调研

> 文档元数据
> - 文件编号：14
> - 文档类型：research
> - 文档版本：v1.0.0
> - 最后更新：2026-08-01
> - 关联需求：启动 M8 简单模式、PCRE2 正则、URI、主机名和 IDN 能力细化

## 1. 问题与边界

- 问题描述：M7 的 UTF-8、Unicode 属性/分词和基础字符集转换已形成可复用底层；M8 尚无公共 API、第三方依赖接线或任务拆分。
- 调研目的：确定 M8 的首批可交付边界、PCRE2 引入门禁、URI 组件模型以及主机名/IDN 的依赖关系。
- 包含：简单模式（glob）、PCRE2 8-bit 正则适配、RFC 3986 通用 URI 解析/转义、ASCII 主机名校验，以及后续 IDNA 能力的前置约束。
- 不包含：具体 URI scheme 语义、DNS 查询、网络访问、TLS、URL 自动修复、locale 驱动行为和完整浏览器级 URL 标准化。
- 非目标：不承诺 IDNA2008 的完整 Unicode 映射实现；PCRE2 私有内置已获授权，但第三方源码仍须固定版本、许可证和构建裁剪审计。
- 禁止触碰范围：不改写既有公共 API，不删除现有模块，不修改提交历史，不执行 push 或清理工作区。

## 2. 当前证据

- 现有实现/现状：仓库当前没有正则、glob、URI、hostname 或 IDN 源文件；CMake 以显式源码清单构建，第三方源码按项目规则只能进入 `src/3thrd/<name>/` 并须完成版本、来源、许可证、裁剪和升级审计。
- 已知约束：项目使用 ISO C99/CMake 3.20+；公共库要求静态/共享双构建、精确导出、安装消费和不依赖 locale；M8 路线图明确要求第三方门禁、正则/URI fuzz 和资源上限。
- 外部事实：PCRE2 原生 API 以 `pcre2_compile()` 和 `pcre2_match()` 为核心，并提供 match/depth/heap limit；其 8-bit 库以字节为 code unit，适合先复用现有 UTF-8 字节视图。PCRE2 本身声明库代码线程安全，但每个匹配上下文仍应由调用方按实例管理。
- 外部事实：RFC 3986 将 URI reference 分为 URI 和 relative-ref，并要求通用解析先区分 scheme、authority、path、query、fragment；percent-encoding 与 reserved/unreserved 字符的处理不能与 scheme 语义混为一谈。
- 外部事实：RFC 3986 对非 ASCII registered name 建议使用 UTF-8 后 percent-encoding，面向 DNS 的国际化域名则应在查询前转换为 IDNA；因此 URI 通用解析和 IDN 转换必须分层。
- 当前环境证据：Linux 已提供 PCRE2 10.47 的 `pcre2.h`、`libpcre2-8.so` 和 `pkg-config` 元数据；这只证明本机可探测，不代表 Windows/macOS/Android 的依赖发现或发布策略已经确认。
- 用户决策：不引入系统依赖库；授权将固定版本 PCRE2 源码私有静态内置到 `src/3thrd/pcre2`。
- 第三方审计：导入 PCRE2 10.47 官方 release tarball，SHA-256 为 `47fe8c99461250d42f89e6e8fdaeba9da057855d06eb7fc08d9ca03fd08d7bc7`；主库采用 BSD-3-Clause with PCRE2 exception，JIT 的 2-Clause BSD 代码保留在源码中但构建关闭。
- 证据不足项：可接受的最低 PCRE2 版本、目标平台的 pkg-config/CMake package 名称、是否允许发布时启用系统 PCRE2，均未确认；IDNA2008 所需 Unicode 数据版本、Punycode 与 CONTEXT rules 也未完成实现设计。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵初判 | L4 |
| 风险标签 | third-party, public-contract, security, performance-critical, release |
| 命令权限 | C0/C1；本次源码导入由用户明确授权，仍不执行 push |
| 高风险开发门禁 | 是：第三方依赖、正则资源耗尽、Unicode/IDN 安全边界和公共 ABI |
| 破坏性操作 | 否；本阶段不删除或覆盖现有实现 |
| 用户已有修改 | 否；Research 开始前工作区干净 |
| 用户确认事项 | 已确认：不使用系统依赖，固定版本 PCRE2 源码私有静态内置 |

## 4. 候选方案

| 方案 | 核心思路 | 优点 | 风险/代价 | 适用条件 |
|------|----------|------|-----------|----------|
| A | PCRE2 作为可选系统依赖；`clib` 核心先提供 glob、URI 和 ASCII hostname，正则模块在检测到 PCRE2 时构建 | 不复制大型第三方源码；便于发行版维护；可对 PCRE2 统一设置 match/depth/heap limit | 不同平台依赖发现和版本差异；无 PCRE2 时能力不完整 | 允许可选依赖，且公共 API 能明确报告“功能不可用” |
| B | 审计后将固定版本 PCRE2 裁剪放入 `src/3thrd/pcre2/`，库内部静态链接 | 构建结果一致；调用者无需安装 PCRE2 | 许可证、升级、安全补丁、体积、符号隔离和多平台构建成本高 | 发布策略要求零外部运行时依赖，并完成第三方门禁 |
| C | 自研回溯正则引擎并覆盖 PCRE2 语法 | 无第三方依赖、接口完全可控 | 语法兼容性、资源耗尽、防御性实现和长期维护风险最高 | 仅限极小的简单模式子集，不适合替代 PCRE2 |

## 5. 推荐结论

- 推荐方案：保留已完成的 glob、URI 通用组件和 ASCII hostname 校验，并将已审计的固定版本 PCRE2 以 8-bit Unicode 静态库私有内置；IDN 继续单独立项。
- 取舍理由：项目规则要求第三方先完成体积、依赖、许可证、平台、符号和替代方案报告；PCRE2 官方 API 已提供资源限制，适合作为受控适配层，但其依赖策略不能在模糊需求下静默决定。
- 需要进入 Plan 的关键约束：
  1. 先固定各公共 API 的字节/UTF-8、所有权、错误码和容量语义。
  2. glob 只覆盖明确的 `*`、`?`、字符类和转义规则，不与正则语法混用。
  3. URI 先提供无 scheme 语义的 parse/compose、percent-encode/decode 和相对引用解析；不得把 URI 解析结果直接当作可访问网络资源。
  4. hostname 首批只做 ASCII LDH、标签长度、总长度和 trailing dot 规则；IDN 单独作为后续任务，依赖固定 Unicode 数据与 Punycode/IDNA 规范测试。
  5. PCRE2 适配层必须暴露编译错误位置、匹配结果/捕获范围和资源限制错误，并保证 PCRE2 符号不泄漏到公共导出表。
  6. 正则、URI 和 IDN 均需加入边界、非法输入、资源上限和 fuzz 验证；第三方导入前增加许可证与版本审计记录。
- 需要用户确认的问题：无；用户已授权固定版本源码私有静态内置。
- 后续验证方向：完成 PCRE2 静态/共享链接、导出隔离、安装消费和正则资源限制测试；随后再单独设计 IDNA2008。

## 6. 参考资料

- [PCRE2 manual pages](https://pcre2project.github.io/pcre2/doc/)
- [PCRE2 native API](https://pcre2project.github.io/pcre2/doc/pcre2api/)
- [RFC 3986: URI Generic Syntax](https://www.rfc-editor.org/rfc/rfc3986.html)
- [RFC 5890: IDNA Definitions and Document Framework](https://www.rfc-editor.org/rfc/rfc5890.html)
