# M8 基础文本组件开发计划：glob、PCRE2、URI 与 ASCII 主机名

> 文档元数据
> - 文件编号：14
> - 文档类型：plan
> - 文档版本：v1.0.0
> - 最后更新：2026-08-01
> - 关联需求：启动 M8 无第三方基础文本组件
> - 关联调研：[14-research-m8-regex-uri.md](14-research-m8-regex-uri.md)

## 1. 目标与成功标准

- 任务目标：增加最小可用的 glob 匹配、PCRE2 UTF-8 正则、RFC 3986 通用 URI 解析/转义和 ASCII 主机名校验能力；第三方源码仅使用已授权的仓库内 PCRE2。
- 成功标准：公共头、聚合头、CMake、安装、精确导出和静态/共享消费均接线；非法输入、边界长度、容量不足和错误偏移有定向测试；完整 Linux CMake/CTest 通过。
- 前置条件：现有 `CStringView`、UTF-8/ASCII 工具、错误语义和发布验证入口保持可用；PCRE2 10.47 已导入并固定为私有静态构建，IDN 不纳入本切片。
- 非目标：不实现 DNS、具体 URI scheme 语义、URL 自动修复、Unicode IDNA2008、网络访问或 locale 行为；正则首批只提供编译和布尔匹配。

## 2. 修改边界

- 最大修改范围：新增 `src/core/glob.*`、`src/core/regex.*`、`src/core/uri.*`、`src/core/hostname.*`、固定第三方源码 `src/3thrd/pcre2` 及其测试、构建/安装/导出接线；同步模块文档、索引和本任务 Summary。
- 公共契约：glob 以原始字节匹配，支持 `*`、`?`、`[]` 字符类和反斜杠转义；URI 解析返回输入视图内的 component slices，不分配内存；hostname 首批只校验 ASCII LDH 标签、标签/总长度、空标签和可选末尾根点。
- 错误语义：参数无效返回 `EINVAL`，语法/编码错误返回 `EILSEQ`，输出容量不足返回 `ERANGE` 并报告所需长度，错误偏移使用 `size_t` 输出参数。
- 禁止触碰范围：不修改既有模块行为，不引入系统依赖，不改变 ABI 版本策略，不删除文件或改写历史；第三方源码只允许放在已授权的 `src/3thrd/pcre2`。
- 依赖关系：glob 仅依赖 `CStringView`；URI 复用 UTF-8 校验/字节视图但不依赖 hostname；hostname 仅依赖 ASCII/字符串视图；regex 私有链接 PCRE2 8-bit 静态目标。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L4 |
| 风险标签 | public-contract, security, performance-critical, release |
| 验证范围 | 受影响套件、静态/共享、安装消费、导出检查、全量 CTest |
| 记录级别 | 独立文档 |
| 命令权限 | C0/C1；不执行第三方下载、push 或历史操作 |
| 高风险开发门禁 | 是：URI 解析歧义、转义边界、模式匹配资源耗尽和公共 ABI |
| 破坏性操作 | 否 |
| 用户确认事项 | 已确认：不引入系统依赖，PCRE2 源码放入 `src/3thrd/pcre2` 私有静态内置；IDN 仍排除 |
| 止损/回滚方案 | 每个模块独立提交前验证；失败时保留上一个通过提交，不使用 reset/checkout 覆盖工作区 |

## 4. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 增加 `c_glob_match()` 及错误契约，覆盖通配符、字符类、转义、空模式和异常括号 | glob 定向测试、格式检查 | 完成；glob 静态/共享与独立头 3/3 |
| 2 | 增加 `CUri` component slice、通用 URI/reference 解析和 percent-encode/decode；保留空组件与未定义组件区别 | RFC 3986 样例、非法 `%`、UTF-8/ASCII 边界、错误偏移、容量测试 | 完成；URI 静态/共享与独立头 3/3 |
| 3 | 增加 ASCII hostname 校验，覆盖 LDH、标签长度 63、总长度 253、末尾根点和空标签 | hostname 定向边界测试、非法字符/长度测试 | 完成；hostname 静态/共享与独立头 3/3 |
| 4 | 接入聚合头、CMake 源码/头文件、安装清单、精确导出、独立头和 C++ 消费 | `format-check`、静态/共享构建、exports/install consumer | 完成 |
| 5 | 更新模块文档、任务索引和 Summary，记录已完成范围与残余风险 | `git diff --check`、文档索引检查 | 完成 |
| 6 | 执行完整发布链路并提交本切片 | 全量 CTest 159/159、ASan/UBSan 新模块定向 3/3、工作区审查 | 完成 |
| 7 | 固定 PCRE2 10.47，启用 8-bit Unicode/PIC，关闭 JIT、16/32-bit、工具和上游测试；增加 `CRegex` 编译/匹配适配器及错误/UTF-8测试 | regex 定向测试、安装消费、导出检查、全量 CTest、ASan/UBSan | 完成；全量 162/162，Sanitizer 定向 4/4 |

## 5. 验证计划

- 基础验证：项目约定的 `format-check`、静态/共享构建、定向 glob/URI/hostname 测试、全量 CTest。
- 高风险验证：ASan/UBSan 覆盖模式递归/回溯边界、URI 百分号解析和长度溢出；导出/安装测试确认无内部符号泄漏。
- 验证环境：Linux CMake 构建目录 `/tmp/clib-validation`，`BUILD_TESTING=ON`、`CLIB_BUILD_EXAMPLES=ON`。
- 不可执行验证项：Windows/macOS/Android 工具链；IDNA2008 规范测试。
- 残余风险：glob 的 Unicode 语义、URI scheme-specific 规范、PCRE2/Unicode 数据升级和跨平台行为仍待后续任务；IDNA 已由独立的 15 号任务完成。

## 6. 变更记录

| 日期 | 变更 | 原因 |
|------|------|------|
| 2026-08-01 | 创建 M8 第一切片计划 | 基于 Research 结论先交付无第三方基础组件 |
