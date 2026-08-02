# M11 Variant 独立 fuzz harness 总结

## 结果

- 增加独立 `variant_fuzz_static` / `variant_fuzz_shared` CTest 目标。
- 增加布尔、边界整数、空/非空字符串、空/嵌套 Tuple、空/边界 Array 的
  canonical 文本向量，并覆盖文本到二进制再解析。
- 增加显式非法文本/二进制向量，以及固定种子的有限变异输入回归。
- harness 只链接 clib，不引入 libFuzzer、系统第三方库或运行时依赖；不改变
  公共 ABI 和 Variant 序列化格式。

## 验证

- Linux 静态/共享 harness：定向 CTest 2/2、ASan/UBSan 2/2、TSan 2/2、
  Valgrind 静态/共享均通过；全量 CTest 265/265，cppcheck、clang-tidy 和
  clang-format 通过。
- Windows、macOS、Android：按当前任务范围暂未执行。
