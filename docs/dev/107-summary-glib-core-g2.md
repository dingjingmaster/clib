# GLib core G.2 Variant double 基本类型首切片总结

> 文档元数据
> - 文件编号：107
> - 文档类型：summary
> - 文件路径：docs/dev/107-summary-glib-core-g2.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `C_VARIANT_TYPE_DOUBLE`、`c_variant_new_double()` 和 `c_variant_get_double()`。
- 类型签名解析增加 `d` 基本类型。
- 文本序列化使用长度前缀的十进制浮点表示，二进制序列化使用 clib 自有 little-endian 位表示。
- 现有 Variant Builder、Iterator 和嵌套容器自动复用该类型。

## 2. 公共契约

- double 值按 C `double` 保存，不承诺 NaN 载荷、跨架构浮点格式或 GLib GVariant 二进制兼容。
- canonical 文本格式为 `d<长度>:<%.17g 文本>`；二进制格式为 `D` 加 8 字节 little-endian 位模式。
- 序列化 round-trip 仅承诺 clib 自有格式；非法浮点文本返回 EINVAL。

## 3. 验证结果

- Variant/类型/序列化静态与共享定向测试：8/8（含导出和安装消费者）。
- 覆盖 double 构造、读取、嵌套和文本/二进制 round-trip。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

其他基本整数类型、Maybe、Dictionary、Variant 包装和完整类型一致性仍需独立契约。
