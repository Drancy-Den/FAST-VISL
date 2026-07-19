#ifndef FAST_SP_FAST_EVALUATOR_H
#define FAST_SP_FAST_EVALUATOR_H

#include "sequence_pair.h"
#include "block.h"
#include "fenwick_tree.h"
#include <vector>
#include <cmath>
#include <limits>

namespace fast_sp {

/**
 * @brief FAST-SP快速评估器
 *
 * 在O(n log n)时间内从序列对计算所有模块的X和Y坐标。
 *
 * 核心思想（论文第3节）：
 * - X坐标通过计算加权最长公共子序列(LCS)得到
 * - Y坐标通过反转Γ₋后使用相同的加权LCS算法计算
 * - 使用Fenwick树（树状数组）实现O(n log n)复杂度的最大值查询和更新
 *
 * 算法流程：
 * 1. 计算每个模块在Γ₋中的位置
 * 2. 按Γ₊顺序遍历模块
 * 3. 对每个模块，查询Fenwick树中Γ₋位置更小的模块中的最大x+width值
 * 4. 该值为当前模块的x坐标
 * 5. 将x+width更新到Fenwick树的对应位置
 */
class FastEvaluator {
public:
    /// @brief 构造函数
    /// @param blocks 模块列表指针
    /// @param nets   线网列表指针（可选）
    FastEvaluator(std::vector<Block>* blocks, std::vector<Net>* nets = nullptr)
        : blocks_(blocks), nets_(nets) {}

    /**
     * @brief 根据序列对计算所有模块的坐标位置
     *
     * 这是论文算法的核心实现，总时间复杂度为O(n log n)。
     * @param sp 序列对
     */
    void evaluate(const SequencePair& sp) {
        compute_x_coordinates(sp);
        compute_y_coordinates(sp);
    }

    /// 计算当前布局的边界框面积
    double compute_area() const {
        if (!blocks_ || blocks_->empty()) return 0.0;
        double max_x = 0.0, max_y = 0.0;
        for (const auto& b : *blocks_) {
            if (b.is_dummy) continue;
            if (b.right() > max_x) max_x = b.right();
            if (b.top() > max_y) max_y = b.top();
        }
        return max_x * max_y;
    }

    /// 计算当前布局的总线长（半周长线长模型 HPWL）
    double compute_wirelength() const {
        if (!nets_ || !blocks_) return 0.0;
        double total_wl = 0.0;
        for (const auto& net : *nets_) {
            if (net.block_indices.empty()) continue;
            double min_x = 1e100, max_x = -1e100;
            double min_y = 1e100, max_y = -1e100;
            for (int idx : net.block_indices) {
                if (idx < 0 || idx >= static_cast<int>(blocks_->size())) continue;
                const auto& b = (*blocks_)[idx];
                double cx = b.center_x(), cy = b.center_y();
                if (cx < min_x) min_x = cx;
                if (cx > max_x) max_x = cx;
                if (cy < min_y) min_y = cy;
                if (cy > max_y) max_y = cy;
            }
            total_wl += net.weight * ((max_x - min_x) + (max_y - min_y));
        }
        return total_wl;
    }

    /**
     * @brief 计算统一代价函数（论文第4.5节）
     * cost = α * 面积 + β * 总线长
     */
    double compute_cost(const SequencePair& sp, double alpha, double beta) {
        evaluate(sp);
        return alpha * compute_area() + beta * compute_wirelength();
    }

    /// 获取芯片宽度
    double get_chip_width() const {
        if (!blocks_ || blocks_->empty()) return 0.0;
        double max_x = 0.0;
        for (const auto& b : *blocks_) {
            if (!b.is_dummy && b.right() > max_x) max_x = b.right();
        }
        return max_x;
    }

    /// 获取芯片高度
    double get_chip_height() const {
        if (!blocks_ || blocks_->empty()) return 0.0;
        double max_y = 0.0;
        for (const auto& b : *blocks_) {
            if (!b.is_dummy && b.top() > max_y) max_y = b.top();
        }
        return max_y;
    }

private:
    std::vector<Block>* blocks_;
    std::vector<Net>* nets_;

    /**
     * @brief 计算所有模块的X坐标（水平位置），O(n log n)
     *
     * 算法：对每个在Γ₊中出现的模块b，
     * - 找到所有在Γ₊和Γ₋中都出现在b之前的模块（即在b左边的模块）
     * - b的X坐标 = max{这些模块的右边界x坐标}
     * - 然后用b的右边界更新数据结构
     */
    void compute_x_coordinates(const SequencePair& sp) {
        int n = sp.size();
        FenwickTree ft(n);

        for (int i = 0; i < n; ++i) {
            int b = sp.gamma_plus()[i];
            int p = sp.pos_in_minus(b);  // 模块b在Γ₋中的位置（0-indexed）

            // 查询Fenwick树：Γ₋位置 < p 的已处理模块中的最大右边界
            // p是0-indexed，FT.query(p)查询前p个位置（即位置0..p-1）
            double max_left = ft.query(p);

            // 设置模块b的X坐标为左边界最大值
            (*blocks_)[b].x = max_left;

            // 更新Fenwick树：在位置p+1存入b的右边界
            double right_edge = max_left + (*blocks_)[b].width;
            ft.update(p + 1, right_edge);
        }
    }

    /**
     * @brief 计算所有模块的Y坐标（垂直位置），O(n log n)
     *
     * 模块a在模块b上方 ⇔ a在Γ₊中在b之前 且 a在Γ₋中在b之后
     * 等价于：a在Γ₊中在b之前 且 a在反转Γ₋中在b之前
     */
    void compute_y_coordinates(const SequencePair& sp) {
        int n = sp.size();
        FenwickTree ft(n);

        for (int i = 0; i < n; ++i) {
            int b = sp.gamma_plus()[i];
            // 使用反转Γ₋中的位置
            int p_rev = sp.pos_in_reversed_minus(b);

            double max_below = ft.query(p_rev);

            (*blocks_)[b].y = max_below;

            double top_edge = max_below + (*blocks_)[b].height;
            ft.update(p_rev + 1, top_edge);
        }
    }
};

} // namespace fast_sp

#endif // FAST_SP_FAST_EVALUATOR_H
