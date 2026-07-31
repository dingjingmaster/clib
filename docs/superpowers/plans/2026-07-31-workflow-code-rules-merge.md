# Workflow Code Rules Merge Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 合并用户当前未提交的工作流更新与 clib 既有专属规范，保留严格的最小修改门禁，并让格式、命名和验收规则不存在冲突。

**Architecture:** 安全边界由 `05-safety-gates.md` 定义，`20-plan.md` 只消费并记录边界，`50-review-checklist.md` 只验收边界。`30-code.md` 恢复 clib 专属章节，并在其后保留通用语言规则；用户本轮明确要求覆盖任何旧冲突。

**Tech Stack:** Markdown 工作流文档、Git 定向差异检查、ripgrep、`git diff --check`。

## Global Constraints

- 只修改 `.dj-agent/guide/05-safety-gates.md`、`.dj-agent/guide/20-plan.md`、`.dj-agent/guide/30-code.md`、`.dj-agent/guide/50-review-checklist.md` 和本计划状态。
- 保留用户当前四个工作流文件中的新增规则，不用旧版本整体覆盖。
- 恢复 ISO C99、C ABI、C++ 头文件兼容、`C_API`、符号隐藏、头文件布局、Doxygen 和所有权命名。
- C 结构体使用 `typedef struct _StructType StructType;`；该形式明确记录为用户指定且具有 ISO C 保留标识符风险的项目例外。
- C/C++ 指针和引用使用 `Type* name`、`Type& name`。
- C/C++ 函数声明、定义和调用使用 `function (`；函数式宏定义保持 `MACRO(args)`。
- 参数和局部变量使用 `versionText`，全局变量使用 `gVersionText`，文件静态变量使用 `gsVersionText`。
- 所有类型使用 UpperCamelCase；clib 公共类型继续使用 `C` 前缀。
- C 函数和非成员 C++ 函数使用 snake_case；C++ 成员函数使用 lowerCamelCase，并写成 `setTaskCount (int taskCount)`。
- 最小修改边界首次写入前必须声明；初始声明不要求逐项确认，只有范围扩大、未声明删除/覆盖/整体替换、用户修改冲突或高风险操作才要求明确确认。
- 不修改 `AGENTS.project.md`、项目源码、`.clang-format`、API、ABI 或构建行为。

---

### Task 1: 统一最小修改边界的声明与确认语义

**Files:**
- Modify: `.dj-agent/guide/05-safety-gates.md`
- Modify: `.dj-agent/guide/20-plan.md`
- Modify: `.dj-agent/guide/50-review-checklist.md`

**Interfaces:**
- Consumes: `05-safety-gates.md` 的最小修改门禁。
- Produces: Plan 阶段和 Review 阶段一致消费的“先声明、扩大时确认”模型。

- [x] **Step 1: 保存并检查用户现有差异**

Run:

```bash
git diff -- \
    .dj-agent/guide/05-safety-gates.md \
    .dj-agent/guide/20-plan.md \
    .dj-agent/guide/50-review-checklist.md
```

Expected: 显示用户新增的最小修改门禁、Plan 记录要求和 Review 验收要求；不得丢失这些新增内容。

- [x] **Step 2: 修正安全门禁的确认条件**

在 `.dj-agent/guide/05-safety-gates.md` 的“最小修改门禁”中保留必要性判断、禁止顺带修改和禁止事后补办授权，并明确加入：

```text
- 首次写入前必须声明最小修改边界；L0/L1 可在对话中简要声明，L2+ 写入 Plan、任务文档或对话计划。初始边界的声明不要求用户逐项回复确认。
- 只有需要扩大已声明范围，执行未声明的删除、覆盖或整体替换，触碰用户已有修改，或者执行命令权限规定的高风险操作时，才必须暂停并取得用户明确确认。
```

删除或改写任何暗示“普通初始边界也必须由用户回复确认”的句子。

- [x] **Step 3: 保持 Plan 对最小修改边界的记录要求**

确认 `.dj-agent/guide/20-plan.md` 继续要求列出：

```text
必要文件和代码区域、每项修改的直接原因、必要测试/文档/生成文件、
已知删除、覆盖或整体替换、禁止触碰范围和需确认操作。
```

该文件不重复定义“何时确认”，只引用 `05-safety-gates.md`。

- [x] **Step 4: 修正 Review 验收措辞**

把 `.dj-agent/guide/50-review-checklist.md` 的范围与安全结论改为：

```text
所有变更均位于已声明的最小修改边界内；任何范围扩大、删除、覆盖或整体替换均已提前获得必要确认；没有造成用户已有修改损失。
```

不得再使用“用户最后确认的最小修改边界”作为所有任务的统一前提。

- [x] **Step 5: 检查三份规则没有确认语义冲突**

Run:

```bash
rg -n '最小修改边界|明确确认|逐项回复确认|用户最后确认' \
    .dj-agent/guide/05-safety-gates.md \
    .dj-agent/guide/20-plan.md \
    .dj-agent/guide/50-review-checklist.md
```

Expected:

- 存在初始边界只需声明的规则。
- 存在范围扩大和高风险操作必须确认的规则。
- 不存在要求所有初始边界都由用户回复确认的规则。

- [x] **Step 6: 验证并提交安全边界规则**

Run:

```bash
git diff --check
git add \
    .dj-agent/guide/05-safety-gates.md \
    .dj-agent/guide/20-plan.md \
    .dj-agent/guide/50-review-checklist.md
git diff --cached --check
git diff --cached --name-only
git commit -m "[docs] 统一最小修改边界语义"
```

Expected: 暂存和提交只包含上述三份工作流文件，`.dj-agent/guide/30-code.md` 仍保持未暂存。

### Task 2: 恢复并合并 clib 专属代码规范

**Files:**
- Modify: `.dj-agent/guide/30-code.md`
- Modify: `docs/superpowers/plans/2026-07-31-workflow-code-rules-merge.md`

**Interfaces:**
- Consumes: 用户当前 `30-code.md` 中的最小修改规则和通用多语言规则。
- Produces: clib 专属规则优先、通用规则补充的单一代码规范。

- [x] **Step 1: 恢复 clib 专属章节结构**

在 `.dj-agent/guide/30-code.md` 中恢复：

```text
4.1 clib：语言与 ABI
4.2 clib：命名
4.3 clib：头文件与排版
4.4 通用编码规范
```

保留用户新增的最小修改边界条款，并明确冲突优先级：

```text
用户当前明确要求
-> AGENTS.project.md
-> clib 专属规则
-> 既有公共契约/第三方/框架/工具链固定名称
-> 通用语言规则
-> 相邻既有风格
```

- [x] **Step 2: 恢复语言、ABI 和公共接口规则**

`4.1` 必须包含：

```text
ISO C99
C99/C++11 头文件直接包含
C ABI
stdbool.h 的 bool/true/false
size_t 与 stdint.h 定宽类型
不透明公共对象
C_API、C_BEGIN_EXTERN_C、C_END_EXTERN_C
默认隐藏非公开动态库符号
CLIB_STATIC 与 CLIB_BUILD_SHARED
```

- [x] **Step 3: 合并最终命名规则**

`4.2` 使用：

```c
typedef struct _StructType StructType;
```

并明确：

```text
参数和局部变量：versionText
全局变量：gVersionText
文件作用域静态变量：gsVersionText
C++ 非静态成员变量：mTaskCount
C++ 静态成员变量：gsInstance
C/非成员 C++ 函数：set_task_count
C++ 成员函数：setTaskCount
```

同时恢复：

```text
公开函数 c_ 前缀
公共类型 C 前缀
公共宏和枚举值 C_ 前缀
文件名小写字母加中划线
new/free、ref/unref、take/steal、borrow/static
```

不得保留 `kMaxTaskCount` 作为 C++ 常量规则；C 和 C++ 的 `const` 对象均按所在作用域的变量规则命名。

- [x] **Step 4: 合并最终排版和头文件规则**

`4.3` 和 `4.4` 都必须与以下示例一致：

```c
C_API CArray* c_array_new (size_t elementSize);
```

```cpp
class TaskRunner
{
public:
    void setTaskCount (int taskCount);

private:
    static TaskRunner* gsInstance;
    int mTaskCount;
};
```

同时恢复：

```text
源码和头文件同放 src/ 并按模块分目录
生成头放 build/include/clib
安装时显式列出公共头
include guard 不带尾随下划线
C_BEGIN_EXTERN_C/C_END_EXTERN_C
include 顺序
4 空格、120 列、单行单变量
Doxygen 公共 API 注释
```

- [x] **Step 5: 扫描必需规则和相反规则**

Run:

```bash
rg -n 'ISO C99|C ABI|C_API|C_BEGIN_EXTERN_C|默认隐藏|include/clib|Doxygen|new/free|ref/unref|take/steal' \
    .dj-agent/guide/30-code.md

! rg -n 'Type \\*name|Type &name|set_task_count \\(int taskCount\\)|setTaskCount\\(|kMaxTaskCount|typedef struct StructType' \
    .dj-agent/guide/30-code.md
```

Expected: 必需规则全部存在，相反规则无匹配。`setTaskCount (int taskCount)` 和 `typedef struct _StructType StructType;` 必须存在。

- [x] **Step 6: 审阅最终 diff 的必要性和范围**

Run:

```bash
git diff -- .dj-agent/guide/30-code.md
git diff --check
git status --short
```

Expected: `30-code.md` 的每处变化都用于保留用户更新、恢复 clib 规则或解决已确认冲突；没有项目源码、`.clang-format`、`AGENTS.project.md` 或其他未声明文件变化。

- [x] **Step 7: 更新计划状态并提交**

将本计划的所有复选框从 `[ ]` 改为 `[x]`，然后运行：

```bash
git add \
    .dj-agent/guide/30-code.md \
    docs/superpowers/plans/2026-07-31-workflow-code-rules-merge.md
git diff --cached --check
git diff --cached --name-only
git commit -m "[docs] 合并 clib 工作流代码规范"
```

Expected: 提交只包含 `30-code.md` 和本计划。

- [x] **Step 8: 提交后最终复核**

Run:

```bash
test -z "$(git status --short)"
git diff --check
git log -3 --oneline
```

Expected: 工作区干净；设计、安全边界和代码规范提交依次可见。
