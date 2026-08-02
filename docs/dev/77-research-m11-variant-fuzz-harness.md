# M11 Variant 独立 fuzz harness 调研

## 目标

在现有 Variant canonical 文本/二进制序列化回归基础上增加独立 fuzz harness，覆盖
合法规范向量、结构化随机值、文本扰动和二进制扰动；测试只链接 clib，不引入
libFuzzer、系统运行时或第三方库。

## 边界

- fuzz harness 是独立 CTest 可执行文件，不改变公共 API/ABI。
- 合法文本向量必须解析成功并保持 canonical 文本稳定。
- 合法二进制向量必须解析成功并可重新编码。
- 破坏性输入只要求返回失败，不要求固定错误码，但不得崩溃、越界或泄漏。
- 随机生成保持固定 seed 和有限迭代次数，保证普通测试确定性和可复现。

## 风险

- 文本与二进制扰动可能触发深度、长度、整数边界和 UTF-8 校验路径。
- 测试不得把“解析失败”误判为库错误；只有合法规范向量断言成功。
- sanitizer 与 Valgrind 需要覆盖新 harness，确认失败输入路径释放完整。

## 结论

采用独立 `variant_fuzz_static/shared` 测试目标，复用现有 Variant 序列化 API，
不引入外部 fuzz runtime；完成后更新 M11 状态和发布验证记录。
