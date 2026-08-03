# GLib core K.17 locale 变体调研

## 状态

Research 完成，选择 X/Open locale 字符串变体首切片。

## 决策

- 按 language、territory、codeset、modifier 四个组件解析 locale。
- 按 GLib 顺序返回保留组件的降级组合，输入本身始终位于列表首项。
- 返回拥有型列表，不访问 locale 数据库、不修改 locale。

## 明确排除

- 不实现 CEN locale 格式、别名映射、语言协商或规范化。
