#ifndef FAST_SP_BLOCK_H
#define FAST_SP_BLOCK_H

#include <string>
#include <vector>

namespace fast_sp {

/**
 * @brief 表示VLSI布局中的一个矩形模块
 *
 * 每个模块有名称、宽度、高度，以及通过序列对计算得到的坐标位置。
 */
struct Block {
    std::string name;       ///< 模块名称
    double width;           ///< 模块宽度
    double height;          ///< 模块高度
    double x;               ///< 模块左下角X坐标（计算得到）
    double y;               ///< 模块左下角Y坐标（计算得到）
    bool is_fixed;          ///< 是否为固定模块（预放置）
    bool is_dummy;          ///< 是否为虚拟模块（用于边界约束）

    Block() : width(0), height(0), x(0), y(0), is_fixed(false), is_dummy(false) {}

    Block(const std::string& n, double w, double h)
        : name(n), width(w), height(h), x(0), y(0), is_fixed(false), is_dummy(false) {}

    /// 获取模块右边界X坐标
    double right() const { return x + width; }
    /// 获取模块上边界Y坐标
    double top() const { return y + height; }
    /// 获取模块中心X坐标
    double center_x() const { return x + width / 2.0; }
    /// 获取模块中心Y坐标
    double center_y() const { return y + height / 2.0; }
};

/**
 * @brief 表示布局中的线网连接
 *
 * 每个线网连接一组模块的引脚，用于计算总线长。
 */
struct Net {
    std::string name;                       ///< 线网名称
    std::vector<int> block_indices;         ///< 连接的模块索引列表
    double weight;                          ///< 线网权重（用于加权线长）

    Net() : weight(1.0) {}
    Net(const std::string& n, const std::vector<int>& blocks, double w = 1.0)
        : name(n), block_indices(blocks), weight(w) {}
};

} // namespace fast_sp

#endif // FAST_SP_BLOCK_H
