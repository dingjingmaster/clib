# Summary：容器和 KeyFile/Bookmark 补齐

## 结果

完成 GLib core gap 计划 L6：容器审计、KeyFile groups/keys 与 locale 字符串、Bookmark 元数据/应用/分组/private/删除和 Unix 秒字段均已落地。已有容器能力确认覆盖当前范围，因此没有重复新增容器 ABI。

KeyFile 增加拥有型顺序快照及 locale 专属键优先、基础键回退。Bookmark 增加 MIME、应用信息、分组快照、private、条目/应用/分组删除和 added/modified/visited Unix 秒字段；XBEL 子集保持稳定条目顺序、XML 转义和 round-trip。

## 提交

- `a43f2e4 feat: add keyfile groups and locales`
- `567df52 feat: complete bookmark metadata alignment`
- `3a5c4ca fix: satisfy bookmark analysis checks`

## 验证

- 普通 CTest：301/301
- ASan/UBSan CTest：301/301
- TSan CTest：301/301
- Valgrind MemCheck：10/10
- format-check、cppcheck、导出检查、安装消费者：通过
- clang-tidy：新 L6 代码无新增问题；全量仍被既有 `time-zone.c` 不安全字符串/条件赋值/空指针路径、`variant.c` 宏参数和 `variant-serialize.c` 条件赋值/递增表达式等基线问题阻断

## 后续边界

本计划的 L6 已完成。Bookmark 当前是明确冻结的扁平 XBEL 子集，不扩展到 GLib 全部 namespace metadata、图标和废弃 API 兼容语义；KeyFile locale 也保持显式 locale 与基础键回退，不引入 locale 数据库。
