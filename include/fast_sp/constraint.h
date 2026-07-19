#ifndef FAST_SP_CONSTRAINT_H
#define FAST_SP_CONSTRAINT_H

#include "sequence_pair.h"
#include "block.h"
#include <vector>
#include <cmath>

namespace fast_sp {

/// 布局约束类型（论文第4节）
enum class ConstraintType {
    LEFT_OF,       ///< 模块a必须在模块b的左边
    RIGHT_OF,      ///< 模块a必须在模块b的右边
    ABOVE,         ///< 模块a必须在模块b的上方
    BELOW,         ///< 模块a必须在模块b的下方
    ALIGN_LEFT,    ///< 左边界对齐
    ALIGN_RIGHT,   ///< 右边界对齐
    ALIGN_BOTTOM,  ///< 下边界对齐
    ALIGN_TOP,     ///< 上边界对齐
    FIXED_X,       ///< 固定X坐标
    FIXED_Y,       ///< 固定Y坐标
};

/// 布局约束结构体
struct Constraint {
    ConstraintType type;
    int block_a;      ///< 第一个模块索引
    int block_b;      ///< 第二个模块索引（-1表示不需要）
    double value;     ///< 约束值（用于固定坐标）

    Constraint(ConstraintType t, int a, int b = -1, double v = 0.0)
        : type(t), block_a(a), block_b(b), value(v) {}

    /// 检查序列对是否满足此拓扑约束
    bool check_topology(const SequencePair& sp) const {
        switch (type) {
            case ConstraintType::LEFT_OF:
                return sp.is_left_of(block_a, block_b);
            case ConstraintType::ABOVE:
                return sp.is_above(block_a, block_b);
            case ConstraintType::RIGHT_OF:
                return sp.is_left_of(block_b, block_a);
            case ConstraintType::BELOW:
                return sp.is_above(block_b, block_a);
            default:
                return true;  // 非拓扑约束暂不检查
        }
    }
};

/**
 * @brief 约束检查器
 *
 * 管理并检查序列对是否满足所有布局约束。
 * 对应论文第4.3节"可行序列对"的概念。
 */
class ConstraintChecker {
public:
    /// 添加约束
    void add_constraint(const Constraint& c) { constraints_.push_back(c); }

    /// 添加"左边"约束
    void add_left_of(int a, int b) {
        constraints_.emplace_back(ConstraintType::LEFT_OF, a, b);
    }

    /// 添加"上方"约束
    void add_above(int a, int b) {
        constraints_.emplace_back(ConstraintType::ABOVE, a, b);
    }

    /// 检查序列对是否满足所有拓扑约束（论文第4.3节）
    bool check_topology(const SequencePair& sp) const {
        for (const auto& c : constraints_) {
            if (!c.check_topology(sp)) return false;
        }
        return true;
    }

    /// 检查坐标级约束（评估后调用）
    bool check_coordinates(const std::vector<Block>& blocks, double tol = 1e-6) const {
        for (const auto& c : constraints_) {
            const auto& a = blocks[c.block_a];
            switch (c.type) {
                case ConstraintType::ALIGN_LEFT:
                    if (c.block_b >= 0 && std::abs(a.x - blocks[c.block_b].x) > tol) return false;
                    break;
                case ConstraintType::FIXED_X:
                    if (std::abs(a.x - c.value) > tol) return false;
                    break;
                case ConstraintType::FIXED_Y:
                    if (std::abs(a.y - c.value) > tol) return false;
                    break;
                default: break;
            }
        }
        return true;
    }

    size_t count() const { return constraints_.size(); }
    const std::vector<Constraint>& constraints() const { return constraints_; }

private:
    std::vector<Constraint> constraints_;
};

} // namespace fast_sp

#endif // FAST_SP_CONSTRAINT_H
