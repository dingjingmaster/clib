# GLib core K.21 大小格式化输出 flags 调研

## 状态

Research 完成，选择 long、only value、only unit 三个输出 flags。

## 决策

- `LONG_FORMAT` 在人类可读值后追加精确数量和单位。
- `ONLY_VALUE` 与 `ONLY_UNIT` 分别只返回当前选择的数值或单位。
- 三类输出 flags 互斥；与 IEC/bit flags 可组合；不依赖 locale。

## 明确排除

- 不实现本地化数字分组、翻译、格式字符串注入或额外单位体系。
