# Summary：GVariant G4 Builder、值操作与 canonical 边界

## 完成内容

- Builder 支持 DictEntry、Dictionary、Fixed Array 和显式元素类型。
- Iterator 覆盖 Tuple、Array、Fixed Array、Dictionary、DictEntry、Maybe、Variant。
- 增加 `equal`、同类型标量 `compare`、稳定 hash 和 canonical 诊断打印。
- 保持 clib canonical 文本/二进制格式、64 层深度和非法输入边界。

## 验证

Variant 定向、导出和安装消费者 21/21 通过；普通/ASan/UBSan/TSan 全量 CTest 均为 301/301，Valgrind memory 10/10，`git diff --check` 和 format-check 通过。

## 后续

GVariant 完整类型系统首轮 G1–G4 已完成；后续仅在新的调研任务中扩展复合签名、排序 Dictionary 或 GLib 兼容格式，不回溯改变当前契约。
