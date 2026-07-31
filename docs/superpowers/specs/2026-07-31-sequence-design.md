# CSequence 设计

## 1. 定位

`CSequence` 是 M5 高级容器的第三个可独立发布子项目。它提供拥有型、可按
位置访问和修改的通用指针序列，覆盖 GLib `GSequence` 的核心能力，但采用
完全独立的 clib API 和 ABI。

公开接口不暴露树节点或永久节点句柄。调用方只接触不透明的 `CSequence` 和
堆分配的 `CSequenceIterator`，避免内部节点布局、平衡算法和节点生命周期
进入 ABI。

## 2. 底层结构与复杂度

内部使用隐式 AVL 树。节点保存元素指针、父子链接、高度和子树元素数；元素
在中序遍历中的位置就是序列下标，不额外保存可失真的绝对下标。

- 按下标定位、插入、替换和删除为 `O(log n)`。
- 首项、末项以及相邻项导航为 `O(log n)` 最坏时间。
- 区间拆分和树合并为 `O(log n)`，区间移动不复制节点或元素。
- `size` 和空判断为 `O(1)`。
- 稳定排序为 `O(n log n)` 时间和 `O(n)` 临时指针空间。

AVL 而非随机平衡树保证行为不依赖随机源，并便于确定性测试。链表不能高效
支持位置访问，动态数组不能高效支持中间插入和区间移动，均不适合作为完整
能力的唯一底层结构。

## 3. 基础接口

```c
C_API CSequence* c_sequence_new (CDestroyNotify destroy);
C_API void       c_sequence_free (CSequence* sequence);
C_API size_t     c_sequence_size (const CSequence* sequence);
C_API bool       c_sequence_is_empty (const CSequence* sequence);
C_API void       c_sequence_clear (CSequence* sequence);

C_API int  c_sequence_append (CSequence* sequence, void* value);
C_API int  c_sequence_prepend (CSequence* sequence, void* value);
C_API int  c_sequence_insert (CSequence* sequence, size_t index, void* value);
C_API bool c_sequence_get (const CSequence* sequence, size_t index, void** value);
C_API int  c_sequence_replace (CSequence* sequence, size_t index, void* value);
C_API bool c_sequence_remove (CSequence* sequence, size_t index);
C_API bool c_sequence_steal (CSequence* sequence, size_t index, void** value);
C_API bool c_sequence_visit (const CSequence* sequence, CVisitFunc visit,
                             void* userData);
```

`insert` 允许 `index == size`。成功插入或替换后序列接管 value；节点分配失败
时不接管 value 且序列不变。`replace` 在状态提交后析构旧值，相同地址替换
不调用析构器。`remove` 析构元素；`steal` 将元素所有权交给调用方。查询失败
或越界时不修改输出。

`visit` 按位置从小到大同步访问。`CVisitFunc` 没有停止返回值，因此完整访问
当前快照中的全部元素；回调不得修改当前序列。

## 4. 迭代器接口

```c
C_API CSequenceIterator* c_sequence_iterator_new (CSequence* sequence);
C_API void c_sequence_iterator_free (CSequenceIterator* iterator);

C_API int c_sequence_iterator_first (CSequenceIterator* iterator,
                                      void** value, bool* hasEntry);
C_API int c_sequence_iterator_last (CSequenceIterator* iterator,
                                     void** value, bool* hasEntry);
C_API int c_sequence_iterator_at (CSequenceIterator* iterator, size_t index,
                                  void** value, bool* hasEntry);
C_API int c_sequence_iterator_next (CSequenceIterator* iterator,
                                     void** value, bool* hasEntry);
C_API int c_sequence_iterator_previous (CSequenceIterator* iterator,
                                         void** value, bool* hasEntry);
C_API int c_sequence_iterator_get (CSequenceIterator* iterator, void** value);
C_API int c_sequence_iterator_position (CSequenceIterator* iterator,
                                         size_t* position);

C_API int c_sequence_iterator_insert_before (CSequenceIterator* iterator,
                                              void* value);
C_API int c_sequence_iterator_insert_after (CSequenceIterator* iterator,
                                             void* value);
C_API int c_sequence_iterator_replace (CSequenceIterator* iterator, void* value);
C_API int c_sequence_iterator_remove (CSequenceIterator* iterator);
C_API int c_sequence_iterator_steal (CSequenceIterator* iterator, void** value);
```

迭代器借用序列，序列必须比迭代器存活更久。新迭代器没有当前位置；首次
`next` 从首项开始，首次 `previous` 从末项开始。越过边界后不会自动环回，
需要调用 `first`、`last` 或 `at` 重新定位。`at` 的 index 越界不是调用错误，
而是成功返回且 `hasEntry == false`。

外部成功插入、替换、删除、移动、排序或清空都会改变版本，使已有迭代器的
所有操作返回 `-1/EINVAL`。迭代器自身的插入、替换、删除和偷取会同步版本，
可以继续使用。

`insert_before` 和 `insert_after` 要求当前项存在，插入后当前位置仍指向原项。
删除当前项后保存原前驱和后继恢复位置，随后 `next` 返回原后继，`previous`
返回原前驱。每个当前位置最多删除或偷取一次。

## 5. 区间、移动、交换和排序

```c
C_API int c_sequence_remove_range (CSequence* sequence, size_t index,
                                    size_t count);
C_API int c_sequence_move_range (CSequence* destination,
                                  size_t destinationIndex,
                                  CSequence* source, size_t sourceIndex,
                                  size_t count);
C_API int c_sequence_swap (CSequence* sequence, size_t leftIndex,
                            size_t rightIndex);
C_API int c_sequence_sort (CSequence* sequence, CCompareFunc compare);
C_API int c_sequence_insert_sorted (CSequence* sequence, void* value,
                                     CCompareFunc compare, size_t* index);
C_API int c_sequence_lower_bound (const CSequence* sequence,
                                   const void* lookupValue,
                                   CCompareFunc compare, size_t* index);
C_API int c_sequence_upper_bound (const CSequence* sequence,
                                   const void* lookupValue,
                                   CCompareFunc compare, size_t* index);
```

所有范围使用半开区间 `[index, index + count)`，并检查 `size_t` 加法溢出。
`count == 0` 是成功的无操作。

跨序列移动要求两个序列使用相同的析构回调，否则返回 `-1/EINVAL`，避免
移动后所有权策略无声改变。操作通过拆分和合并节点完成，不分配节点，也不
析构元素。

同序列移动时 `destinationIndex` 按移除源区间后的序列解释，取值范围是
`[0, size - count]`。这消除了“目标位于源区间内部”产生的歧义。成功的非空
移动只使该序列版本增加一次；跨序列移动使两个序列的版本各增加一次。

`swap` 只交换两个节点中的值，不交换节点身份；相同下标是成功的无操作。
`sort` 是稳定排序。它先完成全部可能失败的临时分配，再改变序列；分配失败
返回 `-1/ENOMEM` 且序列不变。排序后重建平衡树并使迭代器失效。

`insert_sorted` 把新值插入现有等价元素之后，保持稳定次序；成功后通过可选
index 输出位置。调用方负责保证序列已按相同比较器排序。上下界始终成功写出
`[0, size]` 中的插入位置；lower bound 是首个不小于查询值的位置，upper
bound 是首个大于查询值的位置。

## 6. 错误、所有权和线程

- 无效对象、空的必需输出、空比较器、越界修改和不兼容析构策略返回
  `-1/EINVAL`，或对 bool 查询返回 false 并设置 `errno = EINVAL`。
- 需要分配的操作失败返回 `-1` 并保留分配器设置的 `errno`。
- 输出只在操作成功且契约明确取得值时写入。
- 析构回调在结构和版本提交后调用，不得重入当前序列。
- API 不承诺线程安全；同一实例的并发访问由调用方同步。

## 7. 文件与集成边界

- `src/core/sequence.h/.c`：公开基础、区间和排序 API。
- `src/core/sequence-private.h`：隐式 AVL 节点、版本及内部操作，不安装。
- `src/core/sequence-iterator.h/.c`：公开不透明游标。
- `tests/test-sequence.c`：基础语义、树不变量、模型、区间和排序。
- `tests/test-sequence-iterator.c`：定位、边界、失效和迭代修改。
- `examples/sequence.c`：拥有型任务序列、区间移动与遍历示例。

构建、聚合头、安装、独立头、C++ 消费和精确导出沿用现有 core 模式，同时
生成静态库与动态库。本子项目不引入第三方依赖。

## 8. 验证与风险

- TDD 先观察缺失接口或行为失败，再写最小实现。
- 确定性随机参考数组覆盖插入、替换、删除、偷取、交换和区间移动。
- 每次结构修改后检查父指针、缓存高度、子树大小、平衡因子、根和遍历数量。
- 验证分配失败原子性、析构次数、同地址替换和不兼容序列移动拒绝。
- 验证稳定排序、重复元素上下界、有序插入和迭代器双向恢复。
- 运行静态/动态、独立头、聚合头、C++、安装消费、精确导出、格式、静态
  扫描以及完整 ASan/UBSan/LSan。
- Linux 是当前运行验证平台；Windows、macOS 和 Android 保持未验证标记。

路由级别为 L3，风险标签为
`public-contract,memory,lifecycle,performance-critical`。最小修改边界仅包含
上述新增文件，以及必要的 core 构建、安装、聚合头、导出、示例和文档接线；
不修改既有容器实现，不新增依赖。
