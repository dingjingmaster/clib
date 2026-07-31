# clib

clib 是一个使用 ISO C99 实现、面向 C ABI 的基础库。当前版本同时构建
静态库和动态库，并提供版本查询与 libc 兼容的基础内存 API。

## 构建与测试

```bash
cmake -S . -B build/dev -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
```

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

int main(void)
{
    void *data = c_malloc(16);

    if (data == NULL) {
        return 1;
    }
    free(data);
    return 0;
}
```

`c_malloc`、`c_calloc`、`c_realloc` 和 `c_free` 直接使用当前 C Runtime，
因此可以与同一 Runtime 的 `malloc`、`calloc`、`realloc` 和 `free`
交叉配对。Windows 上进行交叉释放时，库和调用方必须使用同一个动态 CRT；
clib 的 MSVC 构建默认使用动态 CRT。

## 开发检查

项目提供 CMake presets；`dev` 和 `asan` 使用 Ninja：

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev

cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

`asan` 在 GCC/Clang 系列编译器上同时启用 AddressSanitizer 和
UndefinedBehaviorSanitizer，并在测试时启用泄漏检测。MSVC 应单独配置
`CLIB_ENABLE_ASAN=ON` 和 `CLIB_ENABLE_UBSAN=OFF`。

安装 Valgrind 后可以运行直接内存测试和示例的 MemCheck：

```bash
cmake --build build/dev --target memcheck
```

Valgrind 缺失不会影响普通配置、构建或测试；显式运行 `memcheck` 时会报告
需要安装该工具。
