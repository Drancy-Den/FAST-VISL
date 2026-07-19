#ifndef FAST_SP_MATLAB_EXPORT_H
#define FAST_SP_MATLAB_EXPORT_H

#include "block.h"
#include "sequence_pair.h"
#include <string>
#include <fstream>
#include <iomanip>
#include <vector>
#include <iostream>

namespace fast_sp {

/**
 * @brief MATLAB数据导出器
 *
 * 将FAST-SP算法的布局结果导出为MATLAB可读取的格式文件(.m)，
 * 配合matlab_plot.m脚本可直接绘制布图规划结果图。
 */
class MatlabExport {
public:
    /**
     * @brief 导出布局数据到MATLAB脚本文件
     * @param blocks 已计算坐标的模块列表
     * @param nets   线网列表
     * @param sp     序列对（可选，可为nullptr）
     * @param filename 输出的.m文件名
     */
    static void export_blocks(const std::vector<Block>& blocks,
                               const std::vector<Net>& nets,
                               const SequencePair* sp,
                               const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("无法打开文件: " + filename);
        }

        file << "%% FAST-SP 布图规划数据\n";
        file << "%% 由 FAST-SP 算法自动生成\n";
        file << "%% 论文: Tang & Wong, ASP-DAC 2001\n\n";

        // 统计非虚拟模块数量
        int real_n = 0;
        for (const auto& b : blocks) if (!b.is_dummy) ++real_n;

        // 芯片尺寸
        double max_x = 0, max_y = 0;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (b.right() > max_x) max_x = b.right();
            if (b.top() > max_y) max_y = b.top();
        }

        file << "%% 全局参数\n";
        file << "chip_width = " << max_x << ";\n";
        file << "chip_height = " << max_y << ";\n";
        file << "chip_area = " << (max_x * max_y) << ";\n";
        file << "num_blocks = " << real_n << ";\n";
        file << "num_nets = " << nets.size() << ";\n\n";

        // 模块数据矩阵: [name_str, width, height, x, y]
        file << "%% 模块数据: {名称, 宽度, 高度, X坐标, Y坐标}\n";
        file << "blocks = {\n";
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            file << "    '" << b.name << "', "
                 << std::fixed << std::setprecision(4)
                 << b.width << ", " << b.height << ", "
                 << b.x << ", " << b.y << ";\n";
        }
        file << "};\n\n";

        // 提取数值数组（便于MATLAB绘图）
        file << "%% 数值数组（便于绘图）\n";
        file << "block_names = {";
        bool first = true;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (!first) file << ", ";
            file << "'" << b.name << "'";
            first = false;
        }
        file << "};\n\n";

        file << "block_w = [";
        first = true;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (!first) file << ", ";
            file << std::fixed << std::setprecision(4) << b.width;
            first = false;
        }
        file << "];\n\n";

        file << "block_h = [";
        first = true;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (!first) file << ", ";
            file << std::fixed << std::setprecision(4) << b.height;
            first = false;
        }
        file << "];\n\n";

        file << "block_x = [";
        first = true;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (!first) file << ", ";
            file << std::fixed << std::setprecision(4) << b.x;
            first = false;
        }
        file << "];\n\n";

        file << "block_y = [";
        first = true;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (!first) file << ", ";
            file << std::fixed << std::setprecision(4) << b.y;
            first = false;
        }
        file << "];\n\n";

        // 线网连接数据
        if (!nets.empty()) {
            file << "%% 线网数据: {名称, [连接模块索引列表], 权重}\n";
            file << "nets = {\n";
            for (size_t ni = 0; ni < nets.size(); ++ni) {
                const auto& net = nets[ni];
                file << "    '" << net.name << "', [";
                for (size_t j = 0; j < net.block_indices.size(); ++j) {
                    if (j > 0) file << " ";
                    // MATLAB 1-indexed
                    file << (net.block_indices[j] + 1);
                }
                file << "], " << net.weight << ";\n";
            }
            file << "};\n\n";
        }

        // 序列对数据
        if (sp) {
            file << "%% 序列对数据\n";
            file << "gamma_plus = [";
            for (int i = 0; i < sp->size(); ++i) {
                if (i > 0) file << " ";
                file << (sp->gamma_plus()[i] + 1);  // MATLAB 1-indexed
            }
            file << "];\n\n";

            file << "gamma_minus = [";
            for (int i = 0; i < sp->size(); ++i) {
                if (i > 0) file << " ";
                file << (sp->gamma_minus()[i] + 1);  // MATLAB 1-indexed
            }
            file << "];\n\n";
        }

        file << "%% 运行 matlab_plot.m 来绘制布图规划图\n";
        file << "fprintf('数据已加载：%d 个模块, %d 个线网, 面积 = %.2f\\n', "
             << "num_blocks, num_nets, chip_area);\n";

        file.close();
    }

    /**
     * @brief 导出优化历史数据（用于MATLAB绘制收敛曲线）
     */
    static void export_history(const std::vector<double>& costs,
                                const std::vector<double>& temps,
                                const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("无法打开文件: " + filename);
        }

        file << "%% 模拟退火优化历史\n";
        file << "cost_history = [";
        for (size_t i = 0; i < costs.size(); ++i) {
            if (i > 0) file << "; ";
            file << std::fixed << std::setprecision(6) << costs[i];
        }
        file << "];\n\n";

        file << "temp_history = [";
        for (size_t i = 0; i < temps.size(); ++i) {
            if (i > 0) file << "; ";
            file << std::fixed << std::setprecision(6) << temps[i];
        }
        file << "];\n\n";

        file << "fprintf('优化历史已加载：%d 个数据点\\n', length(cost_history));\n";
        file.close();
    }

    /// 输出布局摘要到控制台
    static void print_summary(const std::vector<Block>& blocks,
                               const std::vector<Net>& nets) {
        double max_x = 0, max_y = 0;
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            if (b.right() > max_x) max_x = b.right();
            if (b.top() > max_y) max_y = b.top();
        }

        std::cout << "\n========================================\n";
        std::cout << "  FAST-SP 布图规划结果\n";
        std::cout << "========================================\n";
        std::cout << "芯片尺寸: " << max_x << " × " << max_y << "\n";
        std::cout << "芯片面积: " << (max_x * max_y) << "\n\n";

        std::cout << std::left << std::setw(16) << "模块名称"
                  << std::right << std::setw(10) << "宽度"
                  << std::setw(10) << "高度"
                  << std::setw(10) << "X坐标"
                  << std::setw(10) << "Y坐标"
                  << std::setw(10) << "右边界"
                  << std::setw(10) << "上边界" << "\n";
        std::cout << std::string(76, '-') << "\n";
        for (const auto& b : blocks) {
            if (b.is_dummy) continue;
            std::cout << std::left << std::setw(16) << b.name
                      << std::right << std::setw(10) << std::fixed << std::setprecision(1) << b.width
                      << std::setw(10) << b.height
                      << std::setw(10) << b.x
                      << std::setw(10) << b.y
                      << std::setw(10) << b.right()
                      << std::setw(10) << b.top() << "\n";
        }
        std::cout << std::string(76, '-') << "\n";
    }
};

} // namespace fast_sp

#endif // FAST_SP_MATLAB_EXPORT_H
