# GLib core K.2 系统熵源首切片

## 状态

已完成。

## 实现内容

- 新增 `c_random_system_bytes()`。
- Linux/POSIX 优先使用 `getrandom`，在系统不支持或被禁止时回退到 `/dev/urandom`。
- Apple 使用 `arc4random_buf`，Windows 使用 BCrypt 系统首选 RNG。
- 保持 `CRandom` 算法、seed 和可复现行为完全不变。

## 验证

- 随机静态/共享、独立头、导出和安装消费者测试通过。
- 覆盖零长度输入、NULL 参数、连续系统熵调用和既有 PRNG round-trip。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
