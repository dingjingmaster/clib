# Summary：文件类型/符号链接安全模型

## 结果

L4.1–L4.4 已完成首轮实现并独立提交。clib 新增 `CFileType`、显式 follow/no-follow
查询和拥有型 `c_file_read_link()`；POSIX 使用 `stat/lstat` 和动态 `readlink`，断链在
no-follow 下仍可识别为 symlink，follow 查询返回平台错误。链接目标保持原始相对/绝对
字符串，不解析、不规范化、不拼接父目录。

Windows 首轮将 reparse point 显式报告为 `C_FILE_TYPE_REPARSE`，不猜测为 POSIX symlink；
链接目标读取返回 `ENOTSUP`。这保留了能力差异的可观测性，避免形成错误的跨平台安全承诺。
现有 `c_file_size()`、读写、重命名和目录 ABI 未改变。

递归删除仍延期：路径字符串检查不能消除 TOCTOU，openat/句柄相对操作、根路径保护、
深度/数量限制、部分失败报告和竞态策略尚未形成跨平台可验证公共契约。

## 验证

- 普通全量 CTest：301/301。
- ASan/UBSan 全量 CTest：301/301。
- TSan 全量 CTest：301/301。
- Valgrind MemCheck：10/10。
- format-check、文件类型/链接定向测试、独立头、导出检查和安装消费者：通过。
- `analyze`：未通过既有 `time-zone.c`、`variant.c`、`variant-serialize.c` 等历史
  clang-tidy/静态分析诊断；本轮未修改这些无关模块，`file.c` 未出现在失败诊断中。

## 未覆盖风险

本地环境未执行 Windows reparse point 真实后端、跨平台权限矩阵和竞态夹具；这些能力在
下一阶段若需要继续对齐，必须先单独 Research/Plan。当前 L4 首轮不把查询结果当作安全
写入授权，也不提供递归删除。
