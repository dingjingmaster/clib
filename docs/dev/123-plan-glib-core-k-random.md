# GLib core K.2 系统熵源计划

## 目标

新增独立的 `c_random_system_bytes()`，为密钥、令牌和 nonce 提供操作系统熵源；保持 `CRandom` 的可复现语义不变。

## 实现步骤

1. 增加内部 portability entropy 接口及 POSIX/Apple/Windows 实现。
2. 在 `random.h` 暴露中文所有权和失败语义注释。
3. 增加空输入、参数错误、非确定性调用和安装头文件测试。
4. 接入静态/共享库、导出白名单、文档和 Linux sanitizer/Valgrind 回归。

## 公共契约

- `c_random_system_bytes(buffer, size)` 不保存输入、不分配调用方可见对象。
- size 为 0 时 buffer 可以为 NULL；size 非零而 buffer 为 NULL 返回 `EINVAL`。
- 系统熵源失败返回 -1 并设置 errno；函数不回退到 `CRandom`。

## 明确排除

- 不承诺输出可复现，不提供全局 seed 或线程局部 PRNG。
- 不替换 UUID 现有输入模型，不实现密码学算法封装。
