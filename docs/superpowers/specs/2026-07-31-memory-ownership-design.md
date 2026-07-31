# clib 内存与所有权契约设计

日期：2026-07-31

状态：设计已确认，等待规格复核

## 1. 背景

clib 是使用 ISO C99 实现、同时提供静态库和动态库的跨平台基础库。
它对标 GLib 的功能范围，但不兼容 GLib 的 API 或 ABI。公共接口应保持
libc 风格，不因内存不足终止进程，也不引入全局可替换分配器。

本规格确定所有模块共同遵守的内存、错误和所有权规则，并限定首个实现
里程碑。字符串、字节和容器的完整 API 将分别设计，但必须遵循本规格。

## 2. 目标

- 保持 `malloc` 家族的行为和 C 开发者习惯。
- 允许系统分配函数和 clib 分配函数交叉释放。
- 让函数名称清楚表达复制、接管、借用和转移所有权。
- 让所有可恢复失败通过返回值和 `errno` 报告。
- 保证可失败的对象修改操作不会留下部分提交的状态。
- 避免将对象布局、原子类型或平台实现细节冻结进公共 ABI。
- 让公共头文件可以被 C99 和 C++11 及以上编译器直接包含。
- 建立测试、泄漏检查、静态扫描和示例的统一开发入口。

## 3. 非目标

首个实现里程碑不包含：

- 运行时全局分配器替换。
- 公共 `CAllocator` 接口或按对象分配器。
- fatal-on-OOM 分配函数或重复的 `try` 分配函数。
- `c_malloc_n`、`c_realloc_n` 等复合分配函数。
- `CArray`、`CString`、`CBytes`、`CHashTable` 的具体实现。
- Android、iOS、Web 或裸机平台的完整端口。
- C++ 包装类或独立的 C++ API。

## 4. 基础内存 API

公共头文件 `<clib/memory.h>` 导出：

```c
C_API void *c_malloc(size_t size);
C_API void *c_calloc(size_t count, size_t size);
C_API void *c_realloc(void *ptr, size_t size);
C_API void  c_free(void *ptr);
```

这四个函数直接调用当前平台的 `malloc`、`calloc`、`realloc` 和 `free`：

- 不特殊处理零长度分配。
- 不主动清除、保存或改写 `errno`。
- `c_realloc()` 完全继承系统 `realloc()` 的零长度行为。
- 非零长度的 `c_realloc()` 失败时，原指针仍然有效。
- `c_free(NULL)` 是空操作。
- 不记录日志，不触发断言，不终止进程。

在受支持的托管平台上，下列用法都必须有效：

```c
void *a = c_malloc(64);
free(a);

void *b = malloc(64);
c_free(b);
```

交叉释放要求分配方和释放方使用同一个 C Runtime。MSVC 动态库正式支持
动态 CRT。clib 不承诺两个独立静态 CRT 实例之间可以交叉释放。

## 5. 统一失败模型

公共 API 使用以下返回约定：

| 返回类型 | 成功 | 失败 |
|---|---:|---:|
| 指针 | 有效指针 | `NULL` |
| `int` | `0` | `-1` |
| `bool` | `true` 或 `false` | 不用于报告错误 |

该表适用于把 `NULL` 定义为失败的普通指针返回 API。直接透传 libc 的
`c_malloc(0)`、`c_calloc(0, n)`、`c_calloc(n, 0)` 和
`c_realloc(ptr, 0)` 是明确例外：系统可能用 `NULL` 表示一次有效的零长度
结果，调用方不得仅凭返回值判断这类调用是否发生了内存不足。

可恢复失败通过 `errno` 分类：

- `ENOMEM`：内存不足。
- `EINVAL`：可检测的无效参数。
- `ERANGE`：索引或数值范围错误。
- `EOVERFLOW`：大小或数量计算溢出。

成功后 `errno` 的值未指定，调用方只能在函数报告失败后读取它。正式支持
的平台或端口必须提供上述错误码。

以下情况仍属于 C 契约之外的未定义行为，库无法可靠检测：

- 悬空指针或伪造对象指针。
- 重复释放。
- 传入并非由兼容分配器创建的指针。
- 并发修改同一个非线程安全对象。

所有 `c_xxx_free(NULL)` 形式的销毁函数都是空操作。要求有效对象的查询和
引用操作不会把 `NULL` 静默解释成正常结果。

## 6. 所有权词汇

所有模块统一使用以下名称：

| 形式 | 所有权语义 |
|---|---|
| `new` | 创建新对象；需要保存的输入数据默认复制 |
| `copy` | 创建独立深拷贝 |
| `take` | 成功时接管输入；失败时输入仍归调用者 |
| `borrow` | 长期借用外部数据，不接管或延长其生命周期 |
| `static` | 引用保证不会提前失效的静态数据 |
| `steal` | 把内部资源转交调用者，原对象变为空状态 |
| `ref` | 获得新的共享引用 |
| `unref` | 释放一个共享引用 |
| `free` | 销毁单一所有者对象 |

普通 getter 返回借用指针，不使用多余的 `_borrow` 后缀。借用指针只在所属
对象未被修改或销毁期间有效。任何可能扩容、删除或重排元素的操作都可能
使借用指针失效。

`_take` 和 `_steal` 都采用事务式所有权转移：

- 成功时才转移所有权。
- 失败时输入、输出参数和原对象保持不变。
- 输出参数只在成功时写入。

为避免空缓冲区的 `NULL` 与失败混淆，`_steal` 使用状态返回值和输出参数：

```c
int c_array_steal(CArray *array, void **data, size_t *length);
```

`_take` 接受的普通缓冲区必须由兼容的系统 `malloc` 家族分配。`_steal`
返回的普通缓冲区保证可由 `free` 或 `c_free` 释放。

每个公共函数的文档必须明确标注指针是否：

- 可空。
- 仅在调用期间借用。
- 被对象长期借用。
- 成功后被接管。
- 作为调用者拥有的资源返回。

## 7. 对象类别和析构

可演进对象使用不透明类型：

```c
typedef struct CArray CArray;
typedef struct CString CString;
typedef struct CBytes CBytes;
typedef struct CHashTable CHashTable;
```

对象分为两类：

- `CArray`、`CPtrArray`、`CString`、`CHashTable` 等可变对象具有单一
  所有者，使用 `new/free`。
- `CBytes` 等不可变共享对象使用 `ref/unref`。

通用析构回调为：

```c
typedef void (*CDestroyNotify)(void *data);
```

该签名允许直接传入 `free` 或 `c_free`。首版不增加析构回调的
`user_data` 参数。

析构语义：

- `CArray` 的析构函数接收元素存储地址。
- `CPtrArray` 和 `CHashTable` 的析构函数接收其中保存的指针值。
- 删除、替换或销毁拥有的元素时，析构函数恰好调用一次。
- `_steal` 取走的元素不调用析构函数。
- `NULL` 析构函数表示容器不负责销毁元素。
- 析构函数不可失败，且不得修改正在执行析构的同一容器。

## 8. 线程安全

- 不同可变对象实例可由不同线程同时使用。
- 同一个可变对象不保证线程安全，需要调用方同步。
- `CBytes` 的读取及 `ref/unref` 在启用线程的平台上保证线程安全。
- 公共 ABI 不暴露 C11 原子类型或编译器原子类型。
- 内部原子实现分别适配 GCC/Clang、MSVC、Web 和具体裸机端口。
- 未启用线程能力的端口不声明跨线程保证。

## 9. 修改操作和失败原子性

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
- 先检查参数、范围和整数溢出。
- 再准备所需内存。
- 最后一次性提交对象状态。
- 分配失败时不调用元素析构函数。

直接透传 libc 的 `c_realloc(ptr, 0)` 不受对象强失败保证约束，其行为完全
由系统 `realloc()` 决定。

析构旧元素的替换操作必须先确保新状态可以成功提交，再调用旧元素析构
函数。

不会失败的查询使用自然返回类型：

```c
size_t c_array_size(const CArray *array);
bool c_array_is_empty(const CArray *array);
const void *c_bytes_data(const CBytes *bytes);
```

字符串操作明确支持以自身内部字符串作为 append 或 insert 的输入。通用
数组的批量输入默认不得与数组内部存储重叠；需要重叠复制时使用以后单独
定义的范围操作。

## 10. 公共 ABI 和头文件

公共文件布局从以下结构开始：

```text
include/
  clib.h
  clib/
    macro.h
    memory.h
```

后续模块分别增加 `array.h`、`bytes.h`、`string.h` 等头文件。

`<clib/macro.h>` 提供：

```c
C_BEGIN_EXTERN_C
C_END_EXTERN_C
C_API
```

公共 ABI 规则：

- 每个模块头都能被 C99 或 C++11 及以上编译器单独包含。
- 每个导出函数使用 `C_API`。
- 静态库不应用 DLL import/export 属性。
- Windows 动态库区分构建和使用状态。
- GCC/Clang 使用默认可见性属性，不支持时安全退化为空。
- 默认隐藏非公共符号。
- 公共功能使用真实导出函数实现。
- 宏只用于声明控制、常量和无副作用的编译期操作。
- 不暴露平台句柄、对象布局、内部原子类型或内部容量字段。
- 公共参数只使用标准 C 类型、不透明 clib 类型和精确签名的函数指针。

## 11. 平台和能力边界

- 托管平台直接使用当前 C Runtime。
- 裸机端口如果提供 `malloc` 家族，clib 使用同一实现。
- 无堆配置关闭所有需要动态分配的组件，只保留不依赖堆的类型、宏和
  算法。
- 不使用全局函数指针替换分配器。
- 功能裁剪在构建期完成，不让已声明可用的函数在运行时返回“不支持”。
- 每个正式支持的平台都必须有持续集成验证。

首批正式支持目标为 Linux、Windows 和 macOS。Android、iOS 和 Web 在
加入对应工具链测试后升级为正式支持。裸机按照具体工具链、运行时和
capability 单独声明支持范围。

## 12. 测试

测试使用 CTest 和独立的小型测试程序，不引入第三方测试框架。

首个里程碑验证：

- `c_malloc` 分配后由 `free` 释放。
- `malloc` 分配后由 `c_free` 释放。
- `c_calloc` 正确清零。
- `c_realloc` 在非零尺寸扩展和收缩后保留已有内容。
- `c_free(NULL)` 安全。
- 零长度分配只验证结果可以按系统契约处理，不断言指针必须为空或非空。
- 每个公共头文件单独编译，不依赖包含顺序。
- `<clib.h>` 单独编译。
- C99 消费程序可以编译、链接和运行。
- C++11 及以上消费程序可以直接包含头文件并正确链接 C ABI。
- 静态库和动态库分别构建、安装，并由外部 CMake 工程通过
  `find_package()` 使用。
- 导出符号列表只包含公开的 `c_` 函数。

后续容器测试必须验证：

- 大小乘法溢出返回 `EOVERFLOW`。
- 参数和范围错误返回约定的 `errno`。
- 注入分配失败后对象状态完全不变。
- `_take` 失败时调用方仍拥有输入。
- `_steal` 成功后原对象为空，返回缓冲区可由 `free` 释放。
- 析构函数调用次数准确。
- `CBytes` 多线程 `ref/unref` 压力测试。

失败注入仅作为内部测试机制存在，不形成公共 allocator API。

## 13. 内存和未定义行为检查

开发和持续集成构建提供：

- GCC/Clang AddressSanitizer。
- UndefinedBehaviorSanitizer。
- LeakSanitizer。
- Linux Valgrind，通过 CTest MemCheck 运行。
- MSVC AddressSanitizer。
- Windows Debug CRT 分配快照检查（工具链支持时）。
- 在线程模块加入后的 ThreadSanitizer 任务。

Sanitizer 构建与普通发布构建分离，不改变发布 ABI。泄漏、越界、
释放后使用、重复释放或检测到的未定义行为都会导致对应 CI 任务失败。

## 14. 代码扫描和格式检查

项目提供下列开发检查：

- GCC/Clang 目标级别严格警告，并在 CI 中视为错误。
- MSVC `/W4 /WX`。
- clang-tidy 静态分析。
- cppcheck 独立扫描。
- clang-format 只读格式检查。

警告选项只应用于 clib 自身目标，不污染通过 `add_subdirectory()` 引入
clib 的调用方。扫描和格式工具是开发依赖；普通用户不需要安装它们即可
配置、编译或链接 clib。格式检查不得在 CI 中自动改写源码。

## 15. 示例

首个示例为：

```text
examples/
  memory.c
```

它展示：

- `c_malloc/c_calloc/c_realloc/c_free`。
- `c_malloc` 和 `free` 交叉释放。
- `malloc` 和 `c_free` 交叉释放。
- 正确检查分配失败。
- 不假设零长度分配的返回值。

后续每个模块增加一个独立的小例子，不建立单个庞大的综合示例。示例由
`CLIB_BUILD_EXAMPLES` 控制：clib 作为顶层项目开发时启用，被其他项目
通过 `add_subdirectory()` 引入时默认关闭。所有示例在 CI 中编译，可运行
的示例作为 CTest smoke test 执行。

## 16. 开发入口

项目对开发者提供概念上统一的入口：

```text
build
test
memcheck
analyze
format-check
examples
```

入口使用 CMake preset、CTest 或明确的构建目标实现，不依赖某一种 shell。
缺少可选分析工具时，普通配置和构建仍然成功；显式运行对应检查入口时应
给出清晰错误。

## 17. 首个实现里程碑

实现范围：

- C99 静态库和动态库。
- `<clib/macro.h>`、`<clib/memory.h>` 和 `<clib.h>`。
- `C_BEGIN_EXTERN_C`、`C_END_EXTERN_C` 和 `C_API`。
- `c_malloc`、`c_calloc`、`c_realloc` 和 `c_free`。
- 版本查询 API。
- 安装规则和 CMake package export。
- CTest 单元、头文件、C/C++ 消费和安装消费测试。
- 内存检查、代码扫描、格式检查和 `examples/memory.c`。

容器、字符串和字节对象将在后续规格中逐个实现，但不得偏离本规格确定的
内存、错误和所有权契约。
