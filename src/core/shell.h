#ifndef CLIB_SHELL_H
#define CLIB_SHELL_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_SHELL_ERROR_BAD_QUOTING = 1,
    C_SHELL_ERROR_EMPTY_COMMAND
} CShellError;

/**
 * @brief 将字节视图编码为可安全作为单个 Shell 参数的文本。
 * @param text: 原始参数字节视图。
 * @param quoted: 接收拥有型结果的位置，使用 c_free() 释放。
 * @return 成功返回 0；参数无效、长度溢出或分配失败返回 -1 并设置 errno。
 * @note 只处理引号和反斜杠，不执行变量、命令或路径展开。
 */
C_API int c_shell_quote (CStringView text, char** quoted);

/**
 * @brief 解码一个 Shell 参数，不进行变量或命令展开。
 * @param text: 一个完整 Shell 参数文本。
 * @param unquoted: 接收拥有型结果的位置，使用 c_free() 释放。
 * @return 成功返回 0；引号/反斜杠不匹配或参数无效返回 -1 并设置 errno。
 */
C_API int c_shell_unquote (CStringView text, char** unquoted);

/**
 * @brief 将命令行按 Shell 引号规则拆分为参数向量。
 * @param command: 命令行字节视图。
 * @param argv: 接收拥有型 NUL 终止向量的位置，使用 c_strv_free() 释放。
 * @param argc: 接收参数数量的位置。
 * @return 成功返回 0；空命令、错误引号或分配失败返回 -1 并设置 errno。
 * @note 不执行命令，不展开环境变量、通配符或替换表达式。
 */
C_API int c_shell_parse_argv (CStringView command, char*** argv, size_t* argc);

C_END_EXTERN_C

#endif
