# Research：线程私有值析构回调

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | public-contract, concurrency, lifecycle, ABI |
| 验证范围 | TLS 定向、CThread 退出、外部线程显式清理、ASan/UBSan/TSan、Valgrind、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 基线

当前 `CTlsKey` 使用 32 个编译器 TLS 槽，仅支持 get/set；`CThread` 的库创建线程有统一入口，
但直接使用 pthread/CreateThread 的外部线程不会经过 clib 线程收尾。现有 key free 只清除当前线程
槽位，未定义其他线程遗留值的析构行为。

## 对齐范围

- 增加带 `CDestroyNotify` 的 key 创建入口，保留既有 `c_tls_key_new()` ABI 并令其析构回调为空。
- 在线程结束时，对当前线程的非 NULL 值调用一次析构；析构前清空槽位，允许析构回调重新设置值。
- 使用固定有限轮次（4 次）收口，避免析构回调不断写回造成线程退出死循环；超过轮次的值被清空且不再回调。
- clib `CThread` 自动执行清理；外部线程必须显式调用清理入口，库不拦截任意外部线程退出。
- key 释放不调用析构回调；释放期间仍要求调用方保证没有并发访问该 key。

## 明确排除

不引入动态 TLS key 数组、不改变 `CTlsKey` 的 32 位 ABI、不承诺 pthread key 的平台级自动析构，
也不为外部线程提供隐式注册或线程退出钩子。

