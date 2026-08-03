# Summary：临时目录递归清理

## 结果

完成 GLib core F.12。新增 `c_directory_remove_recursive()`，POSIX 使用 `lstat` 判断对象并以
`unlink` 删除 symlink/文件、递归进入普通目录；Windows 普通目录递归清理，reparse point 作为叶子
删除而不进入。新增根路径、`.`/`..`、symlink 目标保留和递归清理测试。

契约为 fail-fast、不可回滚；路径竞态不承诺 fd-relative/handle-relative 完整 TOCTOU 防护，调用方须
独占目录树。既有 `c_directory_remove()` 空目录 ABI 不变。

## 提交

- `16faccb docs: plan recursive directory removal`
- `ec7ccfc feat: add recursive directory removal`
- `658bcc2 test: cover recursive directory safety`

## 验证

- 普通 CTest：301/301
- ASan/UBSan：目录静态、共享和独立头定向通过
- TSan：目录静态、共享和独立头定向通过
- Valgrind：目录静态/共享测试通过
- cppcheck、format-check、导出检查、安装消费者：通过
