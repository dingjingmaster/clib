# Summary：GLib core 完整能力对齐（DateTime 本地构造切片）

## 路由结论

- 需求级别：L4
- 风险标签：`memory,lifecycle,concurrency,public-contract,config-format,data-migration,system,performance-critical,release`
- 验证范围：全量
- 记录级别：独立文档

## 本轮完成

- 新增 `c_datetime_init_local()`，按调用时 `c_timezone_init_current()` 采样的系统固定 UTC 偏移初始化日历字段。
- 公共头、共享库导出白名单和 DateTime 回归测试同步接线。
- 回归测试使用独立 DateTime 对象，验证本地偏移范围及 Unix 微秒值；不改变既有 UTC epoch 断言。

## 验证

- `cmake --build build`：通过。
- DateTime/扩展 DateTime/独立头定向 CTest：5/5 通过。
- `ctest --test-dir build --output-on-failure`：306/306 通过，包含共享导出和安装消费者。
- `git diff --check`：通过。

## 审视与残余风险

- 公共契约：仅追加 API，未修改既有结构体布局或函数语义；失败路径复用固定偏移构造的 errno 语义。
- 系统边界：本入口只保存调用时固定偏移，不承诺命名时区身份或 DST 历史规则；命名时区仍使用既有 `CTimeZoneRules` API。
- 本轮未重复执行 ASan/UBSan/TSan、Valgrind、cppcheck 和 clang-tidy；这些检查需在 233 号需求阶段收口时统一执行。
- 233 号完整对齐计划仍在进行，后续工作包未因本轮完成而关闭。
