# 81 Research：发布审计

## 路由结论

- 需求级别：L4
- 风险标签：release, public-contract, system, external-effect
- 验证范围：全量；补安装产物、许可证、导出符号和跨平台 CI 配置审查
- 记录级别：独立文档

## 结论

现有安装/导出/消费测试已覆盖 CMake package 和公共符号。发布缺口是许可证
没有随安装产物落盘、仓库没有跨平台 CI 工作流；PCRE2 已作为源码 vendoring，
不应改为系统依赖。
