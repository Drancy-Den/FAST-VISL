#ifndef FAST_SP_FENWICK_TREE_H
#define FAST_SP_FENWICK_TREE_H

#include <vector>
#include <algorithm>

namespace fast_sp {

/**
 * @brief 支持前缀最大值查询的Fenwick树（树状数组）
 *
 * 用于FAST-SP算法中的O(n log n)时间最长公共子序列计算。
 * 支持两种操作：
 * - query(k): 查询区间[1, k]中的最大值
 * - update(k, val): 将位置k的值更新为max(当前值, val)
 *
 * 这是论文第3.2节中描述的数据结构的实现。
 */
class FenwickTree {
public:
    /// 构造一个大小为n的Fenwick树
    explicit FenwickTree(int n) : size_(n), tree_(n + 1, 0.0) {}

    /// 查询前缀[1, k]中的最大值，O(log n)
    double query(int k) const {
        if (k <= 0) return 0.0;
        if (k > size_) k = size_;
        double result = 0.0;
        while (k > 0) {
            result = (result > tree_[k]) ? result : tree_[k];
            k -= k & -k;  // 移除最低位的1
        }
        return result;
    }

    /// 将位置k的值更新为max(tree[k], val)，O(log n)
    void update(int k, double val) {
        while (k <= size_) {
            if (val > tree_[k]) tree_[k] = val;
            k += k & -k;  // 加上最低位的1
        }
    }

    /// 清空树，将所有值重置为0
    void clear() { std::fill(tree_.begin(), tree_.end(), 0.0); }

    /// 获取树的大小
    int size() const { return size_; }

private:
    int size_;
    std::vector<double> tree_;  ///< 树状数组，1-indexed
};

} // namespace fast_sp

#endif // FAST_SP_FENWICK_TREE_H
