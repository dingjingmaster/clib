# CTree 与 CTreeIterator 设计

## 1. 目标与边界

本阶段实现一个拥有型、有序、最坏 `O(log n)` 查询和修改的 `CTree`，作为
M5 高级容器的第二个可独立发布子项目。API 独立于 GLib，不兼容其 API 或
ABI，但覆盖 `GTree` 的核心能力：插入、替换、查找、删除、有序遍历、上下界
和树高查询。

公共 ABI 只暴露不透明的 `CTree` 与 `CTreeIterator`。内部节点不公开，首版
不提供引用计数、比较器上下文、深复制、批量谓词删除或公开节点句柄。普通
树不自动加锁；同一实例的同步由调用方负责。

## 2. 技术选择

内部采用 AVL 树。与红黑树相比，AVL 树提供更严格的高度上界，查询行为更
稳定；与 Treap 相比，它不依赖随机优先级。实现使用父指针和缓存高度，使
旋转、向前/向后移动以及删除后的向上重平衡都保持 `O(log n)`。

不公开 `CTreeNode*`。所有定位和导航均由堆分配的不透明迭代器完成，从而可
以版本号检测失效，并允许未来替换内部树结构而不改变 ABI。

## 3. 公共类型和回调

```c
typedef struct _CTree         CTree;
typedef struct _CTreeIterator CTreeIterator;

typedef bool (*CTreeVisitFunc) (void* key, void* value, void* userData);
```

树使用已有 `CCompareFunc`、`CDestroyNotify`。比较器必须提供严格弱序：负数、
零、正数分别表示左键小于、等于、大于右键。比较、访问和析构回调同步执行，
可以操作其他对象，但不得重入读取或修改当前树。

## 4. 树接口

```c
C_API CTree* c_tree_new (CCompareFunc compare,
                         CDestroyNotify keyDestroy,
                         CDestroyNotify valueDestroy);
C_API void   c_tree_free (CTree* tree);
C_API size_t c_tree_size (const CTree* tree);
C_API bool   c_tree_is_empty (const CTree* tree);
C_API size_t c_tree_height (const CTree* tree);
C_API void   c_tree_clear (CTree* tree);

C_API int  c_tree_insert (CTree* tree, void* key, void* value, bool* inserted);
C_API int  c_tree_replace (CTree* tree, void* key, void* value, bool* inserted);
C_API bool c_tree_lookup (const CTree* tree, const void* lookupKey,
                          void** storedKey, void** value);
C_API bool c_tree_contains (const CTree* tree, const void* lookupKey);
C_API bool c_tree_remove (CTree* tree, const void* lookupKey);
C_API bool c_tree_steal (CTree* tree, const void* lookupKey,
                         void** key, void** value);

C_API bool c_tree_visit (CTree* tree, CTreeVisitFunc visit, void* userData);
```

`compare` 必须非 NULL。键和值是否允许 NULL 取决于比较器、析构器与调用方
契约；树不使用 NULL 键表示空节点。`lookup` 返回是否找到，并可选写入借用
的表内原键和值；未找到时不修改输出。

`insert` 命中等价键时保留原键，析构传入键并替换旧值；`replace` 则替换原
键和值。地址相同的自替换不调用对应析构。新增节点分配失败返回
`-1/ENOMEM`，不接管输入且树保持不变；成功返回 0，并在 `inserted` 非空时
写入是否新增。

`remove` 提交删除和重平衡后析构键值；`steal` 把键值所有权交还调用方。
未找到时两者返回 false，`steal` 不修改输出。`clear` 与 `free` 析构全部条目。
`visit` 按键升序访问，回调返回 true 时停止并使 `visit` 返回 true；遍历期间
禁止修改当前树。

## 5. 迭代器接口

```c
C_API CTreeIterator* c_tree_iterator_new (CTree* tree);
C_API void           c_tree_iterator_free (CTreeIterator* iterator);

C_API int c_tree_iterator_first (CTreeIterator* iterator,
                                 void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_last (CTreeIterator* iterator,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_next (CTreeIterator* iterator,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_previous (CTreeIterator* iterator,
                                    void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_seek (CTreeIterator* iterator, const void* lookupKey,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_lower_bound (CTreeIterator* iterator, const void* lookupKey,
                                       void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_upper_bound (CTreeIterator* iterator, const void* lookupKey,
                                       void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_get (CTreeIterator* iterator, void** key, void** value);
C_API int c_tree_iterator_remove (CTreeIterator* iterator);
C_API int c_tree_iterator_steal (CTreeIterator* iterator,
                                 void** key, void** value);
C_API int c_tree_iterator_replace (CTreeIterator* iterator, void* value);
```

迭代器借用树，树必须比迭代器存活更久。定位和移动操作返回 0 表示调用成功，
由 `hasEntry` 区分取得条目和到达边界；没有条目时不修改 key/value。`seek`
只匹配等价键；`lower_bound` 定位第一个不小于查询键的条目；`upper_bound`
定位第一个大于查询键的条目。

新迭代器没有当前项。`first`、`last`、`seek` 和上下界定位会建立当前位置；
仅在新建且尚未定位时，`next` 从首项开始，`previous` 从末项开始。越过边界
后当前位置失效，继续同向或反向移动均不会自动环回；调用 first、last、seek
或上下界操作可重新定位。`get`、`remove`、`steal` 和 `replace` 要求存在
当前项，否则返回 `-1/EINVAL`。

树的每次成功插入、替换、删除或清空都增加结构版本，包括命中已有键且只
改变键值生命周期的 insert/replace。外部修改后，迭代器的所有操作返回
`-1/EINVAL`。迭代器自身的 remove、steal 和 replace 同步预期版本，因此可
继续使用。

迭代器 remove/steal 删除当前项后保留一个内部恢复位置：后续 `next` 返回
被删项的后继，`previous` 返回被删项的前驱，避免跳过元素。replace 只替换
当前值并在状态提交后析构旧值；新值与旧值地址相同时不析构。每个当前位置
最多执行一次 remove 或 steal。

## 6. 错误、所有权和生命周期

- 参数或迭代状态无效时返回 `-1` 并设置 `errno = EINVAL`。
- 需要分配的操作失败时返回 `-1` 并保留分配器设置的 `errno`。
- bool 查询未找到返回 false；参数错误也返回 false 并设置 errno，调用方在
  需要区分时使用带 `0/-1` 返回值的接口。
- 所有输出只在对应操作成功且确有条目时写入。
- 析构回调总在树结构和版本提交后执行；回调不得重入当前树。
- 不承诺树或迭代器的线程安全；只读并发也需要调用方同步，因为对象生命周期
  不受库保护。

## 7. 文件边界

- `src/core/tree.h/.c`：公开树 API、AVL 节点管理、旋转和重平衡。
- `src/core/tree-private.h`：仅供树与迭代器共享的节点和版本内部定义，不安装。
- `src/core/tree-iterator.h/.c`：公开迭代器 API 与游标状态机。
- `tests/test-tree.c`：树语义、AVL 不变量、所有权和随机有序模型。
- `tests/test-tree-iterator.c`：定位、边界、双向遍历、失效和迭代修改。
- `examples/tree.c`：字符串键的有序映射和范围遍历示例。

构建、聚合头、安装、独立头、C++ 消费与精确导出沿用现有 core 模式，同时
生成静态库和动态库，不引入第三方依赖。

## 8. 验证标准

- 按 TDD 先观察缺失接口或行为产生的失败，再写最小实现。
- 定向测试覆盖空树、单/双旋转、根/叶/单子树/双子树删除、重复键、自替换、
  remove/steal 析构差异和分配失败原子性。
- 使用确定性随机参考模型验证插入、替换、查询、删除、升降序遍历和上下界。
- 每次修改后检查排序不变量、父指针、高度缓存、平衡因子 `[-1, 1]`、节点数
  和实际遍历数一致。
- 验证迭代器外部失效、内部修改后续遍历、边界输出不变和重复修改拒绝。
- 同时运行静态/动态测试、独立头、聚合头、C++、安装消费、精确导出、格式、
  clang-tidy、cppcheck 以及完整 ASan/UBSan/LSan。
- Linux 是当前运行验证平台；Windows、macOS 和 Android 在真实工具链运行前
  明确标记为未验证。

## 9. 路由与风险结论

- 需求级别：L3。
- 风险标签：`public-contract,memory,lifecycle,performance-critical`。
- 验证范围：core 受影响套件、完整 dev、完整 ASan/UBSan/LSan 和发布门禁。
- 记录级别：独立设计与计划文档，并更新 core 模块文档和开发索引。
- 最小修改边界：仅新增树、迭代器、对应测试/示例和必要的 core 构建、安装、
  聚合头、导出及文档接线；不修改其他容器实现，不引入依赖。
