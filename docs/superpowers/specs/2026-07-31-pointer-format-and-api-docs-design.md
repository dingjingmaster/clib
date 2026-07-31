# 指针格式与公共 API 注释设计

## 目标

统一 clib 的 C/C++ 指针排版和公开接口文档：

- 指针星号紧邻类型，例如 `void* ptr`。
- 连续声明尽可能按标识符对齐，函数名与左括号之间保留一个空格。
- 所有公开 API 使用 Doxygen 风格的块注释说明用途、参数、返回值和必要的注意事项。
- 不改变现有 API、ABI 或运行时行为。

## 路由结论

- 需求级别：L1
- 风险标签：public-contract
- 验证范围：受影响套件
- 记录级别：独立文档（由设计流程要求）

## 格式规则

`.clang-format` 使用左侧指针星号，并对连续声明启用函数声明对齐。格式化后的声明应类似：

```c
C_API void* c_malloc (size_t size);
C_API void* c_calloc (size_t count, size_t size);
C_API void* c_realloc (void* ptr, size_t size);
C_API void  c_free (void* ptr);
```

对齐用于连续声明中返回类型与标识符之间的空白。函数声明、定义和调用中的函数名与 `(` 之间统一保留一个空格。

编码规范中的 clib 专用规则和通用 C/C++ 规则都改为 `Type* name`、`Type& name`，避免规则互相冲突。现有 C/C++ 源码、头文件、测试和示例按同一规则格式化。

## Doxygen 注释规则

每个公开函数声明前使用以下结构：

```c
/**
 * @brief 调整已分配内存块的大小。
 * @param ptr: 需要调整的内存块；可以为 NULL。
 * @param size: 新的内存块大小，单位为字节。
 * @return 成功时返回调整后的内存块；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。
 */
C_API void* c_realloc (void* ptr, size_t size);
```

具体约束：

- `@brief` 必须说明接口的直接用途。
- 每个具名参数都必须有对应的 `@param`，参数名后保留冒号。
- 非 `void` 函数必须使用 `@return` 说明成功值和失败值；`void` 函数不添加无意义的 `@return`。
- `@note` 仅在需要说明内存所有权、释放方式、兼容性或特殊边界行为时添加。
- 注释描述现有实现和 libc 兼容语义，不承诺尚未实现的额外行为。

## 修改范围

- `.clang-format`
- `.dj-agent/guide/30-code.md`
- `src/` 下的公开头文件、实现文件和生成头文件模板
- `tests/` 与 `examples/` 下受格式规则影响的 C/C++ 文件

不修改函数名称、参数类型、导出符号、库目标或安装布局。

## 验证

- 运行格式检查，确认 clang-format 不会恢复为 `Type *name`。
- 构建开发配置并运行全部现有测试。
- 运行静态分析。
- 构建并运行 sanitizer 配置。
- 检查公开头文件，确认所有 `C_API` 函数都有 Doxygen 注释。
- 检查动态库导出符号，确认 API/ABI 未改变。
