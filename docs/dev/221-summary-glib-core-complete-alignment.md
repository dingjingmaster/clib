# Summary：GLib core 完整能力对齐下一阶段

## 本轮完成

- 更新 `docs/dev/91-research-glib-core-gap.md`，区分初始差距快照与 2026-08-03 当前状态。
- 确认 D.1 编码/Unicode、A/B/C/E/F/G/H/I/J/K 首切片的已完成范围。
- 明确 GVariant、历史 DateTime/TimeZone、可扩展 MainContext/Source、文件系统安全、Process owning
  reaper/process group、容器/KeyFile/Bookmark 六个仍需完整设计的方向。
- 新增 `221-research-glib-core-complete-alignment.md` 和 `221-plan-glib-core-complete-alignment.md`，冻结执行顺序、
  依赖、公共契约门禁、验证门禁和禁止提前实现的事项。
- 更新 91 计划入口、开发索引和总开发事实。

## 代码与验证边界

本轮没有修改源码、公共 ABI、构建配置或测试代码；未进入 Code 阶段。
`git diff --check` 已通过。下一步从 L1 GVariant 完整类型系统单独开始 Research/Plan，完成后再实现。
