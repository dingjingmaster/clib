# core 模块文档

> 文档元数据
> - 文档类型：module
> - 文件路径：docs/dev/modules/core.md
> - 文档版本：v1.0.0
> - 最后更新：2026-07-31
> - 维护范围：clib-core 的 C99 代码规范、公共 ABI、内存、错误、所有权、线程与验证契约

## 1. 模块边界

- 职责：基础类型、分配器、字符串、字节、容器、错误和日志。
- 当前里程碑：先实现公共声明宏、基础内存函数、版本查询、静态/动态库、
  安装消费测试、开发检查和简单示例。
- 非职责：平台服务、事件循环、文件与网络 I/O、对象系统、窗口输入和图形
  API；这些能力由上层模块提供。
- 相关代码路径（规划）：
  - `include/clib.h`
  - `include/clib/macro.h`
  - `include/clib/memory.h`
  - `src/core/`
  - `tests/`
  - `examples/memory.c`
- 相关长期文档：[clib 开发概览](../../overview-product-dev.md)。

首个实现里程碑不包含运行时全局分配器、公共 `CAllocator`、按对象分配器、
fatal-on-OOM API、`c_malloc_n`/`c_realloc_n`，也不包含字符串、字节和
容器的具体实现。

## 2. 当前行为

当前仓库尚处于接口与工程约束设计阶段。以下规则是后续实现必须遵守的
稳定契约。

### 2.1 语言、命名与头文件

- 全部实现只使用 ISO C99，并以纯 C 静态库或动态库提供。
- 公共头文件可由 C99 和 C++11 及以上编译器直接包含；C++ 调用仍使用
  C ABI，不提供独立 C++ API。
- 导出函数使用 `c_` 前缀和小写下划线命名；公共类型使用 `C` 前缀和
  大驼峰命名；公共宏、枚举值和构建开关使用 `C_` 前缀。
- 文件名使用小写下划线命名，不添加 `c` 或 `c_` 前缀，例如 `array.c`
  和 `hash_table.h`。
- 参数、局部变量、字段和内部静态函数使用小写下划线命名。
- 公共头文件使用标准 `<stdbool.h>` 的 `bool`、`true` 和 `false`，不定义
  `CBool`、`C_TRUE` 或 `C_FALSE`。
- 表示大小、数量和索引时使用 `size_t`；位宽属于接口契约时使用
  `<stdint.h>` 的定宽整数类型。
- 公共对象默认不透明：

```c
typedef struct CArray CArray;
typedef struct CString CString;
typedef struct CBytes CBytes;
typedef struct CHashTable CHashTable;
```

公共文件布局从以下结构开始：

```text
include/
  clib.h
  clib/
    macro.h
    memory.h
```

后续模块分别增加 `array.h`、`bytes.h`、`string.h` 等头文件。模块头可按
`<clib/array.h>` 单独包含，`<clib.h>` 是总入口。include guard 从安装路径
生成且不带尾随下划线，例如 `CLIB_ARRAY_H` 和 `CLIB_H`。

`<clib/macro.h>` 提供 `C_BEGIN_EXTERN_C`、`C_END_EXTERN_C` 和 `C_API`。
每个导出函数使用 `C_API` 并放在 extern C 宏之间，各模块头不得重复展开
`#ifdef __cplusplus`。

### 2.2 基础内存 API

`<clib/memory.h>` 导出：

```c
C_API void *c_malloc(size_t size);
C_API void *c_calloc(size_t count, size_t size);
C_API void *c_realloc(void *ptr, size_t size);
C_API void c_free(void *ptr);
```

四个函数直接调用当前平台的 `malloc`、`calloc`、`realloc` 和 `free`：

- 不特殊处理零长度分配。
- 不主动清除、保存或改写 `errno`。
- `c_realloc()` 完全继承系统 `realloc()` 的零长度行为。
- 非零长度的 `c_realloc()` 失败时原指针仍然有效。
- `c_free(NULL)` 是空操作。
- 不记录日志、不触发断言、不终止进程。

在受支持的托管平台上，`c_malloc()` 的结果可由 `free()` 释放，
`malloc()` 的结果也可由 `c_free()` 释放。交叉释放要求分配方和释放方使用
同一个 C Runtime。MSVC 动态库正式支持动态 CRT；不承诺两个独立静态 CRT
实例之间可以交叉释放。

### 2.3 返回值与错误

| 返回类型 | 成功 | 失败 |
|----------|------|------|
| 指针 | 有效指针 | `NULL` |
| `int` | `0` | `-1` |
| `bool` | `true` 或 `false` | 仅表达真假，不报告失败 |

零长度 `c_malloc()`、`c_calloc()` 和 `c_realloc()` 直接透传 libc，是指针
规则的例外：系统可以用 `NULL` 表示一次有效零长度结果。

可恢复失败通过 `errno` 分类：

- `ENOMEM`：内存不足。
- `EINVAL`：可检测的无效参数。
- `ERANGE`：索引或数值范围错误。
- `EOVERFLOW`：大小或数量计算溢出。

成功后的 `errno` 未指定，只能在函数报告失败后读取。正式支持的端口必须
提供这些错误码。悬空或伪造对象指针、重复释放、不兼容分配器指针及无同步
并发修改同一可变对象仍属于契约之外的未定义行为。

所有 `c_xxx_free(NULL)` 是空操作。要求有效对象的查询和引用操作不得把
`NULL` 静默解释为正常对象。

### 2.4 所有权词汇

| 形式 | 所有权语义 |
|------|------------|
| `new` | 创建新对象；需要保存的输入数据默认复制 |
| `copy` | 创建独立深拷贝 |
| `take` | 成功时接管输入；失败时输入仍归调用方 |
| `borrow` | 长期借用外部数据，不接管或延长其生命周期 |
| `static` | 引用保证不会提前失效的静态数据 |
| `steal` | 把内部资源转交调用方，原对象变为空状态 |
| `ref` | 获得新的共享引用 |
| `unref` | 释放一个共享引用 |
| `free` | 销毁单一所有者对象 |

普通 getter 返回借用指针，不添加 `_borrow` 后缀。借用指针只在所属对象
未被修改或销毁期间有效；扩容、删除和重排都可能使其失效。

`_take` 和 `_steal` 使用事务式所有权转移：

- 只有成功时才转移所有权。
- 失败时输入、输出参数和原对象保持不变。
- 输出参数只在成功时写入。

为区分空缓冲区的 `NULL` 与失败，`_steal` 返回状态并使用输出参数：

```c
int c_array_steal(CArray *array, void **data, size_t *length);
```

`_take` 接受的普通缓冲区必须由兼容的系统 `malloc` 家族分配；`_steal`
返回的普通缓冲区保证可由 `free()` 或 `c_free()` 释放。

每个公共函数文档必须明确指针是否可空、仅在调用期间借用、被对象长期
借用、成功后被接管，或作为调用者拥有的资源返回。

### 2.5 对象与析构

- `CArray`、`CPtrArray`、`CString`、`CHashTable` 等可变对象使用
  `new/free`，由单一所有者管理。
- `CBytes` 等不可变共享对象使用 `ref/unref`。

通用析构回调为：

```c
typedef void (*CDestroyNotify)(void *data);
```

该签名允许直接传入 `free` 或 `c_free`，首版不增加 `user_data` 参数。

- `CArray` 的析构函数接收元素存储地址。
- `CPtrArray` 和 `CHashTable` 的析构函数接收所保存的指针值。
- 删除、替换或销毁拥有的元素时，析构函数恰好调用一次。
- `_steal` 取走的元素不调用析构函数。
- `NULL` 析构函数表示容器不负责销毁元素。
- 析构函数不可失败，且不得修改正在执行析构的同一容器。

### 2.6 修改操作与失败原子性

所有可能分配内存或因参数失败的修改操作返回 `int`：

```c
int c_array_reserve(CArray *array, size_t capacity);
int c_array_append(CArray *array, const void *elements, size_t count);
int c_string_append(CString *string, const char *text);
```

这些操作提供强失败保证：

- 成功返回 `0`。
- 失败返回 `-1` 并设置 `errno`。
- 失败时对象内容、长度、容量和所有权不变。
- 先检查参数、范围和整数溢出，再准备所需内存，最后一次性提交状态。
- 分配失败时不调用元素析构函数。
- 替换操作先确保新状态可以提交，再调用旧元素析构函数。

直接透传 libc 的 `c_realloc(ptr, 0)` 不受对象强失败保证约束。

不会失败的查询使用自然返回类型：

```c
size_t c_array_size(const CArray *array);
bool c_array_is_empty(const CArray *array);
const void *c_bytes_data(const CBytes *bytes);
```

字符串操作支持将自身内部字符串作为 append 或 insert 的输入。通用数组的
批量输入默认不得与自身内部存储重叠；需要重叠复制时以后定义显式范围操作。

### 2.7 线程与平台能力

- 不同可变对象实例可由不同线程同时使用。
- 同一个可变对象不保证线程安全，需要调用方同步。
- `CBytes` 的读取和 `ref/unref` 在启用线程的平台上保证线程安全。
- 公共 ABI 不暴露 C11 或编译器原子类型；内部原子实现按 GCC/Clang、
  MSVC、Web 和具体裸机端口适配。
- 未启用线程能力的端口不声明跨线程保证。
- 托管平台直接使用当前 C Runtime。
- 裸机端口若提供 `malloc` 家族，clib 使用同一实现；无堆配置在构建期
  关闭需要动态分配的组件。
- 功能裁剪在构建期完成，不让已声明可用的函数在运行时返回“不支持”。
- 正式支持必须有对应持续集成验证。首批目标为 Linux、Windows 和 macOS；
  Android、iOS、Web 及裸机按端口验证后升级支持状态。

### 2.8 公共 ABI

- 静态库不应用 DLL import/export 属性。
- Windows 动态库区分构建和使用状态。
- GCC/Clang 使用默认可见性属性，不支持时安全退化为空。
- 默认隐藏非公共符号。
- 公共功能使用真实导出函数；宏只用于声明控制、常量和无副作用的编译期
  操作。
- 公共参数只使用标准 C 类型、不透明 clib 类型和精确签名的函数指针。
- 不暴露平台句柄、对象布局、内部容量或内部原子类型。

## 3. 关键约束

- 安全边界：所有权转移、析构调用和可失败修改必须遵守强失败保证；所有
  长度和容量计算在分配前检查溢出。
- 兼容性要求：系统分配函数与 clib 包装只在同一 C Runtime 中承诺交叉
  释放；公共 ABI 只由不透明类型和明确的 C99 签名组成。
- 性能/稳定性要求：基础分配函数保持 libc 直通，不增加日志、锁、全局
  allocator 跳转或 fatal 行为。
- 禁止触碰范围：首版不得引入可替换全局 allocator、公共 allocator 对象、
  C++ 包装层或把 C11 原子类型放进 ABI。

## 4. 验证方式

当前尚无可执行工程。实现阶段必须把以下场景接入 CTest 或独立消费工程：

| 场景 | 验证命令/步骤 | 备注 |
|------|---------------|------|
| 分配器兼容 | `c_malloc`/`free`、`malloc`/`c_free` 交叉释放；检查 calloc 清零、realloc 保留内容、`c_free(NULL)` | 零长度结果不假设必须为 NULL 或非 NULL |
| 头文件与 ABI | 每个公共头及 `<clib.h>` 分别由 C99、C++11+ 消费程序编译链接 | C++ 仍链接 C ABI |
| 构建消费 | 静态库、动态库分别安装，再由外部工程 `find_package()` | 检查导出符号只有公共 `c_` 函数 |
| 失败原子性 | 注入溢出、无效参数和分配失败 | 对象及输出参数保持不变 |
| 所有权 | 验证 take 失败、steal 成功、析构次数及返回缓冲区释放 | 失败注入仅为内部测试能力 |
| 内存安全 | ASan、UBSan、LSan、Linux Valgrind；MSVC ASan | 检测结果导致对应 CI 失败 |
| 并发 | `CBytes` 多线程 ref/unref 压力测试；后续 TSan | 仅在线程 capability 启用时 |
| 静态扫描 | GCC/Clang 警告即错误、MSVC `/W4 /WX`、clang-tidy、cppcheck | 警告选项只作用于 clib 目标 |
| 格式 | clang-format 只读检查 | CI 不自动改写源码 |
| 示例 | 编译并运行 `examples/memory.c` smoke test | 由 `CLIB_BUILD_EXAMPLES` 控制 |

`CLIB_BUILD_EXAMPLES` 在 clib 作为顶层项目时默认启用，作为子项目时默认
关闭。开发工具是可选依赖：缺少工具不影响普通用户配置和构建，显式运行
相应检查时才报告清晰错误。

## 5. 故障模式与修复记录

| 日期 | 类型 | 现象/需求 | 处理结果 | 验证 |
|------|------|-----------|----------|------|
| 2026-07-31 | task | 将已确认的规范纳入当前工作流并迁移旧设计文档 | 建立长期开发事实、core 模块文档与索引；旧独立规格不再作为事实源 | 文档结构、引用、占位符和 Git 范围检查 |

## 6. 变更记录

| 日期 | 关联提交/文档 | 变更 | 影响 |
|------|---------------|------|------|
| 2026-07-31 | [开发概览](../../overview-product-dev.md) | 固化 C99 命名、内存、错误、所有权、ABI、平台和验证契约 | 后续 core 及上层模块实现必须遵守 |
