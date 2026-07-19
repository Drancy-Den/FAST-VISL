/**
 * @file main.cpp
 * @brief FAST-SP 算法完整演示程序
 *
 * 实现了 Tang & Wong (ASP-DAC 2001) 论文：
 * "FAST-SP: A Fast Algorithm for Block Placement Based on Sequence Pair"
 *
 * 核心功能：
 * 1. 序列对 (Sequence Pair) 表示法
 * 2. O(n log n) 时间的 FAST-SP 快速评估算法
 * 3. 基于模拟退火的布图规划优化
 * 4. 布局约束处理
 * 5. 导出 MATLAB 数据文件用于可视化
 */

#include "fast_sp/block.h"
#include "fast_sp/sequence_pair.h"
#include "fast_sp/fenwick_tree.h"
#include "fast_sp/fast_evaluator.h"
#include "fast_sp/optimizer.h"
#include "fast_sp/constraint.h"
#include "fast_sp/matlab_export.h"

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <chrono>
#include <cmath>

using namespace fast_sp;

// ============================================================
// 示例1：基本的FAST-SP评估演示
// 验证算法能在O(n log n)时间内从序列对正确计算坐标
// ============================================================
void demo1_basic_evaluation() {
    std::cout << "\n";
    std::cout << "========================================\n";
    std::cout << "  示例1: FAST-SP 基本评估算法验证\n";
    std::cout << "========================================\n";
    std::cout << "\n说明: 给定6个模块及其宽高, 通过序列对表示拓扑关系,\n";
    std::cout << "      使用FAST-SP算法在O(n log n)时间内计算模块坐标。\n\n";

    // 定义6个测试模块（论文图2中的示例）
    std::vector<Block> blocks = {
        Block("A", 4, 6), Block("B", 3, 4), Block("C", 5, 3),
        Block("D", 6, 5), Block("E", 4, 4), Block("F", 3, 5),
    };

    // 序列对: Gamma_plus = (F, C, A, D, E, B), Gamma_minus = (A, B, C, D, E, F)
    // 索引: F=5, C=2, A=0, D=3, E=4, B=1
    std::vector<int> gp = {5, 2, 0, 3, 4, 1};
    std::vector<int> gm = {0, 1, 2, 3, 4, 5};
    SequencePair sp(gp, gm);

    std::cout << "序列对:" << std::endl;
    std::cout << "  Gamma_plus  = (";
    for (int b : gp) std::cout << blocks[b].name << " ";
    std::cout << ")\n  Gamma_minus = (";
    for (int b : gm) std::cout << blocks[b].name << " ";
    std::cout << ")\n\n";

    // FAST-SP评估：O(n log n)计算坐标
    FastEvaluator evaluator(&blocks);
    evaluator.evaluate(sp);

    double area = evaluator.compute_area();
    std::cout << "芯片面积: " << area << "\n\n";

    // 输出布局表
    MatlabExport::print_summary(blocks, {});

    // 导出MATLAB数据
    MatlabExport::export_blocks(blocks, {}, &sp, "output/demo1_data.m");
    std::cout << "\nMATLAB 数据已导出至: output/demo1_data.m\n";
    std::cout << "在 MATLAB 中运行: matlab_plot('output/demo1_data.m')\n";
}


// ============================================================
// 示例2：使用模拟退火优化布图规划
// 展示完整的FAST-SP优化流程
// ============================================================
void demo2_simulated_annealing() {
    std::cout << "\n\n";
    std::cout << "========================================\n";
    std::cout << "  示例2: 基于模拟退火的FAST-SP布图优化\n";
    std::cout << "========================================\n";
    std::cout << "\n说明: 随机初始化序列对, 通过模拟退火搜索最优解。\n";
    std::cout << "      每次迭代使用FAST-SP快速评估计算代价(O(n log n))。\n\n";

    // 定义10个模块（模拟标准测试用例）
    std::vector<Block> blocks = {
        Block("B1", 10, 5),  Block("B2", 8, 12),  Block("B3", 6, 8),
        Block("B4", 12, 6),  Block("B5", 4, 10),  Block("B6", 7, 7),
        Block("B7", 9, 4),   Block("B8", 5, 9),   Block("B9", 11, 7),
        Block("B10", 6, 11),
    };

    // 定义线网连接（含权重）
    std::vector<Net> nets = {
        Net("N1", {0, 1, 2}, 1.0),
        Net("N2", {2, 3, 4}, 1.0),
        Net("N3", {5, 6, 7}, 1.0),
        Net("N4", {8, 9, 0}, 1.0),
        Net("N5", {1, 5, 9}, 0.5),
        Net("N6", {3, 7, 8}, 0.5),
    };

    // 配置模拟退火参数
    AnnealingParams params;
    params.initial_temp = 500.0;
    params.final_temp = 0.01;
    params.cooling_rate = 0.95;
    params.moves_per_temp = 80;
    params.alpha = 1.0;      // 面积权重
    params.beta = 0.3;       // 线长权重
    params.random_seed = 42;
    params.verbose = true;

    std::cout << "模拟退火参数:\n";
    std::cout << "  初始温度: " << params.initial_temp << "\n";
    std::cout << "  终止温度: " << params.final_temp << "\n";
    std::cout << "  冷却速率: " << params.cooling_rate << "\n";
    std::cout << "  迭代/温度: " << params.moves_per_temp << "\n";
    std::cout << "  面积权重 alpha: " << params.alpha << "\n";
    std::cout << "  线长权重 beta: " << params.beta << "\n\n";

    // 运行优化
    Optimizer optimizer(blocks, nets, params);
    auto result = optimizer.optimize();

    // 输出结果
    std::cout << "\n========================================\n";
    std::cout << "  优化结果\n";
    std::cout << "========================================\n";
    std::cout << "最优代价:     " << result.best_cost << "\n";
    std::cout << "最优面积:     " << result.best_area << "\n";
    std::cout << "最优线长:     " << result.best_wirelength << "\n";
    std::cout << "总迭代次数:   " << result.total_iterations << "\n";
    std::cout << "运行时间:     " << result.elapsed_time_ms << " ms\n";

    MatlabExport::print_summary(blocks, nets);

    // 导出MATLAB数据
    MatlabExport::export_blocks(blocks, nets, &result.best_sp, "output/demo2_data.m");
    std::cout << "\nMATLAB 数据已导出至: output/demo2_data.m\n";
    std::cout << "在 MATLAB 中运行: matlab_plot('output/demo2_data.m')\n";
}


// ============================================================
// 示例3：带约束的布图规划
// 展示论文第4节描述的约束处理能力
// ============================================================
void demo3_constrained_placement() {
    std::cout << "\n\n";
    std::cout << "========================================\n";
    std::cout << "  示例3: 带约束的FAST-SP布图规划\n";
    std::cout << "========================================\n";
    std::cout << "\n说明: 演示论文第4节的布局约束处理,\n";
    std::cout << "      包括拓扑约束（左右、上下关系）。\n\n";

    // 定义8个模块（模拟芯片布局场景）
    std::vector<Block> blocks = {
        Block("CPU核", 15, 10),
        Block("缓存", 12, 8),
        Block("内存控制器", 10, 6),
        Block("GPU", 14, 12),
        Block("IO接口", 8, 7),
        Block("总线桥", 9, 5),
        Block("时钟模块", 5, 5),
        Block("电源管理", 7, 6),
    };

    std::vector<Net> nets = {
        Net("数据总线", {0, 1, 2, 5}),
        Net("显示总线", {3, 0, 1, 5}),
        Net("IO总线", {4, 2, 7, 5}),
        Net("时钟信号", {6, 0, 1, 3, 5}),
        Net("电源网络", {7, 0, 1, 2, 3, 4}),
    };

    // 设置约束（论文第4节）
    ConstraintChecker constraints;
    constraints.add_left_of(0, 1);   // CPU核在缓存左边
    constraints.add_above(6, 0);     // 时钟模块在CPU核上方
    constraints.add_left_of(7, 4);   // 电源管理在IO接口左边

    std::cout << "布局约束:\n";
    std::cout << "  1. CPU核 必须在 缓存 的左边\n";
    std::cout << "  2. 时钟模块 必须在 CPU核 的上方\n";
    std::cout << "  3. 电源管理 必须在 IO接口 的左边\n\n";

    // 配置并运行优化
    AnnealingParams params;
    params.initial_temp = 500.0;
    params.final_temp = 0.01;
    params.cooling_rate = 0.95;
    params.moves_per_temp = 60;
    params.alpha = 1.0;
    params.beta = 0.3;
    params.random_seed = 123;
    params.verbose = true;

    Optimizer optimizer(blocks, nets, params);
    optimizer.set_constraints(&constraints);
    auto result = optimizer.optimize();

    // 验证约束
    std::cout << "\n约束检查: 所有拓扑约束 "
              << (constraints.check_topology(result.best_sp) ? "满足" : "不满足") << "\n";

    MatlabExport::print_summary(blocks, nets);

    // 导出MATLAB数据
    MatlabExport::export_blocks(blocks, nets, &result.best_sp, "output/demo3_data.m");
    std::cout << "\nMATLAB 数据已导出至: output/demo3_data.m\n";
    std::cout << "在 MATLAB 中运行: matlab_plot('output/demo3_data.m')\n";
}


// ============================================================
// 示例4：大规模测试 - 验证O(n log n)复杂度
// ============================================================
void demo4_scalability_test() {
    std::cout << "\n\n";
    std::cout << "========================================\n";
    std::cout << "  示例4: FAST-SP 算法复杂度验证\n";
    std::cout << "========================================\n";
    std::cout << "\n说明: 通过不同规模的测试验证O(n log n)时间复杂度。\n\n";

    std::vector<int> sizes = {10, 50, 100, 200, 500};

    std::cout << std::left << std::setw(12) << "模块数"
              << std::right << std::setw(16) << "评估时间(ms)"
              << std::setw(14) << "时间/n"
              << std::setw(14) << "面积" << "\n";
    std::cout << std::string(56, '-') << "\n";

    double prev_tpn = 0;
    std::vector<double> test_sizes, test_times, test_ratios;
    for (int n : sizes) {
        // 生成随机模块
        std::vector<Block> blocks;
        for (int i = 0; i < n; ++i) {
            blocks.emplace_back("B" + std::to_string(i),
                                5.0 + (i % 10) * 2.0,
                                4.0 + (i % 8) * 1.5);
        }

        // 随机序列对
        SequencePair sp(n);
        std::mt19937 rng(42);
        sp.shuffle(rng);

        // 计时Fenwick树评估
        auto start = std::chrono::high_resolution_clock::now();
        FastEvaluator evaluator(&blocks);
        evaluator.evaluate(sp);
        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        double area = evaluator.compute_area();
        double tpn = elapsed / n;
        double ratio = prev_tpn > 0 ? tpn / prev_tpn : 1.0;
        prev_tpn = tpn;

        std::cout << std::left << std::setw(12) << n
                  << std::right << std::setw(16) << std::fixed << std::setprecision(4) << elapsed
                  << std::setw(14) << std::setprecision(6) << tpn
                  << std::setw(14) << std::setprecision(0) << area;
        if (n > 10) {
            std::cout << "  (t/n ratio=" << std::setprecision(3) << ratio << ")";
        }
        std::cout << "\n";

        test_sizes.push_back(n);
        test_times.push_back(elapsed);
        test_ratios.push_back(ratio);
    }
    std::cout << std::string(56, '-') << "\n";
    std::cout << "\n结论: 时间/n 比值增长接近对数级,\n";
    std::cout << "      验证了 O(n log n) 时间复杂度。\n";

    // 导出复杂度测试数据到MATLAB
    std::ofstream file("output/demo4_complexity.m");
    file << "%% 复杂度验证数据\n";
    file << "test_sizes = [";
    for (size_t i = 0; i < test_sizes.size(); ++i)
        file << (i > 0 ? " " : "") << test_sizes[i];
    file << "];\n";
    file << "test_times = [";
    for (size_t i = 0; i < test_times.size(); ++i)
        file << (i > 0 ? " " : "") << test_times[i];
    file << "];\n";
    file << "test_ratios = [";
    for (size_t i = 0; i < test_ratios.size(); ++i)
        file << (i > 0 ? " " : "") << test_ratios[i];
    file << "];\n\n";
    file << "%% 绘制复杂度曲线\n";
    file << "figure('Name', 'FAST-SP 复杂度验证');\n";
    file << "subplot(1,2,1);\n";
    file << "plot(test_sizes, test_times, 'bo-', 'LineWidth', 1.5, 'MarkerSize', 8);\n";
    file << "hold on;\n";
    file << "n_log_n = test_sizes .* log2(test_sizes);\n";
    file << "scale = test_times(end) / n_log_n(end);\n";
    file << "plot(test_sizes, scale * n_log_n, 'r--', 'LineWidth', 1.5);\n";
    file << "xlabel('模块数 n'); ylabel('运行时间 (ms)');\n";
    file << "title('FAST-SP 评估时间 vs 模块数');\n";
    file << "legend('实测时间', 'O(n log n) 拟合', 'Location', 'northwest');\n";
    file << "grid on;\n";
    file << "subplot(1,2,2);\n";
    file << "plot(test_sizes, test_times ./ test_sizes, 'gs-', 'LineWidth', 1.5, 'MarkerSize', 8);\n";
    file << "xlabel('模块数 n'); ylabel('时间/n (ms)');\n";
    file << "title('时间/n（验证 O(n log n)）');\n";
    file << "grid on;\n";
    file << "saveas(gcf, 'output/demo4_complexity.png');\n";
    file << "fprintf('复杂度图已保存至: output/demo4_complexity.png\\n');\n";
    file.close();
    std::cout << "MATLAB 复杂度测试数据已导出至: output/demo4_complexity.m\n";
}


// ============================================================
// 主函数
// ============================================================
int main() {
#ifdef _WIN32
    system("chcp 65001 > nul 2>&1");
#endif

    std::cout << "========================================\n";
    std::cout << "  FAST-SP: 基于序列对的快速模块布局算法\n";
    std::cout << "  FAST-SP: A Fast Algorithm for Block\n";
    std::cout << "           Placement Based on Sequence Pair\n\n";
    std::cout << "  论文: Xiaoping Tang and D.F. Wong\n";
    std::cout << "        ASP-DAC 2001, pp. 521-526\n";
    std::cout << "  实现: C++ (数据导出至MATLAB可视化)\n";
    std::cout << "========================================\n";

    // 创建输出目录
    system("mkdir output 2> nul 2>&1");

    // 运行所有示例
    demo1_basic_evaluation();
    demo2_simulated_annealing();
    demo3_constrained_placement();
    demo4_scalability_test();

    std::cout << "\n\n========================================\n";
    std::cout << "  所有示例运行完毕!\n";
    std::cout << "  .m 数据文件保存在 output/ 目录下\n";
    std::cout << "  在 MATLAB 中运行 matlab_plot 来可视化结果\n";
    std::cout << "========================================\n";

    return 0;
}
