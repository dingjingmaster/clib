# M13 目录读取调研

目录首切片提供直接子项名称列表，结果由 clib 分配并使用 `c_strv_free()` 释放；统一排除 `.`/`..`，不递归访问。结果按字节序排序，减少 POSIX/Windows 枚举顺序差异。

POSIX 使用 `opendir/readdir/closedir`，Windows 使用 `FindFirstFileA/FindNextFileA/FindClose`。本切片不包含创建、删除、权限修改或文件状态查询。
