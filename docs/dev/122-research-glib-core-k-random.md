# GLib core K.2 随机数与系统熵源调研

## 状态

Research 完成，已冻结最小系统熵源契约。

## 当前行为

`CRandom` 使用固定算法和显式 seed，适合测试、模拟和可复现协议；它不提供密码学安全性，UUID v4 的安全性也取决于调用方传入的随机源。

## 对照与决策

- GLib 同时提供可复现 `GRand` 和进程级随机入口；两者用途不同，clib 不将可预测 PRNG 隐式升级为安全源。
- 安全随机首切片只需要“填充任意字节缓冲区”接口，不复制 GLib 全局随机状态或算法。
- POSIX/Linux 优先使用 `getrandom`，不可用时回退到 `/dev/urandom`；Apple 使用系统 `arc4random_buf`；Windows 使用 BCrypt 系统首选 RNG。
- 失败必须返回 -1 并设置 errno；size 为 0 时允许 NULL buffer 并成功返回。
- API 不保存全局可预测状态，不承诺跨进程或跨平台字节序列可复现。

## 排除项

- 不替换 `CRandom` 算法，不新增隐式全局 PRNG。
- 不实现随机 double、全局 seed、系统日志或第三方密码学库适配。
