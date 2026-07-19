#ifndef FAST_SP_SEQUENCE_PAIR_H
#define FAST_SP_SEQUENCE_PAIR_H

#include <vector>
#include <algorithm>
#include <random>
#include <cassert>

namespace fast_sp {

/**
 * @brief 序列对(Sequence Pair)数据结构
 *
 * 序列对是VLSI布图规划中的一种拓扑表示方法，由两个模块排列组成：
 * - Γ₊ (gamma_plus):  正序列
 * - Γ₋ (gamma_minus): 负序列
 *
 * 对于任意两个模块a和b：
 * - a在Γ₊和Γ₋中都出现在b之前 → a在b的左边
 * - a在Γ₊中在b之前，在Γ₋中在b之后 → a在b的上方
 * - a在Γ₊和Γ₋中都出现在b之后 → a在b的右边
 * - a在Γ₊中在b之后，在Γ₋中在b之前 → a在b的下方
 *
 * 参考论文：FAST-SP: A Fast Algorithm for Block Placement Based on Sequence Pair
 *          Xiaoping Tang and D.F. Wong, ASP-DAC 2001
 */
class SequencePair {
public:
    /// 构造一个大小为n的序列对（初始化为恒等排列）
    explicit SequencePair(int n) : n_(n), gamma_plus_(n), gamma_minus_(n) {
        for (int i = 0; i < n; ++i) {
            gamma_plus_[i] = i;
            gamma_minus_[i] = i;
        }
    }

    /// 用给定的两个序列构造序列对
    SequencePair(const std::vector<int>& gp, const std::vector<int>& gm)
        : n_(static_cast<int>(gp.size())), gamma_plus_(gp), gamma_minus_(gm) {
        assert(gp.size() == gm.size());
    }

    /// 获取模块数量
    int size() const { return n_; }

    /// 获取正序列Γ₊
    const std::vector<int>& gamma_plus() const { return gamma_plus_; }

    /// 获取负序列Γ₋
    const std::vector<int>& gamma_minus() const { return gamma_minus_; }

    /// 随机打乱序列对
    template<typename RNG>
    void shuffle(RNG& rng) {
        std::shuffle(gamma_plus_.begin(), gamma_plus_.end(), rng);
        std::shuffle(gamma_minus_.begin(), gamma_minus_.end(), rng);
    }

    /// 交换正序列Γ₊中位置i和j的模块（扰动操作M1）
    void swap_in_plus(int i, int j) {
        assert(i >= 0 && i < n_ && j >= 0 && j < n_);
        std::swap(gamma_plus_[i], gamma_plus_[j]);
    }

    /// 交换负序列Γ₋中位置i和j的模块（扰动操作M2）
    void swap_in_minus(int i, int j) {
        assert(i >= 0 && i < n_ && j >= 0 && j < n_);
        std::swap(gamma_minus_[i], gamma_minus_[j]);
    }

    /// 同时在两个序列中交换位置i和j的模块（扰动操作M3）
    void swap_in_both(int i, int j) {
        swap_in_plus(i, j);
        swap_in_minus(i, j);
    }

    /// 获取模块b在Γ₋中的位置（0-indexed）
    int pos_in_minus(int b) const {
        ensure_minus_positions();
        return pos_in_minus_[b];
    }

    /// 获取反向Γ₋序列中模块b的位置（用于计算Y坐标）
    int pos_in_reversed_minus(int b) const {
        return n_ - 1 - pos_in_minus(b);
    }

    /// 判断模块a是否在模块b的左边
    bool is_left_of(int a, int b) const {
        ensure_plus_positions();
        ensure_minus_positions();
        return pos_in_plus_[a] < pos_in_plus_[b] && pos_in_minus_[a] < pos_in_minus_[b];
    }

    /// 判断模块a是否在模块b的上方
    bool is_above(int a, int b) const {
        ensure_plus_positions();
        ensure_minus_positions();
        return pos_in_plus_[a] < pos_in_plus_[b] && pos_in_minus_[a] > pos_in_minus_[b];
    }

    /// 检查序列对是否合法
    bool is_valid() const {
        std::vector<bool> seen(n_, false);
        for (int v : gamma_plus_) {
            if (v < 0 || v >= n_ || seen[v]) return false;
            seen[v] = true;
        }
        std::fill(seen.begin(), seen.end(), false);
        for (int v : gamma_minus_) {
            if (v < 0 || v >= n_ || seen[v]) return false;
            seen[v] = true;
        }
        return true;
    }

private:
    int n_;
    std::vector<int> gamma_plus_;
    std::vector<int> gamma_minus_;

    // 惰性计算的位置缓存
    mutable std::vector<int> pos_in_plus_;
    mutable std::vector<int> pos_in_minus_;
    mutable bool plus_valid_ = false;
    mutable bool minus_valid_ = false;

    void ensure_plus_positions() const {
        if (!plus_valid_) {
            pos_in_plus_.resize(n_);
            for (int i = 0; i < n_; ++i) pos_in_plus_[gamma_plus_[i]] = i;
            plus_valid_ = true;
        }
    }

    void ensure_minus_positions() const {
        if (!minus_valid_) {
            pos_in_minus_.resize(n_);
            for (int i = 0; i < n_; ++i) pos_in_minus_[gamma_minus_[i]] = i;
            minus_valid_ = true;
        }
    }
};

} // namespace fast_sp

#endif // FAST_SP_SEQUENCE_PAIR_H
