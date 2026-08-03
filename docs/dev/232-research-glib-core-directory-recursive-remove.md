# Research：临时目录递归清理

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | filesystem, security, lifecycle, public-contract |
| 验证范围 | POSIX/Windows 路径安全、symlink/reparse、部分失败、普通/ASan/UBSan/TSan、Valgrind、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 基线与差距

当前 `c_directory_remove()` 只删除空目录，`c_directory_create_temp()` 明确要求调用方自行清理内容。
递归删除若使用普通路径递归，会在符号链接、Windows reparse point、目录替换和并发修改下产生越界删除风险。

## 冻结的最小安全模型

- 新增独立 `c_directory_remove_recursive(const char*)`，不改变空目录删除 ABI。
- 仅删除目录树中的普通文件、普通目录和明确识别的符号链接/reparse 项；链接本身作为叶子删除，绝不跟随。
- 拒绝空路径、`.`、`..`、POSIX 根、Windows 驱动器根、UNC 根和明显的路径根；根保护失败返回 `EINVAL`。
- 使用当前平台窄字符路径；不承诺相对路径在并发 rename/替换下的 TOCTOU 防护，调用方需独占树。
- 采用 fail-fast：已删除项不回滚，首次错误返回 -1 并保留 errno；不存在根目录返回 `ENOENT`。
- 不跨越 reparse point；无法识别或访问的特殊对象返回错误，不静默改为跟随。

## 排除项

不实现 fd-relative `openat`/Windows handle-relative 完整抗 TOCTOU 模型、回收站语义、权限修复、并发协作锁、删除进度回调和跨卷事务回滚。

