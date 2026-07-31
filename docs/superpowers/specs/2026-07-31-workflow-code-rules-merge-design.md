# 工作流代码规范合并设计

## 目标

合并当前未提交的工作流更新和 clib 已有代码规范，在保留新版最小修改门禁的同时，恢复被删除的 clib 专属规则，并消除工作流、模块文档和格式工具之间的冲突。

## 修改边界

实施阶段只修改：

- `.dj-agent/guide/05-safety-gates.md`：澄清最小修改边界的声明与确认条件。
- `.dj-agent/guide/20-plan.md`：保持对最小修改边界的计划要求。
- `.dj-agent/guide/30-code.md`：恢复 clib 专属规则并合并最终格式与命名规则。
- `.dj-agent/guide/50-review-checklist.md`：修正最小修改边界的验收措辞。

不修改 `AGENTS.project.md`、项目源码、`.clang-format`、公共 API、ABI 或构建行为。现有 `.clang-format` 已能执行本设计要求的指针和函数空格规则。

## clib 专属规则

`30-code.md` 恢复独立的 clib 章节，作为通用 C/C++ 规范之上的项目规则，包含：

- 只使用 ISO C99 实现。
- 公共头文件可由 C99 和 C++11 及以上编译器直接包含。
- 公共 ABI 使用 C ABI。
- 公开函数使用 `C_API` 和 `c_` 前缀，并位于 `C_BEGIN_EXTERN_C`、`C_END_EXTERN_C` 之间。
- 动态库默认隐藏非公开符号；静态库和动态库继续使用既有构建宏。
- 恢复公共类型、宏、文件名、头文件布局、include guard、include 顺序和 Doxygen 规则。
- 恢复 `new/free`、`ref/unref`、`take/steal`、`borrow/static` 等所有权命名。

通用规范不能覆盖 clib 专属规则。发生冲突时按以下优先级处理：

1. 用户当前明确要求。
2. `AGENTS.project.md` 中的项目规则。
3. `30-code.md` 的 clib 专属规则。
4. 既有公共契约、第三方、框架和工具链固定名称。
5. 通用语言规则。
6. 相邻既有风格。

## 格式与命名

### C 结构体

使用：

```c
typedef struct _StructType StructType;

struct _StructType
{
    int itemCount;
};
```

`_StructType` 采用用户明确指定的项目形式。由于下划线后紧跟大写字母属于 ISO C 实现保留标识符，规范必须把它标记为显式项目例外，不得描述为不存在保留标识符风险。

### 指针、引用和函数空格

C 和 C++ 统一使用：

```c
Type* name;
Type& name;
function ();
```

函数声明、定义和调用中的函数名与 `(` 之间保留一个空格。函数式宏定义仍使用 `MACRO(args)`，因为宏名与参数列表之间插入空格会改变预处理器语义。

### 变量、类型和函数

- 参数和局部变量：lowerCamelCase，不加前缀，例如 `versionText`。
- 全局变量：lowerCamelCase，加 `g` 前缀，例如 `gVersionText`。
- 文件作用域静态变量：lowerCamelCase，加 `gs` 前缀，例如 `gsVersionText`。
- C++ 非静态成员变量：lowerCamelCase，加 `m` 前缀。
- C++ 静态成员变量：lowerCamelCase，加 `gs` 前缀。
- 类型：UpperCamelCase；clib 公共类型继续额外使用 `C` 前缀。
- C 函数和非成员 C++ 函数：小写单词加下划线。
- C++ 成员函数：lowerCamelCase，但仍保留函数名后的空格，例如
  `setTaskCount (int taskCount)`。
- C `const` 对象遵守所在作用域的变量规则。
- C++ 常量不使用单独的 `k` 前缀，仍遵守所在作用域的变量规则。

## 最小修改边界

最小修改边界使用“先声明，扩大时确认”的模型：

- 首次写入前必须声明必要文件、相关区域、每项变更的直接原因和验证方式。
- L0/L1 可在对话中简要声明；L2 及以上写入 Plan、任务文档或对话计划。
- 初始边界的声明不要求用户逐项回复确认。
- 只有需要扩大已声明范围，执行未声明的删除、覆盖或整体替换，触碰用户已有修改，或者执行命令权限规定的高风险操作时，才必须暂停并取得用户明确确认。
- 不能通过事后 Summary 或 diff 为未确认的范围扩大补办授权。

审查清单使用：

```text
所有变更均位于已声明的最小修改边界内；
任何范围扩大、删除、覆盖或整体替换均已提前获得必要确认；
没有造成用户已有修改损失。
```

不得再要求每项普通 L0/L1 修改都位于“用户最后确认”的边界内。

## 验证

- 检查四个工作流文件的 diff，只包含本设计边界内的规则合并。
- 扫描 `30-code.md`，确认 ISO C99、C ABI、`C_API`、符号隐藏、头文件布局、Doxygen 和所有权命名均已恢复。
- 扫描相反规则，确认不存在 C++ 右侧指针、C++ 函数无空格、成员函数 snake_case、`k` 常量前缀或无下划线结构体标签示例。
- 检查最小修改边界只在扩大范围和高风险场景要求明确确认。
- 运行 `git diff --check`。
