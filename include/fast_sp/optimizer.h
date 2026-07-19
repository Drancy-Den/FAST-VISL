#ifndef FAST_SP_OPTIMIZER_H
#define FAST_SP_OPTIMIZER_H

#include "sequence_pair.h"
#include "block.h"
#include "fast_evaluator.h"
#include "constraint.h"
#include <random>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <cmath>

namespace fast_sp {

/// 模拟退火参数配置
struct AnnealingParams {
    double initial_temp = 1000.0;    ///< 初始温度
    double final_temp = 0.01;        ///< 终止温度
    double cooling_rate = 0.95;      ///< 冷却速率 α
    int moves_per_temp = 100;        ///< 每个温度下的扰动次数
    double alpha = 1.0;              ///< 面积权重
    double beta = 0.5;               ///< 线长权重
    int random_seed = 42;            ///< 随机种子
    bool verbose = true;             ///< 是否输出详细日志
};

/// 模拟退火优化结果
struct OptimizationResult {
    SequencePair best_sp;        ///< 最优序列对
    double best_cost;            ///< 最优代价
    double best_area;            ///< 最优面积
    double best_wirelength;      ///< 最优线长
    double final_temp;           ///< 最终温度
    int total_iterations;        ///< 总迭代次数
    double elapsed_time_ms;      ///< 运行时间（毫秒）
};

/**
 * @brief 基于模拟退火的FAST-SP布图规划优化器
 *
 * 使用模拟退火算法搜索最优序列对，每次迭代使用
 * FAST-SP快速评估算法（O(n log n)）计算代价。
 *
 * 扰动操作：
 * M1: 交换Γ₊中的两个模块
 * M2: 交换Γ₋中的两个模块
 * M3: 同时交换两个序列中的两个模块
 * M4: 旋转一个模块（交换宽和高）
 */
class Optimizer {
public:
    Optimizer(std::vector<Block>& blocks, std::vector<Net>& nets,
              const AnnealingParams& params = AnnealingParams())
        : blocks_(blocks), nets_(nets), params_(params),
          evaluator_(&blocks_, &nets_),
          rng_(params.random_seed) {}

    /// 设置约束检查器
    void set_constraints(const ConstraintChecker* checker) {
        constraint_checker_ = checker;
    }

    /**
     * @brief 运行模拟退火优化
     * @return 优化结果
     */
    OptimizationResult optimize() {
        auto start_time = std::chrono::high_resolution_clock::now();

        int n = static_cast<int>(blocks_.size());
        SequencePair current_sp(n);
        current_sp.shuffle(rng_);

        // 确保初始解满足约束
        int max_attempts = 1000;
        while (constraint_checker_ && !constraint_checker_->check_topology(current_sp)) {
            current_sp.shuffle(rng_);
            if (--max_attempts <= 0) break;
        }

        double cur_cost = evaluator_.compute_cost(current_sp, params_.alpha, params_.beta);
        double cur_area = evaluator_.compute_area();
        double cur_wl = evaluator_.compute_wirelength();

        // 记录最优解
        SequencePair best_sp = current_sp;
        double best_cost = cur_cost;
        double best_area = cur_area;
        double best_wl = cur_wl;

        double T = params_.initial_temp;
        int iteration = 0;
        int accepted = 0;

        std::uniform_int_distribution<int> idx_dist(0, n - 1);
        std::uniform_int_distribution<int> move_dist(0, 9);
        std::uniform_real_distribution<double> prob_dist(0.0, 1.0);

        // 模拟退火主循环
        while (T > params_.final_temp) {
            for (int m = 0; m < params_.moves_per_temp; ++m) {
                ++iteration;

                // 创建新解（拷贝当前序列对）
                SequencePair new_sp = current_sp;
                int move_type = move_dist(rng_);
                int rotated_idx = -1;

                if (move_type < 3) {
                    // M1: 交换Γ₊中的两个模块 (30%)
                    int i = idx_dist(rng_), j = idx_dist(rng_);
                    new_sp.swap_in_plus(i, j);
                } else if (move_type < 6) {
                    // M2: 交换Γ₋中的两个模块 (30%)
                    int i = idx_dist(rng_), j = idx_dist(rng_);
                    new_sp.swap_in_minus(i, j);
                } else if (move_type < 8) {
                    // M3: 同时交换两个序列 (20%)
                    int i = idx_dist(rng_), j = idx_dist(rng_);
                    new_sp.swap_in_both(i, j);
                } else {
                    // M4: 旋转一个模块 (20%)
                    rotated_idx = idx_dist(rng_);
                    if (!blocks_[rotated_idx].is_fixed) {
                        std::swap(blocks_[rotated_idx].width, blocks_[rotated_idx].height);
                    }
                }

                // 检查拓扑约束
                if (constraint_checker_ && !constraint_checker_->check_topology(new_sp)) {
                    // 恢复M4旋转
                    if (rotated_idx >= 0 && !blocks_[rotated_idx].is_fixed) {
                        std::swap(blocks_[rotated_idx].width, blocks_[rotated_idx].height);
                    }
                    continue;
                }

                // FAST-SP快速评估
                double new_cost = evaluator_.compute_cost(new_sp, params_.alpha, params_.beta);

                // 接受判断
                double delta = new_cost - cur_cost;
                bool accept = (delta <= 0) || (prob_dist(rng_) < std::exp(-delta / T));

                if (accept) {
                    current_sp = new_sp;
                    cur_cost = new_cost;
                    cur_area = evaluator_.compute_area();
                    cur_wl = evaluator_.compute_wirelength();
                    ++accepted;

                    // 更新最优解
                    if (new_cost < best_cost) {
                        best_sp = new_sp;
                        best_cost = new_cost;
                        best_area = cur_area;
                        best_wl = cur_wl;
                    }
                } else if (rotated_idx >= 0 && !blocks_[rotated_idx].is_fixed) {
                    // 恢复旋转
                    std::swap(blocks_[rotated_idx].width, blocks_[rotated_idx].height);
                }
            }

            // 降温
            T *= params_.cooling_rate;

            if (params_.verbose) {
                std::cout << "温度: " << std::setw(10) << std::fixed << std::setprecision(4) << T
                          << "  当前代价: " << std::setw(12) << cur_cost
                          << "  最优代价: " << std::setw(12) << best_cost
                          << "  接受率: " << std::setw(5) << std::setprecision(1)
                          << (100.0 * accepted / params_.moves_per_temp) << "%"
                          << std::endl;
                accepted = 0;
            }
        }

        // 使用最优序列对进行最终评估
        evaluator_.evaluate(best_sp);

        auto end_time = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        return { best_sp, best_cost, best_area, best_wl, T, iteration, elapsed };
    }

private:
    std::vector<Block>& blocks_;
    std::vector<Net>& nets_;
    AnnealingParams params_;
    FastEvaluator evaluator_;
    std::mt19937 rng_;
    const ConstraintChecker* constraint_checker_ = nullptr;
};

} // namespace fast_sp

#endif // FAST_SP_OPTIMIZER_H
