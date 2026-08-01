# clib

clib 是一个使用 ISO C99 实现、面向 C ABI 的基础库。当前版本同时构建
静态库和动态库，并提供版本查询、libc 兼容内存、checked arithmetic、
Quark、双层错误模型、不可变共享字节、引用数据、字符串视图、动态字符串、
字符串数组、字符串池、安全格式化及 locale 无关数值转换。
此外已提供固定元素数组、指针数组、字节数组、单链表、双链表和双端队列。

## 构建与测试

```bash
cmake -S . -B build/dev -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
```

同一次配置会生成 `clib_static` 和 `clib_shared`。项目内及安装后的 CMake
调用方分别使用 `clib::static`、`clib::shared`，不提供隐式默认目标。

顶层构建默认编译 `examples/`。作为其他 CMake 项目的子目录使用时，示例
默认关闭；可以通过 `-DCLIB_BUILD_EXAMPLES=ON` 显式启用。

## 安装

```bash
cmake --install build/dev --prefix build/install
```

安装后，CMake 消费者可以显式选择动态库或静态库：

```cmake
find_package(clib CONFIG REQUIRED)
target_link_libraries(app PRIVATE clib::shared)
# 或：target_link_libraries(app PRIVATE clib::static)
```

## C API

使用总入口包含当前版本的全部公共头：

```c
#include <clib/clib.h>

#include <stdlib.h>

int main (void)
{
    void* data = c_malloc (16);

    if (data == NULL) {
        return 1;
    }
    free (data);
    return 0;
}
```

`c_malloc`、`c_calloc`、`c_realloc` 和 `c_free` 直接使用当前 C Runtime，
因此可以与同一 Runtime 的 `malloc`、`calloc`、`realloc` 和 `free`
交叉配对。Windows 上进行交叉释放时，库和调用方必须使用同一个动态 CRT；
clib 的 MSVC 构建默认使用动态 CRT。

需要同时返回稳定的机器错误和可选详情时，函数应返回 `0/-1`，失败时设置
`errno`，并通过可空的 `CError**` 返回错误链。完整调用方式见
[`examples/error.c`](examples/error.c)；调用方读取详情后使用
`c_error_clear()` 释放。

引用数据示例：

- [`examples/bytes.c`](examples/bytes.c)：创建和切分不可变 `CBytes`，再把
  一个引用事务式转换为调用方拥有的 libc 缓冲区。
- [`examples/ref-string.c`](examples/ref-string.c)：按包含内嵌 NUL 的完整
  字节串执行线程安全 intern。
- [`examples/string-builder.c`](examples/string-builder.c)：组合动态字符串、
  拥有型字符串数组和安全格式化接口。
- [`examples/containers.c`](examples/containers.c)：展示数组以及从拥有型链表
  向拥有型队列转移元素所有权。
- [`examples/hash-table.c`](examples/hash-table.c)：展示拥有型字符串键值、
  字符串哈希以及借用表的迭代器。
- [`examples/tree.c`](examples/tree.c)：展示拥有型有序映射，以及从下界开始的
  升序范围遍历。
- [`examples/sequence.c`](examples/sequence.c)：展示拥有型位置序列、稳定排序和
  跨序列区间移动。
- [`examples/node.c`](examples/node.c)：展示拥有型多叉节点树和先序遍历。
- [`examples/dataset.c`](examples/dataset.c)：展示以 `CQuark` 为键的位置关联数据和显式清理。
- [`examples/hook.c`](examples/hook.c)：展示普通 Hook 回调、引用生命周期和列表清理。

`c_sort()` 和 `c_binary_search()` 为连续数组提供通用就地排序与二分搜索，使用现有
`CCompareFunc`；搜索要求输入已经按同一比较器排序。

`c_base64_encode()` 和 `c_base64_decode()` 提供标准 Base64 编解码，使用显式长度、调用方
缓冲区和 `required` 查询模式；解码严格接受规范填充且不接受空白。

`c_checksum_sha256()` 计算标准 SHA-256 单次摘要，输出固定 32 字节，不分配内存；当前
切片不包含流式上下文、HMAC 或其他摘要算法。

`c_checksum_hmac_sha256()` 基于 SHA-256 计算一次性 HMAC，支持任意长度密钥和输入，输出
同样为固定 32 字节；函数不分配内存。

`CRandom` 提供带显式 seed 的可复现伪随机序列和无偏整数区间采样；它不具备密码学安全性，
不应被用于密钥、令牌或安全 nonce。

`CUuid` 提供规范 UUID 文本解析、格式化和基于调用方 `CRandom` 的 UUID v4 生成；生成结果的
安全性取决于调用方提供的随机源。

`c_utf8_validate()`、`c_utf8_validate_with_error()`、`c_utf8_decode()`、`c_utf8_encode()`、
`c_utf8_count()`、`c_utf8_next()`、`c_utf8_previous()`、`c_utf8_grapheme_next()`、`c_utf8_word_next()` 和 `c_utf8_sentence_next()` 提供无分配的
UTF-8 校验、错误定位、编解码、码点计数、双向码点迭代、Extended Grapheme Cluster、Word Boundary 和 Sentence Boundary 边界迭代，
拒绝过长编码、代理项、超出 Unicode 范围和截断序列。

`c_unicode_is_scalar()`、`c_unicode_is_noncharacter()`、`c_unicode_is_whitespace()`、
`c_unicode_is_pattern_whitespace()`、`c_unicode_is_bidi_control()`、`c_unicode_is_deprecated()`、
`c_unicode_is_logical_order_exception()`、
`c_unicode_is_prepended_concatenation_mark()`、
`c_unicode_is_hex_digit()`、
`c_unicode_is_regional_indicator()`、
`c_unicode_is_unified_ideograph()`、
`c_unicode_is_radical()`、
`c_unicode_is_ideographic()`、
`c_unicode_is_dash()`、
`c_unicode_is_ascii_hex_digit()`、
`c_unicode_is_hyphen()`、
`c_unicode_is_quotation_mark()`、
`c_unicode_is_modifier_combining_mark()`、
`c_unicode_is_other_id_start()`、
`c_unicode_is_other_id_continue()`、
`c_unicode_is_other_default_ignorable()`、
`c_unicode_is_ids_binary_operator()`、
`c_unicode_is_ids_trinary_operator()`、
`c_unicode_is_ids_unary_operator()`、
`c_unicode_is_other_uppercase()`、
`c_unicode_is_other_lowercase()`、
`c_unicode_is_soft_dotted()`、
`c_unicode_is_id_compat_math_start()`、
`c_unicode_is_id_compat_math_continue()`、
`c_unicode_is_extender()`、
`c_unicode_is_other_grapheme_extend()`、
`c_unicode_is_sentence_terminal()`、
`c_unicode_is_extended_pictographic()`、
`c_unicode_category()`、
`c_unicode_to_uppercase()`、`c_unicode_to_lowercase()`、`c_unicode_to_titlecase()`、
`c_unicode_is_pattern_syntax()`、
`c_unicode_is_terminal_punctuation()`、
`c_unicode_is_other_math()`、
`c_unicode_is_other_alphabetic()`、
`c_unicode_is_diacritic()`、
`c_unicode_combining_class()`、
`c_unicode_decompose()`、
`c_unicode_compose()`、
`c_unicode_normalize()`、
`c_unicode_line_break_class()`、
`c_unicode_east_asian_width()`、
`c_unicode_bidi_class()`、
`c_unicode_script()`、`c_unicode_grapheme_break_class()`、
`c_unicode_is_control()`、`c_unicode_is_format()`、`c_unicode_is_private_use()`、
`c_unicode_get_digit_value()`、`c_unicode_is_line_break()`、`c_unicode_is_variation_selector()`、
`c_unicode_is_join_control()` 和 `c_unicode_is_default_ignorable()` 提供 Unicode 17.0.0 基础属性判断及 Nd 数字值查询。
`c_unicode_category()`、简单大小写映射、规范化、Line_Break、East_Asian_Width、Bidi_Class
和 Scripts、Grapheme_Cluster_Break、Extended_Pictographic、Word_Break、Sentence_Break 查询也固定使用 Unicode 17.0.0 数据；`c_unicode_indic_conjunct_break_class()` 同样查询 Unicode 17.0.0 Indic_Conjunct_Break 类别，并已用于字素簇 GB9c 连字边界判断；`c_charset_convert()` 提供 ASCII、ISO-8859-1、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1252 和 Windows-1251 内置编码之间的转换。

`CHashTable` 通过调用方提供的哈希、相等和可选析构回调管理键值。插入成功
后表接管键值；`remove` 会析构，`steal` 会把所有权交还调用方。迭代器借用
表，迭代期间不能从外部对表做结构性修改；需要删除或转移当前条目时，应使用
迭代器自身的 `remove` 或 `steal`。

`CDataSet` 以稳定位置和 `CQuark` 关联借用数据。替换、移除和显式销毁会在锁外执行
析构回调；关联表不注册进程退出清理，调用方应在位置生命周期结束前显式调用
`c_dataset_destroy()`。

`CHookList` 提供不透明 Hook 回调链，支持显式引用、调用中延迟销毁、嵌套调用控制和
检查回调自动摘除。HookList 不提供线程安全，调用方需要自行同步跨线程访问。

`CTree` 使用调用方比较器维护 AVL 有序映射，成功插入后接管键值；`remove`
会析构，`steal` 会转移所有权。`CTreeIterator` 借用树，支持首尾、双向移动、
精确查找及上下界定位。树被外部修改后迭代器失效；需要修改当前项时，应使用
迭代器自身的 `remove`、`steal` 或 `replace`。

`CSequence` 使用隐式 AVL 树提供对数级位置访问、插入、删除和区间移动；序列
及其迭代器均为拥有型元素容器，外部修改会使迭代器失效。排序保持相等元素的
稳定顺序，跨序列移动要求两个序列使用相同的析构回调。

`CNode` 使用不透明节点句柄表示拥有型多叉树，节点支持摘链、按位置插入、
深度/子节点查询、四种遍历和深复制。摘链不会销毁节点及其数据；销毁节点时
按节点保存的析构回调递归释放子树。

字符串 API 的正文长度均以字节计；`CStringView` 和 `CString` 可以包含
嵌入 NUL。`CString` 始终额外维护结尾 NUL。返回拥有型 `char*` 的接口使用
libc 兼容分配，可以用 `c_free()` 或同一 Runtime 的 `free()` 释放。
`c_ascii_*` 数值转换固定使用 C locale，不依赖进程当前的小数点格式。

## 开发检查

项目提供 CMake presets；`dev` 和 `asan` 使用 Ninja：

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev

cmake --preset asan
cmake --build --preset asan
ctest --preset asan

cmake --preset tsan
cmake --build --preset tsan
ctest --preset tsan -R quark_thread
```

`asan` 在 GCC/Clang 系列编译器上同时启用 AddressSanitizer 和
UndefinedBehaviorSanitizer，并在测试时启用泄漏检测。MSVC 应单独配置
`CLIB_ENABLE_ASAN=ON` 和 `CLIB_ENABLE_UBSAN=OFF`。

`tsan` 在支持 ThreadSanitizer 的 GCC/Clang 工具链上检测并发数据竞争；
它与 ASan 不能在同一次配置中启用。

安装 Valgrind 后可以运行直接内存测试和示例的 MemCheck：

```bash
cmake --build build/dev --target memcheck
```

Valgrind 缺失不会影响普通配置、构建或测试；显式运行 `memcheck` 时会报告
需要安装该工具。

静态分析和只读格式检查入口为：

```bash
cmake --build build/dev --target clang-tidy-check
cmake --build build/dev --target cppcheck-check
cmake --build build/dev --target analyze
cmake --build build/dev --target format-check
```

缺失的分析工具不会阻止普通配置和构建；显式运行对应目标时会报告需要安装
的工具。

## 平台验证命令

Windows/MSVC x64：

```powershell
cmake -S . -B build\msvc -A x64 -DBUILD_TESTING=ON
cmake --build build\msvc --config Debug
ctest --test-dir build\msvc -C Debug --output-on-failure
```

macOS：

```bash
cmake -S . -B build/macos -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/macos
ctest --test-dir build/macos --output-on-failure
```

Android NDK `arm64-v8a`：

```bash
cmake -S . -B build/android-arm64 \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DBUILD_TESTING=OFF \
    -DCLIB_BUILD_EXAMPLES=OFF
cmake --build build/android-arm64
```

当前提交已在 Linux x86_64 上完成构建、测试、安装消费、sanitizer、静态
分析和格式验证。Windows、macOS 和 Android 命令需要在对应工具链环境中
执行后，才能声明这些平台经过正式验证。
