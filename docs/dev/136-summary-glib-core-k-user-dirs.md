# GLib core K.6 用户目录查询首切片

## 状态

已完成。

## 实现内容

- 新增用户数据、配置、缓存目录查询 API。
- POSIX 支持 XDG 环境变量和 HOME 默认回退。
- Windows 映射 APPDATA/LOCALAPPDATA。
- 查询不创建目录、不缓存、不修改环境。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
