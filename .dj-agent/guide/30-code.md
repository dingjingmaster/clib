# 30-code.md

> 导航：上一节 `20-plan.md` ｜ 下一节 `40-summary.md`
>
> 编码阶段执行约束：先思考、简洁优先、精准修改、目标驱动。必须同时遵守 `05-safety-gates.md`。

## 1. 编码前先思考

- 不要假设。不要隐藏困惑。揭示权衡。
- 明确陈述假设；先快速探查，仍不确定或涉及取舍/风险时再提问。
- 如果存在多种解释，全部列出，不要默默选择。
- 如果有更简单方法，主动提出；必要时提出反对意见。
- 快速探查后仍不清楚时，暂停并先澄清再实现。
- 编码前必须确认工作区状态，避免覆盖用户已有修改。
- 修改前必须确认 `05-safety-gates.md` 要求的最小修改边界、预期影响和验证方式；每项拟议变更先执行必要性判断。
- 需要执行 C2/C3 命令时，必须先获得用户明确确认。

## 2. 简洁优先

- 用最少代码解决问题，不做推测性实现。
- 不添加未被请求的功能、配置、灵活性。
- 不为低概率场景写过度错误处理。
- 能用更少代码清晰解决就不引入额外结构；可读性优先于机械压缩行数。

## 3. 精准修改

- 只触碰必须修改的地方。
- 不顺手重构无问题模块，不改无关注释和格式。
- 匹配现有代码风格。
- 若发现无关死代码，仅提及，不擅自删除。
- 不执行 `05-safety-gates.md` 中列出的破坏性操作，除非用户明确授权。
- 不用批量重写、批量格式化或自动生成内容掩盖小范围逻辑变更。

当本次修改产生孤儿代码时：
- 清理本次变更导致不再使用的导入/变量/函数。
- 不清理历史遗留死代码（除非明确要求）。

检验标准：每一行变更都可追溯到当前需求。

- 实际修改不得超出已声明的最小修改边界；发现需要触及未声明范围或执行未声明的删除、覆盖、整体替换时，必须在写入前按 `05-safety-gates.md` 暂停并取得用户明确确认。
- 不得先扩大修改范围，再通过 Summary、diff 说明或事后确认补办授权。

## 4. 生成代码格式硬约束

本节同时保留工作流原有的通用编码规范和 clib 项目专属规范。生成或修改
clib C 代码时，先遵守 4.4 的通用规则；发生冲突时，以 4.1 至 4.3 的
clib 项目规则为准。未被项目规则覆盖的通用规则继续生效。

格式冲突按以下优先级处理：

1. 用户当前明确要求。
2. `AGENTS.project.md` 明确项目规则。
3. 本文件 4.1 至 4.3 的 clib 专属规则。
4. 既有公共契约、第三方、框架或工具链固定名称。
5. 本文件 4.4 的通用语言规则。
6. 相邻既有风格。

### 4.1 clib：语言与 ABI

- 实现只使用 ISO C99；不得依赖 C11、GNU C 扩展或 C++ 实现代码。
- 公共头文件必须能被 C99 编译器和 C++11 及以上编译器直接包含。
- 公共 ABI 保持 C ABI，不提供 C++ 重载、命名空间、模板或包装类。
- 公共头文件使用 `<stdbool.h>` 中的 `bool`、`true` 和 `false`；不得定义
  `CBool`、`C_TRUE`、`C_FALSE` 等重复基础类型或常量。
- 只有真假语义的函数返回 `bool`；可能失败的操作使用 `int`，成功返回
  `0`、失败返回 `-1` 并按公共契约设置 `errno`。
- 表示对象大小、数量和索引时使用 `size_t`；位宽本身属于接口契约时使用
  `<stdint.h>` 的定宽整数类型。
- 公共对象默认使用不透明声明，例如
  `typedef struct _CArray CArray;`；不得在公共头文件暴露对象布局、平台句柄
  或内部原子类型。
- 每个公共函数声明使用 `C_API`，并放在 `C_BEGIN_EXTERN_C` 和
  `C_END_EXTERN_C` 之间；不得在各头文件重复手写 `#ifdef __cplusplus`
  与 `extern "C"`。
- 动态库默认隐藏所有符号，只允许使用 `C_API` 声明的公共 `c_` 函数导出；
  禁止导出可写全局变量。
- 静态库目标定义并向调用方传递 `CLIB_STATIC`；动态库构建目标私有定义
  `CLIB_BUILD_SHARED`。

### 4.2 clib：命名

- 所有导出函数统一使用 `c_` 前缀和小写下划线命名，例如
  `c_array_append ()`、`c_free ()`。
- 公共类型使用 `C` 前缀和大驼峰命名，例如 `CArray`、`CString`、
  `CDestroyNotify`。
- 公共宏、枚举值和编译期开关使用 `C_` 前缀和全大写下划线命名。
- C/C++ 变量统一使用首字母小写的驼峰命名。参数和局部变量不加前缀，
  例如 `versionText`；全局变量使用 `g` 前缀，例如 `gVersionText`；
  文件作用域静态变量使用 `gs` 前缀，例如 `gsVersionText`。
- C/C++ 类型统一使用首字母大写的驼峰命名。C 函数和非成员 C++ 函数
  使用小写单词加下划线命名；C++ 成员函数使用首字母小写的驼峰命名。
- C 结构体使用 `typedef struct _StructType StructType;` 前置声明，再使用
  `struct _StructType { ... };` 定义。下划线后紧跟大写字母属于 ISO C
  实现保留标识符；该形式是用户明确指定的项目例外，不得描述为不存在
  保留标识符风险。
- 新建文件名尽量只使用小写字母，并用中划线分隔单词；不添加 `c` 或
  `c_` 前缀，例如 `array.c`、`hash-table.h`。
- 工具链规定的固定文件名（如 `CMakeLists.txt`、`CMakePresets.json`、
  `.clang-format`）以及第三方或平台约定的文件名不受此规则限制。
- 创建和释放单一所有者对象使用 `new/free`；共享引用使用 `ref/unref`；
  所有权转移使用 `take/steal`。不得机械改写为 `create/destroy`。
- 普通 getter 返回借用数据时不添加 `_borrow`；只有长期借用外部存储的
  接口使用 `borrow`，静态存储使用 `static`。

### 4.3 clib：头文件与排版

- 头文件与对应源码一起放在 `src/` 下，并按模块使用内部目录组织，例如
  `src/core/memory.h` 和 `src/core/memory.c`；根目录保留 `cmake/`、
  `tests/` 和 `examples/`。
- 构建生成的公共头文件是例外；生成规则必须有唯一事实源，输出到
  `build/include/clib/`，不得在源码树保留需要人工同步的副本。
- 安装时使用显式公共头文件列表重新组织目录；不得通过 `*.h` 通配安装，
  以免把内部头文件公开。
- 公共模块头文件安装在 `include/clib/`，使用方式为 `<clib/array.h>`；
  `src/clib.h` 安装为 `include/clib/clib.h`，总入口使用
  `<clib/clib.h>`。
- 禁止使用 `#pragma once`。include guard 从安装路径生成且不带尾随下划线，
  例如 `CLIB_ARRAY_H`、`CLIB_HASH_TABLE_H` 和 `CLIB_CLIB_H`。
- 公共模块头文件按需包含 `<clib/macro.h>`，使用
  `C_BEGIN_EXTERN_C`、`C_END_EXTERN_C` 和 `C_API` 保持声明整洁。
- include 顺序固定为：本文件对应头文件、项目内头文件、系统头文件；
  未来确需第三方依赖时放在项目内头文件与系统头文件之间。
- 使用 4 空格缩进，不使用 tab；单行建议不超过 120 列。
- 指针和引用声明写成 `Type* name`、`Type& name`；同一行只声明一个变量。
- 连续声明尽可能按标识符对齐；函数声明、定义和调用中的函数名与左括号
  之间必须保留一个空格，统一写成 `name (`。函数式宏定义必须保持
  `MACRO(args)`，避免改变预处理器语义。
- 函数定义的返回值和函数名放在同一行，函数体左花括号另起一行。
- 条件、循环等代码块必须显式使用花括号，块左花括号放在起始语句行尾。
- 公共函数声明必须提供 Doxygen 注释，按需包含 `@brief`、`@param`、
  `@return` 和 `@note`。
- 公共功能优先使用真实函数；宏仅用于声明控制、常量和无副作用的编译期
  操作。

示例：

```c
#ifndef CLIB_ARRAY_H
#define CLIB_ARRAY_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CArray CArray;

/**
 * @brief 创建数组。
 * @param elementSize: 每个元素的字节数。
 * @return 成功时返回新数组；失败时返回 NULL。
 */
C_API CArray* c_array_new (size_t elementSize);

C_END_EXTERN_C

#endif
```

### 4.4 通用编码规范

生成或修改代码时，必须遵守以下命名与排版规则；与项目既有风格冲突时，
按本节开头定义的优先级处理。

- 本节只约束新增代码和当前需求必须修改的代码；不得为了同步规范批量重命名、重排或格式化历史代码。
- 本节命名和排版硬约束默认强制用于 C/C++。
- Rust、Go、Python 代码优先遵守语言官方格式工具和社区命名习惯；不要把 C/C++ 的函数名、文件名、变量名前缀规则强行套用到这些语言。
- 不要为了满足格式规则重命名公共 API、ABI、序列化字段、配置字段、数据库字段、协议字段、第三方接口或框架约定入口；遇到冲突时先说明冲突。
- C/C++ 默认使用 4 空格缩进，不使用 tab；单行建议不超过 120 列，项目已有更严格限制时按项目限制执行。
- C/C++ 局部变量和函数签名中的形参变量统一使用首字母小写的驼峰命名，例如 `itemCount`、`configPath`。
- C/C++ 类型统一使用首字母大写的驼峰命名。
- C 自定义结构体必须先使用 `typedef struct _StructType StructType;`
  声明，再使用 `struct _StructType { ... };` 定义。该前导下划线形式是
  用户明确指定的项目例外，具有 ISO C 保留标识符风险。
- C++ 类名必须使用首字母大写的驼峰命名，例如 `TaskRunner`。
- C/C++ 全局变量必须使用首字母小写的驼峰命名，并以 `g` 开头，例如
  `gVersionText`。
- C/C++ 文件作用域静态变量必须使用首字母小写的驼峰命名，并以 `gs`
  开头，例如 `gsVersionText`；C++ 静态成员变量也使用 `gs` 前缀。
- C/C++ 函数名必须使用下划线分割单词，例如 `load_config`、`create_task_runner`。
- C++ 类成员方法必须使用首字母小写的驼峰命名，例如 `setX ()`、
  `getY ()`。
- C++ 类非静态成员变量必须使用首字母小写的驼峰命名，并以 `m` 开头，例如 `mParam`、`mTaskCount`。
- C/C++ 宏名和枚举值必须使用全大写下划线命名，例如 `MAX_TASK_COUNT`、`TASK_STATE_RUNNING`。
- C/C++ `const` 对象均按所在作用域的变量规则命名；参数和局部对象不加
  前缀，全局对象使用 `g`，文件作用域静态对象使用 `gs`。宏常量和枚举值
  继续使用全大写下划线命名。
- C/C++ 枚举类型名必须使用首字母大写的驼峰命名，例如 `TaskState`。
- C/C++ 指针和引用声明统一写作 `Type* name`、`Type& name`；不得在同一行
  声明多个变量。
- C/C++ 函数声明、定义和调用中，函数名与左括号之间保留一个空格，写作
  `name (`；函数式宏定义保持 `MACRO(args)`。
- 新建 C/C++ 文件名尽量只使用小写字母，并用中划线分隔单词，例如
  `task-runner.cpp`、`config-loader.h`；工具链固定文件名、第三方文件名和
  平台约定文件名不受此规则限制。
- Rust 文件名、模块名、函数名和变量名使用 `snake_case`，类型和 trait 使用 `UpperCamelCase`，常量使用 `UPPER_SNAKE_CASE`，格式化交给 `rustfmt`。
- Go 文件名使用小写或 `snake_case`，包名小写，导出标识符使用 `UpperCamelCase`，非导出标识符使用 `lowerCamelCase`，格式化交给 `gofmt`。
- Python 文件名、函数名和变量名使用 `snake_case`，类名使用 `UpperCamelCase`，常量使用 `UPPER_SNAKE_CASE`，格式遵循 Black/Ruff 风格。
- 新建 C/C++ 头文件禁止 `#pragma once`，必须使用不带尾随下划线的
  include guard；宏名从项目和相对路径生成，例如
  `PROJECT_MODULE_FILE_H`。
- C++ 头文件禁止写 `using namespace ...`。
- C/C++ include 顺序固定为：本文件对应头文件、项目内头文件、第三方头文件、系统头文件。
- C/C++ 函数定义时，返回值和函数名必须放在同一行；函数体左花括号另起一行。
- 条件、循环等代码块必须显式使用花括号；块左花括号放在块起始语句的行尾。
- C 单一所有者对象使用 `new/free`，共享引用使用 `ref/unref`，所有权转移
  使用 `take/steal`，调用方提供存储的原地初始化和释放使用
  `init/deinit`；不得机械重命名既有函数或公共接口。
- C++ 创建/销毁成对函数使用 `xxx_create` / `xxx_destroy`，初始化/释放
  成对函数使用 `xxx_init` / `xxx_deinit`。

示例：

```c
#ifndef WORKFLOW_TASK_CONFIG_H
#define WORKFLOW_TASK_CONFIG_H

typedef struct _TaskConfig TaskConfig;

enum TaskState
{
    TASK_STATE_IDLE,
    TASK_STATE_RUNNING
};

struct _TaskConfig
{
    int itemCount;
};

static const int gsMaxTaskCount = 16;

int load_config (const char* configPath)
{
    if (configPath == NULL) {
        return -1;
    }
    else if (configPath[0] != '/') {
        return -1;
    }

    return 0;
}

#endif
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

## 5. 目标驱动执行

- 将任务转成可验证目标，循环直到通过。
- 示例：
  - 添加验证 -> 先写失败用例，再让其通过。
  - 修复 bug -> 先复现 bug，再修复并通过验证。
  - 重构 -> 确保重构前后行为一致并验证通过。

## 6. Bug 修复强制流程

- 先记录现象：输入、环境、实际结果、预期结果。
- 按 `05-safety-gates.md` 先索取复现环境/材料/日志；无环境或不能复现时说明原因，并给出详细复现或替代验证。
- 修复前必须标注 bug 证据等级：E0 / E1 / E2 / E3。
- 修复前必须定位根因，至少说明错误路径、触发条件和影响范围。
- 优先把复现或回归用例放入项目既有测试框架和目录，不得为了满足流程新建根目录 `tests/`。E3 必须保留或新增可自动执行的复现/回归用例；E2 在项目具备可覆盖根因的自动化设施时必须新增回归用例；E1 按 `05-safety-gates.md` 的低风险限制执行相关验证并记录残余风险。无法自动化时，记录可复现的替代过程。
- E0 不得进入 Code 阶段修改核心逻辑；E1 修改必须保持最小范围，核心修复仅限低风险、可逆、防御性改动，并记录假设和残余风险。
- 根因明确后，必须正面修复对应错误路径、触发条件或状态不一致点；禁止掩盖症状，临时止血需用户确认。
- 修改必须是最小补丁，避免顺手重构。
- E2/E3 必须增加或执行覆盖根因和原问题的回归验证；E1 必须执行与修复假设相关的验证，并记录证据链和残余风险。
- 如果根因超出当前需求范围，必须回退到 Routing/Plan 并重新分级。

## 7. 系统/底层代码约束

路由结论命中底层、并发、内存、公共契约或构建发布相关风险标签时，除 `05-safety-gates.md` 的门禁外，还必须执行以下代码审查约束：

- 内核版本条件编译必须按“由低到高”书写：
  - 首选 `#if LINUX_VERSION_CODE <= KERNEL_VERSION(x, y, z)` 分支放旧版本实现；
  - `#else` 放新版本实现；
  - 禁止使用“高到低”写法（例如 `#if LINUX_VERSION_CODE >= ...` 再 `#else` 旧版本）。
- 必须检查错误路径、资源释放、所有权转移和生命周期。
- 必须检查缓冲区边界、整数溢出、空指针、UAF、泄漏和未初始化数据。
- 必须检查锁顺序、竞态、死锁、原子语义和回调重入。
- 必须检查 ABI/API/协议/配置兼容性；兼容性改变必须在 Plan 中显式记录。
- 必须给出可落地验证；无法运行高强度验证时，必须说明残余风险。

## 8. 验证约束

- Code 阶段必须加载 `.dj-agent/guide/60-validation.md`。
- 优先运行项目已有的测试、lint、build、typecheck 命令。
- 如果没有自动化验证，必须记录可复现实测步骤。
- 如果验证因环境缺失无法执行，说明阻塞原因和已完成的替代检查。

## 9. 完成标志

- 有本地持久上下文（模块文档或独立任务文档）时，执行计划状态、验证结果和 Summary/轻量总结已按实际结果更新；无持久文档时，最终回复说明结果与验证。
- 文档进度和 `docs/dev/README.md` 索引按需更新完成后，若用户明确要求提交或 `AGENTS.project.md` 明确声明本项目默认自动提交，再按 `.dj-agent/commit-message-template.md` 提交本次相关变更；提交范围和门禁要求遵守 `05-safety-gates.md`。
- 代码实现符合当前目标；有 Plan 时符合 Plan。
- 验证通过（自动化测试或可复现实测步骤）。
- 已逐项审阅 diff，每处变更均通过必要性判断；没有未声明范围、意外删除/覆盖/替换或无关格式化、改名、清理。
- 无本次引入的明显复杂度与风格偏差。
- 当前级别和阶段要求风险审视时，核心检查与命中风险包已通过；L3/L4 Code 阶段必须执行。
