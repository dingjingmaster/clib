# GLib core F.5 目录迭代 rewind 首切片总结

> 文档元数据
> - 文件编号：104
> - 文档类型：summary
> - 文件路径：docs/dev/104-summary-glib-core-f5.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 为 `CDirectory` 增加 `c_directory_rewind()`。
- POSIX 重置目录流，Windows 重新打开保存的查找模式。
- 不改变名称借用、无序迭代和非并发调用契约。

## 2. 公共契约

- rewind 成功后下一次读取从目录首项开始。
- 迭代器仍由调用方独占使用，返回名称仍只借用到下一次读取或释放前。
- 平台句柄重置失败返回 -1 并设置 errno；释放仍负责关闭当前句柄。

## 3. 验证结果

- 目录迭代器静态/共享、独立头、导出和安装消费者：5/5。
- 覆盖首项读取、rewind 后首项复现、结束和非法参数边界。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

目录递归、符号链接、权限和文件属性仍需独立契约，不由 rewind 隐式提供。
