# clib Project Workflow Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> `superpowers:subagent-driven-development` (recommended) or
> `superpowers:executing-plans` to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为 clib 创建项目级 Agent 覆盖规则，固定原地开发、阶段开始前提交
和异常工作区保护行为。

**Architecture:** 根目录 `AGENTS.project.md` 作为 clib 项目规则的唯一
覆盖层，由现有 `AGENTS.md` 加载机制自动发现。共享 `.dj-agent` 规则保持
不变，项目覆盖只收紧当前仓库的工作目录与提交策略。

**Tech Stack:** Markdown、Git、本地 Agent 工作流。

## Global Constraints

- 每次直接在当前 clib 检出目录工作，不主动创建、进入或切换 worktree。
- 只有用户在当前任务明确要求时才使用 worktree。
- 每个新需求或实施阶段开始前，先检查并提交上一阶段已完成、来源明确且
  验证通过的相关改动。
- 未知、无关、未完成或验证失败的改动不得自动暂存或提交，必须先报告。
- 项目默认自动提交本次相关代码、长期文档、索引和任务文档。
- 自动提交不授权 `git push`、历史改写、回退、清理或破坏性 Git 操作。
- 不修改共享 `.dj-agent` 安全规则。

---

> 文档元数据
> - 文件编号：2
> - 文档类型：plan
> - 文件路径：docs/dev/2-plan-project-workflow.md
> - 文档版本：v1.0.0
> - 最后更新：2026-07-31
> - 关联需求：docs/dev/2-task-project-workflow.md

## 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `AGENTS.project.md` | 创建 | 保存 clib 长期有效的工作目录、提交和 Git 安全边界 |
| `docs/dev/2-task-project-workflow.md` | 修改 | 记录实际实现、验证和总结 |
| `docs/dev/README.md` | 修改 | 更新任务和计划状态 |

### Task 1: 创建并启用项目工作流覆盖层

**Files:**

- Create: `AGENTS.project.md`
- Modify: `docs/dev/2-task-project-workflow.md`
- Modify: `docs/dev/README.md`

**Interfaces:**

- Consumes: 根 `AGENTS.md` 的项目覆盖层加载与安全门禁规则。
- Produces: clib 后续 Agent 任务默认遵守的原地开发和阶段提交规则。

- [ ] **Step 1: 验证覆盖文件尚不存在**

Run:

```bash
test ! -e AGENTS.project.md
```

Expected: PASS，证明本任务创建的是新的项目覆盖层。

- [ ] **Step 2: 创建最小项目覆盖文件**

Create `AGENTS.project.md`:

```markdown
# AGENTS.project.md

> clib 项目特有 Agent 配置覆盖层。与根 `AGENTS.md` 一起加载，只记录
> 当前项目长期有效的操作规则和安全边界。

## 1. 项目身份

- 项目名称：clib
- 仓库路径：`/data/code/clib`
- 主要语言与构建系统：ISO C99、CMake 3.20+

## 2. 工作区与分支规则

- 每次直接在当前 clib 检出目录工作，不主动创建、进入或切换 worktree。
- 只有用户在当前任务明确要求时才允许使用 worktree。
- 不因本规则自动创建、切换或删除分支。

## 3. 阶段检查点与提交规则

- 每个新需求或实施阶段开始前必须检查工作区状态。
- 如果存在上一阶段已完成、来源明确且验证通过的相关改动，必须先提交这些
  改动，再开始当前阶段的文件修改。
- 如果存在未知、无关、未完成或验证失败的改动，不得自动暂存或提交；必须
  先向用户说明并等待处理。
- 默认自动提交：是。任务完成并通过要求的验证、文档与索引更新后，只提交
  本次需求相关文件。
- 提交前必须检查暂存范围，不得使用 `git add .` 或 `git add -A`。
- 默认自动提交不授权 `git push`、历史改写、回退、清理或其他破坏性
  Git 操作；这些操作仍需用户在当前任务中明确授权。

## 4. 用户给出的长期规则

| 日期 | 规则/配置 | 适用范围 | 状态 | 来源 |
|------|-----------|----------|------|------|
| 2026-07-31 | 直接在当前项目修改，不使用默认 worktree | clib 全部开发任务 | 生效 | 用户确认 |
| 2026-07-31 | 每个新需求或实施阶段开始前提交上一阶段已验证改动 | clib 全部开发任务 | 生效 | 用户确认 |

## 5. 变更记录

| 日期 | 变更 | 原因 | 操作人/来源 |
|------|------|------|-------------|
| 2026-07-31 | 初始化项目覆盖层 | 固定 clib 工作目录与提交节奏 | 用户确认 |
```

- [ ] **Step 3: 验证规则内容**

Run:

```bash
test -f AGENTS.project.md
rg -n '当前 clib 检出目录|新需求或实施阶段|默认自动提交：是|git push|git add -A' \
    AGENTS.project.md
```

Expected: 文件存在，且五类关键规则全部匹配。

- [ ] **Step 4: 更新任务状态与索引**

Update `docs/dev/2-task-project-workflow.md`:

- 将执行计划的三个步骤全部标记为“已完成”。
- 在实现记录中列出 `AGENTS.project.md`、本任务文档和索引。
- 在验证记录中写入实际命令和结果。
- 将最终结果改为项目覆盖规则已生效，遗留风险改为无自动远端副作用。

Update the two number-2 rows in `docs/dev/README.md`:

- Task row status: `已完成`.
- Plan row status: `已完成`.

- [ ] **Step 5: 运行文档与工作区验证**

Run:

```bash
git diff --check
rg -n '\b(T[B]D|T[O]DO|F[I]XME|X[X]X)\b|[待]补充' \
    AGENTS.project.md docs/dev/2-task-project-workflow.md \
    docs/dev/2-plan-project-workflow.md
git status --short
```

Expected: `git diff --check` 成功；占位符搜索无输出；状态只包含本任务的
四个文件。

- [ ] **Step 6: 提交项目覆盖规则**

Run:

```bash
git add AGENTS.project.md docs/dev/README.md \
    docs/dev/2-task-project-workflow.md docs/dev/2-plan-project-workflow.md
git diff --cached --stat
git commit -m '[chore] 固化 clib 项目工作流规则' \
    -m '启用当前检出目录开发、阶段开始前提交和异常工作区保护；更新任务、计划与开发索引。'
```

Expected: 暂存范围只包含上述四个文件，提交成功，工作区干净。

## 变更记录

| 日期 | 变更 | 原因 |
|------|------|------|
| 2026-07-31 | 创建项目工作流实施计划 | 用户已复核并确认项目工作流设计 |
