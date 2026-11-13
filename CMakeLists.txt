cmake_minimum_required(VERSION 3.20)

set(CLIB_VERSION_MAJOR 0)
set(CLIB_VERSION_MINOR 1)
set(CLIB_VERSION_PATCH 0)
set(CLIB_VERSION
    "${CLIB_VERSION_MAJOR}.${CLIB_VERSION_MINOR}.${CLIB_VERSION_PATCH}"
)

project(clib VERSION "${CLIB_VERSION}" LANGUAGES C)

find_package(Threads REQUIRED)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_program(CLIB_VALGRIND valgrind)
if(CLIB_VALGRIND)
    set(MEMORYCHECK_COMMAND "${CLIB_VALGRIND}")
    set(
        MEMORYCHECK_COMMAND_OPTIONS
        "--leak-check=full --show-leak-kinds=definite --errors-for-leak-kinds=definite --error-exitcode=1"
    )
endif()

include(CTest)
include(GNUInstallDirs)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CLIB_WARNINGS_AS_ERRORS_DEFAULT ON)
else()
    set(CLIB_WARNINGS_AS_ERRORS_DEFAULT OFF)
endif()
option(
    CLIB_WARNINGS_AS_ERRORS
    "Treat clib warnings as errors"
    ${CLIB_WARNINGS_AS_ERRORS_DEFAULT}
)
include(cmake/warnings.cmake)

option(CLIB_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(CLIB_ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(CLIB_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
include(cmake/sanitizers.cmake)

set(BUILD_STATIC_LIBS ON CACHE BOOL "Build PCRE2 static libraries" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build PCRE2 shared libraries" FORCE)
set(PCRE2_BUILD_PCRE2_8 ON CACHE BOOL "Build PCRE2 8-bit library" FORCE)
set(PCRE2_BUILD_PCRE2_16 OFF CACHE BOOL "Build PCRE2 16-bit library" FORCE)
set(PCRE2_BUILD_PCRE2_32 OFF CACHE BOOL "Build PCRE2 32-bit library" FORCE)
set(PCRE2_STATIC_PIC ON CACHE BOOL "Build PCRE2 static library with PIC" FORCE)
set(PCRE2_SUPPORT_JIT OFF CACHE BOOL "Disable PCRE2 JIT" FORCE)
set(PCRE2_SUPPORT_UNICODE ON CACHE BOOL "Enable PCRE2 Unicode support" FORCE)
set(PCRE2_BUILD_PCRE2GREP OFF CACHE BOOL "Disable pcre2grep" FORCE)
set(PCRE2_BUILD_TESTS OFF CACHE BOOL "Disable PCRE2 tests" FORCE)
set(PCRE2_SHOW_REPORT OFF CACHE BOOL "Disable PCRE2 configuration report" FORCE)
set(CMAKE_SKIP_INSTALL_RULES TRUE)
add_subdirectory(src/3thrd/pcre2 "${PROJECT_BINARY_DIR}/thirdparty/pcre2" EXCLUDE_FROM_ALL)
set(CMAKE_SKIP_INSTALL_RULES FALSE)
set_target_properties(pcre2-8-static PROPERTIES OUTPUT_NAME clib-pcre2-8)

file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/include/clib")
configure_file(src/clib.h "${PROJECT_BINARY_DIR}/include/clib/clib.h" COPYONLY)
configure_file(src/core/array.h "${PROJECT_BINARY_DIR}/include/clib/array.h" COPYONLY)
configure_file(src/core/base64.h "${PROJECT_BINARY_DIR}/include/clib/base64.h" COPYONLY)
configure_file(src/core/byte-array.h "${PROJECT_BINARY_DIR}/include/clib/byte-array.h" COPYONLY)
configure_file(src/core/forward-list.h "${PROJECT_BINARY_DIR}/include/clib/forward-list.h" COPYONLY)
configure_file(src/core/slist.h "${PROJECT_BINARY_DIR}/include/clib/slist.h" COPYONLY)
configure_file(src/core/hash-table.h "${PROJECT_BINARY_DIR}/include/clib/hash-table.h" COPYONLY)
configure_file(src/core/hash-iterator.h "${PROJECT_BINARY_DIR}/include/clib/hash-iterator.h" COPYONLY)
configure_file(src/core/tree.h "${PROJECT_BINARY_DIR}/include/clib/tree.h" COPYONLY)
configure_file(src/core/tree-iterator.h "${PROJECT_BINARY_DIR}/include/clib/tree-iterator.h" COPYONLY)
configure_file(src/core/sequence.h "${PROJECT_BINARY_DIR}/include/clib/sequence.h" COPYONLY)
configure_file(src/core/sequence-iterator.h "${PROJECT_BINARY_DIR}/include/clib/sequence-iterator.h" COPYONLY)
configure_file(src/core/node.h "${PROJECT_BINARY_DIR}/include/clib/node.h" COPYONLY)
configure_file(src/core/dataset.h "${PROJECT_BINARY_DIR}/include/clib/dataset.h" COPYONLY)
configure_file(src/core/hook.h "${PROJECT_BINARY_DIR}/include/clib/hook.h" COPYONLY)
configure_file(src/core/algorithm.h "${PROJECT_BINARY_DIR}/include/clib/algorithm.h" COPYONLY)
configure_file(src/core/list.h "${PROJECT_BINARY_DIR}/include/clib/list.h" COPYONLY)
configure_file(src/core/queue.h "${PROJECT_BINARY_DIR}/include/clib/queue.h" COPYONLY)
configure_file(
    src/core/pointer-array.h
    "${PROJECT_BINARY_DIR}/include/clib/pointer-array.h"
    COPYONLY
)
configure_file(src/core/ascii.h "${PROJECT_BINARY_DIR}/include/clib/ascii.h" COPYONLY)
configure_file(src/core/format.h "${PROJECT_BINARY_DIR}/include/clib/format.h" COPYONLY)
configure_file(src/core/glob.h "${PROJECT_BINARY_DIR}/include/clib/glob.h" COPYONLY)
configure_file(src/core/glib-compat.h "${PROJECT_BINARY_DIR}/include/clib/glib-compat.h" COPYONLY)
configure_file(src/core/pattern.h "${PROJECT_BINARY_DIR}/include/clib/pattern.h" COPYONLY)
configure_file(src/core/hostname.h "${PROJECT_BINARY_DIR}/include/clib/hostname.h" COPYONLY)
configure_file(src/core/idna.h "${PROJECT_BINARY_DIR}/include/clib/idna.h" COPYONLY)
configure_file(src/core/regex.h "${PROJECT_BINARY_DIR}/include/clib/regex.h" COPYONLY)
configure_file(src/core/uri.h "${PROJECT_BINARY_DIR}/include/clib/uri.h" COPYONLY)
configure_file(src/core/scanner.h "${PROJECT_BINARY_DIR}/include/clib/scanner.h" COPYONLY)
configure_file(src/core/shell.h "${PROJECT_BINARY_DIR}/include/clib/shell.h" COPYONLY)
configure_file(src/core/markup.h "${PROJECT_BINARY_DIR}/include/clib/markup.h" COPYONLY)
configure_file(src/core/key-file.h "${PROJECT_BINARY_DIR}/include/clib/key-file.h" COPYONLY)
configure_file(src/core/bookmark-file.h "${PROJECT_BINARY_DIR}/include/clib/bookmark-file.h" COPYONLY)
configure_file(src/core/option.h "${PROJECT_BINARY_DIR}/include/clib/option.h" COPYONLY)
configure_file(src/core/mo.h "${PROJECT_BINARY_DIR}/include/clib/mo.h" COPYONLY)
configure_file(src/core/plural.h "${PROJECT_BINARY_DIR}/include/clib/plural.h" COPYONLY)
configure_file(src/core/log.h "${PROJECT_BINARY_DIR}/include/clib/log.h" COPYONLY)
configure_file(src/core/assert.h "${PROJECT_BINARY_DIR}/include/clib/assert.h" COPYONLY)
configure_file(src/core/system-info.h "${PROJECT_BINARY_DIR}/include/clib/system-info.h" COPYONLY)
configure_file(src/core/utils.h "${PROJECT_BINARY_DIR}/include/clib/utils.h" COPYONLY)
configure_file(src/core/backtrace.h "${PROJECT_BINARY_DIR}/include/clib/backtrace.h" COPYONLY)
configure_file(src/core/variant.h "${PROJECT_BINARY_DIR}/include/clib/variant.h" COPYONLY)
configure_file(src/core/variant-type.h "${PROJECT_BINARY_DIR}/include/clib/variant-type.h" COPYONLY)
configure_file(src/core/variant-builder.h "${PROJECT_BINARY_DIR}/include/clib/variant-builder.h" COPYONLY)
configure_file(src/core/variant-dict.h "${PROJECT_BINARY_DIR}/include/clib/variant-dict.h" COPYONLY)
configure_file(src/core/variant-iterator.h "${PROJECT_BINARY_DIR}/include/clib/variant-iterator.h" COPYONLY)
configure_file(src/core/variant-serialize.h "${PROJECT_BINARY_DIR}/include/clib/variant-serialize.h" COPYONLY)
configure_file(src/core/json.h "${PROJECT_BINARY_DIR}/include/clib/json.h" COPYONLY)
configure_file(src/core/spin-lock.h "${PROJECT_BINARY_DIR}/include/clib/spin-lock.h" COPYONLY)
configure_file(src/core/atomic.h "${PROJECT_BINARY_DIR}/include/clib/atomic.h" COPYONLY)
configure_file(src/core/bit-lock.h "${PROJECT_BINARY_DIR}/include/clib/bit-lock.h" COPYONLY)
configure_file(src/core/bit.h "${PROJECT_BINARY_DIR}/include/clib/bit.h" COPYONLY)
configure_file(src/core/mutex.h "${PROJECT_BINARY_DIR}/include/clib/mutex.h" COPYONLY)
configure_file(src/core/cond.h "${PROJECT_BINARY_DIR}/include/clib/cond.h" COPYONLY)
configure_file(src/core/rec-mutex.h "${PROJECT_BINARY_DIR}/include/clib/rec-mutex.h" COPYONLY)
configure_file(src/core/rw-lock.h "${PROJECT_BINARY_DIR}/include/clib/rw-lock.h" COPYONLY)
configure_file(src/core/timer.h "${PROJECT_BINARY_DIR}/include/clib/timer.h" COPYONLY)
configure_file(src/core/date.h "${PROJECT_BINARY_DIR}/include/clib/date.h" COPYONLY)
configure_file(src/core/date-time.h "${PROJECT_BINARY_DIR}/include/clib/date-time.h" COPYONLY)
configure_file(src/core/debug.h "${PROJECT_BINARY_DIR}/include/clib/debug.h" COPYONLY)
configure_file(src/core/time-zone.h "${PROJECT_BINARY_DIR}/include/clib/time-zone.h" COPYONLY)
configure_file(src/core/path-buf.h "${PROJECT_BINARY_DIR}/include/clib/path-buf.h" COPYONLY)
configure_file(src/core/wakeup.h "${PROJECT_BINARY_DIR}/include/clib/wakeup.h" COPYONLY)
configure_file(src/core/poll.h "${PROJECT_BINARY_DIR}/include/clib/poll.h" COPYONLY)
configure_file(src/core/once.h "${PROJECT_BINARY_DIR}/include/clib/once.h" COPYONLY)
configure_file(src/core/async-queue.h "${PROJECT_BINARY_DIR}/include/clib/async-queue.h" COPYONLY)
configure_file(src/core/tls.h "${PROJECT_BINARY_DIR}/include/clib/tls.h" COPYONLY)
configure_file(src/core/thread.h "${PROJECT_BINARY_DIR}/include/clib/thread.h" COPYONLY)
configure_file(src/core/thread-pool.h "${PROJECT_BINARY_DIR}/include/clib/thread-pool.h" COPYONLY)
configure_file(src/core/time.h "${PROJECT_BINARY_DIR}/include/clib/time.h" COPYONLY)
configure_file(src/core/utility.h "${PROJECT_BINARY_DIR}/include/clib/utility.h" COPYONLY)
configure_file(src/core/path.h "${PROJECT_BINARY_DIR}/include/clib/path.h" COPYONLY)
configure_file(src/core/file.h "${PROJECT_BINARY_DIR}/include/clib/file.h" COPYONLY)
configure_file(src/core/directory.h "${PROJECT_BINARY_DIR}/include/clib/directory.h" COPYONLY)
configure_file(src/core/file-mapping.h "${PROJECT_BINARY_DIR}/include/clib/file-mapping.h" COPYONLY)
configure_file(src/core/mapped-file.h "${PROJECT_BINARY_DIR}/include/clib/mapped-file.h" COPYONLY)
configure_file(src/core/hmac.h "${PROJECT_BINARY_DIR}/include/clib/hmac.h" COPYONLY)
configure_file(src/func/ipc.h "${PROJECT_BINARY_DIR}/include/clib/ipc.h" COPYONLY)
configure_file(src/core/slice.h "${PROJECT_BINARY_DIR}/include/clib/slice.h" COPYONLY)
configure_file(src/core/trash-stack.h "${PROJECT_BINARY_DIR}/include/clib/trash-stack.h" COPYONLY)
configure_file(src/core/channel.h "${PROJECT_BINARY_DIR}/include/clib/channel.h" COPYONLY)
configure_file(src/core/timezone.h "${PROJECT_BINARY_DIR}/include/clib/timezone.h" COPYONLY)
configure_file(src/core/process-lock.h "${PROJECT_BINARY_DIR}/include/clib/process-lock.h" COPYONLY)
configure_file(src/core/process.h "${PROJECT_BINARY_DIR}/include/clib/process.h" COPYONLY)
configure_file(src/core/context.h "${PROJECT_BINARY_DIR}/include/clib/context.h" COPYONLY)
configure_file(src/core/main-loop.h "${PROJECT_BINARY_DIR}/include/clib/main-loop.h" COPYONLY)
configure_file(src/core/source.h "${PROJECT_BINARY_DIR}/include/clib/source.h" COPYONLY)
configure_file(src/core/unix.h "${PROJECT_BINARY_DIR}/include/clib/unix.h" COPYONLY)
configure_file(src/core/stdio.h "${PROJECT_BINARY_DIR}/include/clib/stdio.h" COPYONLY)
configure_file(src/core/test.h "${PROJECT_BINARY_DIR}/include/clib/test.h" COPYONLY)
configure_file(
    src/core/bytes.h
    "${PROJECT_BINARY_DIR}/include/clib/bytes.h"
    COPYONLY
)
configure_file(
    src/core/charset.h
    "${PROJECT_BINARY_DIR}/include/clib/charset.h"
    COPYONLY
)
configure_file(
    src/core/checksum.h
    "${PROJECT_BINARY_DIR}/include/clib/checksum.h"
    COPYONLY
)
configure_file(
    src/core/macro.h
    "${PROJECT_BINARY_DIR}/include/clib/macro.h"
    COPYONLY
)
configure_file(
    src/core/memory.h
    "${PROJECT_BINARY_DIR}/include/clib/memory.h"
    COPYONLY
)
configure_file(
    src/core/types.h
    "${PROJECT_BINARY_DIR}/include/clib/types.h"
    COPYONLY
)
configure_file(
    src/core/checked-math.h
    "${PROJECT_BINARY_DIR}/include/clib/checked-math.h"
    COPYONLY
)
configure_file(
    src/core/quark.h
    "${PROJECT_BINARY_DIR}/include/clib/quark.h"
    COPYONLY
)
configure_file(
    src/core/random.h
    "${PROJECT_BINARY_DIR}/include/clib/random.h"
    COPYONLY
)
configure_file(
    src/core/uuid.h
    "${PROJECT_BINARY_DIR}/include/clib/uuid.h"
    COPYONLY
)
configure_file(
    src/core/utf8.h
    "${PROJECT_BINARY_DIR}/include/clib/utf8.h"
    COPYONLY
)
configure_file(
    src/core/unicode.h
    "${PROJECT_BINARY_DIR}/include/clib/unicode.h"
    COPYONLY
)
configure_file(
    src/core/generated/unicode-script-enum.h
    "${PROJECT_BINARY_DIR}/include/clib/generated/unicode-script-enum.h"
    COPYONLY
)
configure_file(
    src/core/ref-count.h
    "${PROJECT_BINARY_DIR}/include/clib/ref-count.h"
    COPYONLY
)
configure_file(
    src/core/ref-string.h
    "${PROJECT_BINARY_DIR}/include/clib/ref-string.h"
    COPYONLY
)
configure_file(
    src/core/string-view.h
    "${PROJECT_BINARY_DIR}/include/clib/string-view.h"
    COPYONLY
)
configure_file(
    src/core/string-util.h
    "${PROJECT_BINARY_DIR}/include/clib/string-util.h"
    COPYONLY
)
configure_file(
    src/core/strv-builder.h
    "${PROJECT_BINARY_DIR}/include/clib/strv-builder.h"
    COPYONLY
)
configure_file(
    src/core/string.h
    "${PROJECT_BINARY_DIR}/include/clib/string.h"
    COPYONLY
)
configure_file(
    src/core/string-chunk.h
    "${PROJECT_BINARY_DIR}/include/clib/string-chunk.h"
    COPYONLY
)
configure_file(
    src/core/string-array.h
    "${PROJECT_BINARY_DIR}/include/clib/string-array.h"
    COPYONLY
)
configure_file(src/core/string-pool.h "${PROJECT_BINARY_DIR}/include/clib/string-pool.h" COPYONLY)
configure_file(
    src/core/rc-box.h
    "${PROJECT_BINARY_DIR}/include/clib/rc-box.h"
    COPYONLY
)
configure_file(
    src/core/error.h
    "${PROJECT_BINARY_DIR}/include/clib/error.h"
    COPYONLY
)
configure_file(
    src/core/environment.h
    "${PROJECT_BINARY_DIR}/include/clib/environment.h"
    COPYONLY
)

set(CLIB_VERSION_HEADER [=[
#ifndef CLIB_VERSION_H
#define CLIB_VERSION_H

#include <clib/macro.h>

#include <stdint.h>

#define C_VERSION_MAJOR @CLIB_VERSION_MAJOR@
#define C_VERSION_MINOR @CLIB_VERSION_MINOR@
#define C_VERSION_PATCH @CLIB_VERSION_PATCH@
#define C_VERSION_STRING "@CLIB_VERSION@"

C_BEGIN_EXTERN_C

/**
 * @brief 获取 clib 的主版本号。
 * @return 编译库时使用的主版本号。
 */
C_API uint32_t c_version_major (void);

/**
 * @brief 获取 clib 的次版本号。
 * @return 编译库时使用的次版本号。
 */
C_API uint32_t c_version_minor (void);

/**
 * @brief 获取 clib 的修订版本号。
 * @return 编译库时使用的修订版本号。
 */
C_API uint32_t c_version_patch (void);

/**
 * @brief 获取 clib 的完整版本字符串。
 * @return 指向静态只读版本字符串的指针。
 * @note 返回值由 clib 持有，调用方不得修改或释放。
 */
C_API const char* c_version_string (void);

C_END_EXTERN_C

#endif
]=])
string(CONFIGURE "${CLIB_VERSION_HEADER}" CLIB_VERSION_HEADER @ONLY)
file(
    GENERATE
    OUTPUT "${PROJECT_BINARY_DIR}/include/clib/version.h"
    CONTENT "${CLIB_VERSION_HEADER}"
)

set(CLIB_SOURCES
    src/3thrd/yyjson/yyjson.c
    src/core/array.c
    src/core/base64.c
    src/core/byte-array.c
    src/core/forward-list.c
    src/core/slist.c
    src/core/hash-table.c
    src/core/hash-iterator.c
    src/core/tree.c
    src/core/tree-iterator.c
    src/core/sequence.c
    src/core/sequence-iterator.c
    src/core/node.c
    src/core/dataset.c
    src/core/hook.c
    src/core/algorithm.c
    src/core/list.c
    src/core/queue.c
    src/core/pointer-array.c
    src/core/ascii.c
    src/core/bytes.c
    src/core/charset.c
    src/core/stdio.c
    src/core/test.c
    src/core/checksum.c
    src/core/hmac.c
    src/func/ipc.c
    src/core/slice.c
    src/core/trash-stack.c
    src/core/checked-math.c
    src/core/error.c
    src/core/environment.c
    src/core/format.c
    src/core/glob.c
    src/core/pattern.c
    src/core/hostname.c
    src/core/idna.c
    src/core/regex.c
    src/core/uri.c
    src/core/scanner.c
    src/core/shell.c
    src/core/markup.c
    src/core/key-file.h
    src/core/key-file.c
    src/core/bookmark-file.c
    src/core/option.c
    src/core/mo.c
    src/core/plural.c
    src/core/log.c
    src/core/assert.c
    src/core/system-info.c
    src/core/utils.c
    src/core/utility.c
    src/core/backtrace.c
    src/core/variant.c
    src/core/variant-type.c
    src/core/variant-builder.c
    src/core/variant-dict.c
    src/core/variant-iterator.c
    src/core/variant-serialize.c
    src/core/json.c
    src/core/spin-lock.c
    src/core/atomic.c
    src/core/bit-lock.c
    src/core/bit.c
    src/core/mutex.c
    src/core/cond.c
    src/core/rec-mutex.c
    src/core/rw-lock.c
    src/core/timer.c
    src/core/date.c
    src/core/date-time.c
    src/core/debug.c
    src/core/time-zone.c
    src/core/path-buf.c
    src/core/wakeup.c
    src/core/poll.c
    src/core/once.c
    src/core/async-queue.c
    src/core/tls.c
    src/core/thread.c
    src/core/thread-pool.c
    src/core/time.c
    src/core/path.c
    src/core/file.c
    src/core/directory.c
    src/core/file-mapping.c
    src/core/mapped-file.c
    src/core/channel.c
    src/core/timezone.c
    src/core/process-lock.c
    src/core/process.c
    src/core/context.c
    src/core/main-loop.c
    src/core/source.c
    src/core/unix.c
    src/core/memory.c
    src/core/quark.c
    src/core/random.c
    src/core/uuid.c
    src/core/utf8.c
    src/core/unicode.c
    src/core/rc-box.c
    src/core/ref-count.c
    src/core/ref-string.c
    src/core/string-view.c
    src/core/string-util.c
    src/core/strv-builder.c
    src/core/string-chunk.c
    src/core/string.c
    src/core/string-array.c
    src/core/string-pool.c
    src/core/version.c
)
if(WIN32)
    list(APPEND CLIB_SOURCES src/internal/portability/locale-windows.c)
    list(APPEND CLIB_SOURCES src/internal/portability/entropy-windows.c)
    list(APPEND CLIB_SOURCES src/internal/portability/backtrace-windows.c)
    list(APPEND CLIB_SOURCES src/internal/portability/wait-windows.c)
else()
    list(APPEND CLIB_SOURCES src/internal/portability/locale-posix.c)
    list(APPEND CLIB_SOURCES src/internal/portability/entropy-posix.c)
    list(APPEND CLIB_SOURCES src/internal/portability/backtrace-posix.c)
    list(APPEND CLIB_SOURCES src/internal/portability/wait-posix.c)
endif()
if(MSVC)
    list(APPEND CLIB_SOURCES src/internal/portability/atomic-msvc.c)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    list(APPEND CLIB_SOURCES src/internal/portability/atomic-gnu.c)
else()
    message(
        FATAL_ERROR
        "clib does not have an atomic backend for ${CMAKE_C_COMPILER_ID}"
    )
endif()

add_library(clib_static STATIC ${CLIB_SOURCES})
add_library(clib_shared SHARED ${CLIB_SOURCES})
add_library(clib::static ALIAS clib_static)
add_library(clib::shared ALIAS clib_shared)

function(clib_apply_runtime target)
    if(MSVC)
        set_property(
            TARGET ${target}
            PROPERTY MSVC_RUNTIME_LIBRARY
            "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
        )
    endif()
endfunction()

function(clib_configure_library target)
    target_include_directories(
        ${target}
        PUBLIC
            "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/include>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
        PRIVATE
            "${PROJECT_SOURCE_DIR}/src"
            "${PROJECT_SOURCE_DIR}/src/3thrd/yyjson"
    )
    target_compile_definitions(
        ${target}
        PRIVATE
            C_BUILD_VERSION_MAJOR=${CLIB_VERSION_MAJOR}
            C_BUILD_VERSION_MINOR=${CLIB_VERSION_MINOR}
            C_BUILD_VERSION_PATCH=${CLIB_VERSION_PATCH}
            YYJSON_DISABLE_FILE=1
            yyjson_api=
    )
    set_target_properties(
        ${target}
        PROPERTIES
            C_STANDARD 99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
            C_VISIBILITY_PRESET hidden
    )
    clib_apply_runtime(${target})
    clib_apply_warnings(${target})
    clib_apply_sanitizers(${target})
endfunction()

clib_configure_library(clib_static)
clib_configure_library(clib_shared)
target_link_libraries(clib_static PRIVATE pcre2-8-static)
target_link_libraries(clib_shared PRIVATE pcre2-8-static)
target_link_libraries(clib_static PUBLIC Threads::Threads)
target_link_libraries(clib_shared PUBLIC Threads::Threads)
if(WIN32)
    target_link_libraries(clib_static PRIVATE bcrypt)
    target_link_libraries(clib_shared PRIVATE bcrypt)
    target_link_libraries(clib_static PRIVATE ws2_32)
    target_link_libraries(clib_shared PRIVATE ws2_32)
endif()
if(UNIX)
    target_link_options(clib_shared PRIVATE "-Wl,--exclude-libs,ALL")
endif()

target_compile_definitions(clib_static PUBLIC CLIB_STATIC)
target_compile_definitions(clib_shared PRIVATE CLIB_BUILD_SHARED)

set_target_properties(
    clib_static
    PROPERTIES
        EXPORT_NAME static
        OUTPUT_NAME clib
)
set_target_properties(
    clib_shared
    PROPERTIES
        EXPORT_NAME shared
        OUTPUT_NAME clib
        VERSION "${PROJECT_VERSION}"
        SOVERSION "${PROJECT_VERSION_MAJOR}"
)

if(WIN32)
    set_target_properties(clib_static PROPERTIES OUTPUT_NAME clib-static)
endif()

include(cmake/install.cmake)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CLIB_BUILD_EXAMPLES_DEFAULT ON)
else()
    set(CLIB_BUILD_EXAMPLES_DEFAULT OFF)
endif()
option(
    CLIB_BUILD_EXAMPLES
    "Build clib examples"
    ${CLIB_BUILD_EXAMPLES_DEFAULT}
)
if(CLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTING)
    enable_language(CXX)
    add_subdirectory(tests)
endif()

if(CLIB_VALGRIND)
    add_custom_target(
        memcheck
        COMMAND
            "${CMAKE_COMMAND}"
            "-DCLIB_VALGRIND=${CLIB_VALGRIND}"
            "-DCLIB_BINARY_DIR=${PROJECT_BINARY_DIR}"
            "-DCLIB_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
            -P "${PROJECT_SOURCE_DIR}/cmake/run-memcheck.cmake"
        VERBATIM
    )
    if(BUILD_TESTING)
        add_dependencies(
            memcheck
            bytes_static
            bytes_shared
            error_static
            error_shared
            memory_static
            memory_shared
            rc_box_static
            rc_box_shared
            ref_string_static
            ref_string_shared
        )
        if(CLIB_BUILD_EXAMPLES)
            add_dependencies(
                memcheck
                example_bytes_static
                example_bytes_shared
                example_containers_static
                example_containers_shared
                example_error_static
                example_error_shared
                example_memory_static
                example_memory_shared
                example_ref-string_static
                example_ref-string_shared
                example_string-builder_static
                example_string-builder_shared
            )
        endif()
    endif()
else()
    add_custom_target(
        memcheck
        COMMAND
            "${CMAKE_COMMAND}"
            -DCLIB_TOOL_NAME=Valgrind
            -P "${PROJECT_SOURCE_DIR}/cmake/require-tool.cmake"
        VERBATIM
    )
endif()

set(
    CLIB_ANALYSIS_SOURCES
    src/core/array.c
    src/core/base64.c
    src/core/byte-array.c
    src/core/forward-list.c
    src/core/slist.c
    src/core/hash-table.c
    src/core/hash-iterator.c
    src/core/tree.c
    src/core/tree-iterator.c
    src/core/sequence.c
    src/core/sequence-iterator.c
    src/core/node.c
    src/core/dataset.c
    src/core/hook.c
    src/core/algorithm.c
    src/core/list.c
    src/core/queue.c
    src/core/pointer-array.c
    src/core/ascii.c
    src/core/bytes.c
    src/core/charset.c
    src/core/stdio.c
    src/core/test.c
    src/core/checksum.c
    src/core/hmac.c
    src/core/checked-math.c
    src/core/error.c
    src/core/environment.c
    src/core/format.c
    src/core/glob.c
    src/core/pattern.c
    src/core/hostname.c
    src/core/regex.c
    src/core/uri.c
    src/core/scanner.c
    src/core/shell.c
    src/core/markup.c
    src/core/key-file.c
    src/core/bookmark-file.c
    src/core/option.c
    src/core/mo.c
    src/core/plural.c
    src/core/log.c
    src/core/assert.c
    src/core/system-info.c
    src/core/utils.c
    src/core/utility.c
    src/core/backtrace.c
    src/core/variant.c
    src/core/variant-type.c
    src/core/variant-builder.c
    src/core/variant-dict.c
    src/core/variant-iterator.c
    src/core/variant-serialize.c
    src/core/json.c
    src/core/spin-lock.c
    src/core/atomic.c
    src/core/bit-lock.c
    src/core/bit.c
    src/core/mutex.c
    src/core/cond.c
    src/core/rec-mutex.c
    src/core/rw-lock.c
    src/core/timer.h
    src/core/timer.c
    src/core/date.h
    src/core/date.c
    src/core/date-time.h
    src/core/date-time.c
    src/core/debug.h
    src/core/debug.c
    src/core/time-zone.h
    src/core/time-zone.c
    src/core/path-buf.h
    src/core/path-buf.c
    src/core/wakeup.h
    src/core/wakeup.c
    src/core/poll.h
    src/core/poll.c
    src/core/unix.h
    src/core/unix.c
    src/core/once.c
    src/core/async-queue.c
    src/core/tls.c
    src/core/thread.c
    src/core/thread-pool.c
    src/core/memory.c
    src/core/quark.c
    src/core/random.c
    src/core/uuid.c
    src/core/utf8.c
    src/core/unicode.c
    src/core/rc-box.c
    src/core/ref-count.c
    src/core/ref-string.c
    src/core/string-view.c
    src/core/string-util.c
    src/core/strv-builder.c
    src/core/string.c
    src/core/string-chunk.c
    src/core/string-array.c
    src/core/string-pool.c
    src/core/version.c
)
if(WIN32)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/locale-windows.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/entropy-windows.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/backtrace-windows.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/wait-windows.c)
else()
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/locale-posix.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/entropy-posix.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/backtrace-posix.c)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/wait-posix.c)
endif()
if(MSVC)
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/atomic-msvc.c)
else()
    list(APPEND CLIB_ANALYSIS_SOURCES src/internal/portability/atomic-gnu.c)
endif()
set(
    CLIB_FORMAT_FILES
    src/core/array.h
    src/core/array.c
    src/core/base64.h
    src/core/base64.c
    src/core/byte-array.h
    src/core/byte-array.c
    src/core/forward-list.h
    src/core/forward-list.c
    src/core/slist.h
    src/core/slist.c
    src/core/stdio.h
    src/core/stdio.c
    src/core/test.h
    src/core/test.c
    src/core/hash-table.h
    src/core/hash-table.c
    src/core/hash-table-private.h
    src/core/hash-iterator.h
    src/core/hash-iterator.c
    src/core/tree.h
    src/core/tree.c
    src/core/tree-private.h
    src/core/tree-iterator.h
    src/core/tree-iterator.c
    src/core/sequence.h
    src/core/sequence.c
    src/core/sequence-private.h
    src/core/sequence-iterator.h
    src/core/sequence-iterator.c
    src/core/node.h
    src/core/node.c
    src/core/node-private.h
    src/core/dataset.h
    src/core/dataset.c
    src/core/hook.h
    src/core/hook.c
    src/core/algorithm.h
    src/core/algorithm.c
    src/core/list.h
    src/core/list.c
    src/core/queue.h
    src/core/queue.c
    src/core/pointer-array.h
    src/core/pointer-array.c
    src/core/ascii.h
    src/core/ascii.c
    src/clib.h
    src/core/bytes.h
    src/core/bytes.c
    src/core/charset.h
    src/core/charset.c
    src/core/checksum.h
    src/core/checksum.c
    src/core/checked-math.h
    src/core/checked-math.c
    src/core/error.h
    src/core/error.c
    src/core/environment.h
    src/core/environment.c
    src/core/format.h
    src/core/format.c
    src/core/glob.h
    src/core/pattern.h
    src/core/pattern.c
    src/core/glob.c
    src/core/hostname.h
    src/core/hostname.c
    src/core/idna.h
    src/core/idna.c
    src/core/regex.h
    src/core/regex.c
    src/core/uri.h
    src/core/uri.c
    src/core/scanner.h
    src/core/scanner.c
    src/core/shell.c
    src/core/markup.c
    src/core/key-file.c
    src/core/key-file.h
    src/core/bookmark-file.h
    src/core/option.h
    src/core/option.c
    src/core/mo.h
    src/core/mo.c
    src/core/plural.h
    src/core/plural.c
    src/core/log.h
    src/core/log.c
    src/core/assert.h
    src/core/assert.c
    src/core/system-info.h
    src/core/system-info.c
    src/core/utility.h
    src/core/utility.c
    src/core/backtrace.h
    src/core/backtrace.c
    src/core/variant.h
    src/core/variant.c
    src/core/variant-type.h
    src/core/variant-type.c
    src/core/variant-builder.h
    src/core/variant-builder.c
    src/core/variant-dict.h
    src/core/variant-dict.c
    src/core/variant-iterator.h
    src/core/variant-iterator.c
    src/core/variant-serialize.h
    src/core/variant-serialize.c
    src/core/json.h
    src/core/json.c
    src/core/spin-lock.h
    src/core/spin-lock.c
    src/core/atomic.h
    src/core/atomic.c
    src/core/bit-lock.h
    src/core/bit-lock.c
    src/core/bit.h
    src/core/bit.c
    src/core/mutex.h
    src/core/mutex.c
    src/core/cond.h
    src/core/cond.c
    src/core/rec-mutex.h
    src/core/rec-mutex.c
    src/core/rw-lock.h
    src/core/rw-lock.c
    src/core/once.h
    src/core/once.c
    src/core/async-queue.h
    src/core/async-queue.c
    src/core/tls.h
    src/core/tls.c
    src/core/thread.h
    src/core/thread.c
    src/core/thread-pool.h
    src/core/thread-pool.c
    src/core/context.h
    src/core/context.c
    src/core/main-loop.h
    src/core/main-loop.c
    src/core/source.h
    src/core/source.c
    src/core/unix.h
    src/core/unix.c
    src/core/macro.h
    src/core/memory.h
    src/core/memory.c
    src/core/quark.h
    src/core/quark.c
    src/core/random.h
    src/core/random.c
    src/core/backtrace.c
    src/core/uuid.h
    src/core/uuid.c
    src/core/utf8.h
    src/core/utf8.c
    src/core/unicode.h
    src/core/unicode.c
    src/core/rc-box.h
    src/core/rc-box.c
    src/core/ref-count.h
    src/core/ref-count.c
    src/core/ref-string.h
    src/core/ref-string.c
    src/core/string-view.h
    src/core/string-view.c
    src/core/string-util.h
    src/core/string-util.c
    src/core/strv-builder.h
    src/core/strv-builder.c
    src/core/string-chunk.h
    src/core/string-chunk.c
    src/core/string.h
    src/core/string.c
    src/core/string-array.h
    src/core/string-array.c
    src/core/string-pool.h
    src/core/string-pool.c
    src/core/types.h
    src/core/utility.h
    src/core/version.c
    src/internal/portability/atomic.h
    src/internal/portability/cpu.h
    src/internal/portability/wait.h
    src/internal/portability/atomic-gnu.c
    src/internal/portability/atomic-msvc.c
    src/internal/portability/locale.h
    src/internal/portability/locale-posix.c
    src/internal/portability/locale-windows.c
    src/internal/portability/wait-posix.c
    src/internal/portability/wait-windows.c
    tests/test-ascii.c
    tests/test-array.c
    tests/test-base64.c
    tests/test-byte-array.c
    tests/test-forward-list.c
    tests/test-slist.c
    tests/test-stdio.c
    tests/test-test.c
    tests/test-list.c
    tests/test-queue.c
    tests/test-async-queue.c
    tests/test-tls.c
    tests/test-thread.c
    tests/test-thread-pool.c
    tests/test-pointer-array.c
    tests/test-tree.c
    tests/test-tree-iterator.c
    tests/test-sequence.c
    tests/test-sequence-iterator.c
    tests/test-node.c
    tests/test-dataset.c
    tests/test-dataset-thread.c
    tests/test-hook.c
    tests/test-algorithm.c
    tests/test-checked-math.c
    tests/test-bytes.c
    tests/test-checksum.c
    tests/test-error.c
    tests/test-environment.c
    tests/test-path.c
    tests/test-file.c
    tests/test-directory.c
    tests/test-directory-iterator.c
    tests/test-file-mapping.c
    tests/test-channel.c
    tests/test-timezone.c
    tests/test-process.c
    tests/test-context.c
    tests/test-main-loop.c
    tests/test-source.c
    tests/test-unix.c
    tests/test-process.c
    tests/test-timezone.c
    tests/test-channel.c
    tests/test-file-mapping.c
    tests/test-format.c
    tests/test-glob.c
    tests/test-hostname.c
    tests/test-idna.c
    tests/test-regex.c
    tests/test-uri.c
    tests/test-internal-atomic.c
    tests/test-quark.c
    tests/test-quark-thread.c
    tests/test-random.c
    tests/test-backtrace.c
    tests/test-system-info.c
    tests/test-uuid.c
    tests/test-utf8.c
    tests/test-unicode.c
    tests/test-ref-count.c
    tests/test-ref-string.c
    tests/test-string-view.c
    tests/test-string-util.c
    tests/test-strv-builder.c
    tests/test-string.c
    tests/test-string-chunk.c
    tests/test-string-array.c
    tests/test-string-pool.c
    tests/test-rc-box.c
    tests/test-version.c
    tests/test-memory.c
    tests/test-bit.c
    tests/test-debug.c
    tests/consumer-cpp.cpp
    tests/headers/checked-math.c
    tests/headers/sequence.c
    tests/headers/sequence-iterator.c
    tests/headers/node.c
    tests/headers/dataset.c
    tests/headers/hook.c
    tests/headers/algorithm.c
    tests/headers/bit.c
    tests/headers/debug.c
    tests/headers/ascii.c
    tests/headers/array.c
    tests/headers/base64.c
    tests/headers/byte-array.c
    tests/headers/forward-list.c
    tests/headers/slist.c
    tests/headers/stdio.c
    tests/headers/test.c
    tests/headers/list.c
    tests/headers/queue.c
    tests/headers/async_queue.c
    tests/headers/tls.c
    tests/headers/thread.c
    tests/headers/thread_pool.c
    tests/headers/time.c
    tests/headers/pointer-array.c
    tests/headers/bytes.c
    tests/headers/checksum.c
    tests/headers/clib.c
    tests/headers/error.c
    tests/headers/environment.c
    tests/headers/path.c
    tests/headers/file.c
    tests/headers/directory.c
    tests/headers/directory-iterator.c
    tests/headers/file_mapping.c
    tests/headers/channel.c
    tests/headers/timezone.c
    tests/headers/process.c
    tests/headers/context.c
    tests/headers/main-loop.c
    tests/headers/source.c
    tests/headers/unix.c
    tests/headers/process.c
    tests/headers/timezone.c
    tests/headers/channel.c
    tests/headers/file_mapping.c
    tests/headers/format.c
    tests/headers/glib-compat.c
    tests/headers/glob.c
    tests/headers/hostname.c
    tests/headers/idna.c
    tests/headers/regex.c
    tests/headers/uri.c
    tests/headers/macro.c
    tests/headers/memory.c
    tests/headers/quark.c
    tests/headers/random.c
    tests/headers/backtrace.c
    tests/headers/system-info.c
    tests/headers/uuid.c
    tests/headers/utf8.c
    tests/headers/unicode.c
    tests/headers/ref-count.c
    tests/headers/ref-string.c
    tests/headers/string-view.c
    tests/headers/string-util.c
    tests/headers/strv-builder.c
    tests/headers/string.c
    tests/headers/string-chunk.c
    tests/headers/string-array.c
    tests/headers/string-pool.c
    tests/headers/rc-box.c
    tests/headers/types.c
    tests/headers/utility.c
    tests/headers/version.c
    tests/headers/tree.c
    tests/headers/tree-iterator.c
    tests/consumer/main.c
    tests/consumer/main.cpp
    examples/error.c
    examples/memory.c
    examples/node.c
    examples/dataset.c
    examples/hook.c
    examples/bytes.c
    examples/containers.c
    examples/hash-table.c
    examples/ref-string.c
    examples/sequence.c
    examples/string-builder.c
    examples/tree.c
)
include(cmake/analysis.cmake)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CPACK_PACKAGE_NAME "clib")
    set(CPACK_PACKAGE_VENDOR "clib")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ISO C99 foundation library")
    set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
    set(CPACK_GENERATOR "TGZ")
    include(CPack)
endif()
