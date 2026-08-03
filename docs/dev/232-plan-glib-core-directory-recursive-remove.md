# Plan：临时目录递归清理

## 契约冻结

- API：`int c_directory_remove_recursive(const char* path)`。
- 成功删除整棵树返回 0；参数错误、根保护、访问或删除错误返回 -1 并设置 errno。
- 删除过程 fail-fast、不可回滚；返回失败时树可能已经部分删除。
- POSIX 使用 `lstat`/目录项类型判断，symlink 只 unlink；Windows 对 reparse point 只删除项本身，不进入。
- 路径字符串不做规范化，不访问树外对象；调用方必须保证执行期间树不被其他参与者修改。

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| F12.1 | Research/Plan 与 91 状态落盘 | 完成 |
| F12.2 | POSIX/Windows 非跟随递归删除实现 | 待开始 |
| F12.3 | 安全边界、失败路径、导出/安装测试 | 待开始 |
| F12.4 | 全量验证与 Summary | 待开始 |

每个完成步骤独立提交。
