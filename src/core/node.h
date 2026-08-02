#ifndef CLIB_NODE_H
#define CLIB_NODE_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CNode CNode;
/* NOLINTEND(bugprone-reserved-identifier) */

typedef enum
{
    C_NODE_TRAVERSE_PRE_ORDER,
    C_NODE_TRAVERSE_POST_ORDER,
    C_NODE_TRAVERSE_IN_ORDER,
    C_NODE_TRAVERSE_LEVEL_ORDER
} CNodeTraverseType;

typedef enum
{
    C_NODE_TRAVERSE_LEAVES = 1u << 0,
    C_NODE_TRAVERSE_NON_LEAVES = 1u << 1,
    C_NODE_TRAVERSE_ALL = C_NODE_TRAVERSE_LEAVES | C_NODE_TRAVERSE_NON_LEAVES
} CNodeTraverseFlags;

typedef bool (*CNodeTraverseFunc) (CNode* node, void* userData);
typedef void (*CNodeForeachFunc) (CNode* node, void* userData);

/** @brief 创建拥有型节点。 */
C_API CNode* c_node_new (void* data, CDestroyNotify destroy);
/** @brief 销毁节点及其子树。 */
C_API void c_node_free (CNode* node);
/** @brief 获取节点数据。 */
C_API bool c_node_data (const CNode* node, void** data);
/** @brief 替换节点数据并销毁旧数据。 */
C_API int c_node_set_data (CNode* node, void* data, CDestroyNotify destroy);
/** @brief 获取节点父节点。 */
C_API CNode* c_node_parent (const CNode* node);
/** @brief 获取节点所在树的根节点。 */
C_API CNode* c_node_root (CNode* node);
/** @brief 获取首个子节点。 */
C_API CNode* c_node_first_child (CNode* node);
/** @brief 获取下一个兄弟节点。 */
C_API CNode* c_node_next (CNode* node);
/** @brief 获取上一个兄弟节点。 */
C_API CNode* c_node_previous (CNode* node);
/** @brief 将 detached 节点插入指定子节点位置。 */
C_API int c_node_insert (CNode* parent, size_t position, CNode* node);
/** @brief 将 detached 节点追加到子节点末尾。 */
C_API int c_node_append (CNode* parent, CNode* node);
/** @brief 将 detached 节点插入子节点开头。 */
C_API int c_node_prepend (CNode* parent, CNode* node);
/** @brief 从父节点摘链但不销毁。 */
C_API int c_node_unlink (CNode* node);
/** @brief 获取直接子节点数。 */
C_API size_t c_node_n_children (const CNode* node);
/** @brief 获取指定序号的直接子节点。 */
C_API CNode* c_node_nth_child (CNode* node, size_t index);
/** @brief 获取节点在父节点中的位置。 */
C_API size_t c_node_child_position (const CNode* node);
/** @brief 判断 ancestor 是否为 node 的祖先。 */
C_API bool c_node_is_ancestor (const CNode* ancestor, const CNode* node);
/** @brief 获取节点深度，根节点深度为 0。 */
C_API size_t c_node_depth (const CNode* node);
/** @brief 统计节点及其子树中符合过滤条件的节点数。 */
C_API size_t c_node_n_nodes (const CNode* node, CNodeTraverseFlags flags);
/** @brief 获取节点及其子树的最大深度。 */
C_API size_t c_node_max_depth (const CNode* node);
/** @brief 按指定顺序遍历节点及其子树。 */
C_API int c_node_traverse (CNode* root, CNodeTraverseType order, CNodeTraverseFlags flags, size_t maxDepth,
                           CNodeTraverseFunc visit, void* userData);
/** @brief 浅复制节点结构并借用原数据。 */
C_API CNode* c_node_copy (const CNode* node);
/**
 * @brief 深复制节点结构及其数据。
 * @note 复制回调返回的数据由复制节点接管，并使用来源节点的析构回调释放；
 *       回调必须返回与该析构回调兼容的结果。
 */
C_API CNode* c_node_copy_deep (const CNode* node, CCopyFunc copy, void* userData);

C_END_EXTERN_C

#endif
