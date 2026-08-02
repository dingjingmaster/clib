# GLib core H.4 Custom Source 手动触发首切片总结

> 文档元数据
> - 文件编号：111
> - 文档类型：summary
> - 文件路径：docs/dev/111-summary-glib-core-h4.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `c_source_new_custom()` 和 `c_source_trigger()`。
- Custom Source 绑定创建时的单个 Context，由调用方手动触发一次 dispatch。
- 回调返回值不自动产生下一次 dispatch；Source destroy、优先级和引用保护复用现有实现。
- 接入已有 Source 静态/共享测试、导出和安装消费者。

## 2. 公共契约

- Custom Source 不自动轮询，不拥有 Poll 描述符，不支持 attach/detach 或跨 Context 迁移。
- `c_source_trigger()` 只投递一次回调；Source 已 destroy 或类型不匹配时失败。
- Source 回调在绑定 Context 中执行；Context 必须保持有效直到 Source destroy 完成。
- 同一 Source 不承诺并发 trigger；destroy 与 trigger 并发时只有成功提交的引用保持有效。

## 3. 验证结果

- Source 静态/共享、导出和安装消费者：4/4。
- 覆盖手动 trigger、回调执行、回调返回 true 不重复触发和显式 destroy。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

prepare/query/check/dispatch 自定义轮询、attach/detach、ready time 和 thread-default context 仍需独立契约。
