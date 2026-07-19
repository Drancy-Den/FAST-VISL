# FAST-SP：基于序列对的快速模块布局算法

## 论文信息

- **标题**: FAST-SP: A Fast Algorithm for Block Placement Based on Sequence Pair
- **作者**: Xiaoping Tang and D.F. Wong
- **机构**: University of Texas at Austin
- **会议**: ASP-DAC 2001 (Asia and South Pacific Design Automation Conference)
- **页码**: 521-526

## 算法简介

FAST-SP 是一种用于 VLSI 布图规划的快速算法。该算法基于序列对（Sequence Pair）表示法，能够在 **O(n log n)** 时间内从序列对计算出所有模块的坐标位置。

### 核心贡献

1. **序列对表示法**：用两个模块排列（Γ₊ 和 Γ₋）紧凑地表示模块间的拓扑关系
2. **快速评估算法**：将坐标计算归约为带权最长公共子序列（LCS）问题，使用树状数组（Fenwick Tree）在 O(n log n) 时间内求解
3. **模拟退火优化**：结合快速评估器，高效搜索最优布图规划
4. **约束处理**：支持边界约束、对齐约束等实际布局需求

### 序列对的几何含义

对于任意两个模块 a 和 b：

| Γ₊ 中顺序 | Γ₋ 中顺序 | 几何关系 |
|-----------|-----------|---------|
| a 在 b 前 | a 在 b 前 | a 在 b **左边** |
| a 在 b 前 | a 在 b 后 | a 在 b **上方** |
| a 在 b 后 | a 在 b 前 | a 在 b **下方** |
| a 在 b 后 | a 在 b 后 | a 在 b **右边** |

## 项目结构

```
FAST-SP/
├── include/fast_sp/
│   ├── block.h              # 模块和线网数据结构
│   ├── fenwick_tree.h       # 树状数组（Fenwick Tree）实现
│   ├── sequence_pair.h      # 序列对数据结构及操作
│   ├── fast_evaluator.h     # FAST-SP 快速评估器（O(n log n)）
│   ├── constraint.h         # 布局约束定义和检查
│   ├── optimizer.h          # 模拟退火优化器
│   └── matlab_export.h      # MATLAB 数据导出
├── src/
│   └── main.cpp             # 主程序（包含4个示例）
├── matlab_plot.m            # MATLAB 单文件绘图函数
├── run_all_matlab.m         # MATLAB 批量运行脚本
├── CMakeLists.txt           # CMake 构建配置
└── README.md                # 本文件
```

## 编译和运行

### 前置要求

- C++17 编译器（GCC 7+, Clang 5+, MSVC 2017+）
- CMake 3.14+
- MATLAB（用于结果可视化）

### 编译

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

### 运行

```bash
# 创建输出目录
mkdir output

# 运行所有示例
./build/bin/Release/fast_sp.exe
# 或 Linux/Mac:
./build/bin/fast_sp
```

程序会运行 4 个示例并导出 `.m` 数据文件到 `output/` 目录。

### MATLAB 可视化

在 MATLAB 中运行以下任一命令：

```matlab
% 方式1：绘制单个示例的布图规划图
matlab_plot('output/demo1_data.m')
matlab_plot('output/demo2_data.m')
matlab_plot('output/demo3_data.m')

% 方式2：批量运行所有可视化
run_all_matlab
```

生成的图片保存在 `output/` 目录下：
- `demo1_floorplan.png` — 基本序列对评估布图
- `demo2_floorplan.png` — 模拟退火优化布图
- `demo3_floorplan.png` — 带约束的布图规划
- `demo4_complexity.png` — 复杂度验证曲线

## 示例说明

| 示例 | 内容 | 模块数 | 说明 |
|------|------|-------|------|
| 示例1 | 基本评估算法验证 | 6 | 展示序列对→坐标的 O(n log n) 计算 |
| 示例2 | 模拟退火优化 | 10 | 随机初始化→SA优化→最优布图（含线网） |
| 示例3 | 带约束的布图规划 | 8 | 拓扑约束（CPU核←缓存、时钟←CPU核等） |
| 示例4 | 可扩展性测试 | 10~500 | 验证 O(n log n) 时间复杂度 |

## 算法复杂度

| 操作 | 时间复杂度 | 说明 |
|------|-----------|------|
| 序列对评估 | O(n log n) | 使用 Fenwick Tree 计算加权 LCS |
| 单次代价计算 | O(n log n) | 包含X坐标+Y坐标计算 |
| 模拟退火总复杂度 | O(K · n log n) | K 为总迭代次数 |

## 关键数据结构

### Fenwick 树（树状数组）

用于在 O(log n) 时间内支持：
- **前缀最大值查询**：`query(k)` — 查询区间 [1, k] 的最大值
- **单点更新**：`update(k, val)` — 将位置 k 更新为 max(当前值, val)

### 快速评估算法伪代码

```
算法：FAST-SP 评估 (计算X坐标)
输入：序列对 Γ₊, Γ₋，模块宽度 w[1..n]
输出：每个模块的X坐标 x[1..n]

1. 计算位置数组：pos[Γ₋[i]] = i

2. 初始化 Fenwick 树 FT (大小为 n)

3. 按 Γ₊ 顺序处理：
   for i = 1 to n:
       b = Γ₊[i]
       p = pos[b]
       x[b] = FT.query(p - 1)         // 查询前缀最大值
       FT.update(p, x[b] + w[b])      // 更新右边界值

4. Y坐标同理（使用反转的 Γ₋）
```

## 参考文献

1. Tang, X., & Wong, D. F. (2001). FAST-SP: A fast algorithm for block placement based on sequence pair. *ASP-DAC 2001*, 521-526.
2. Tang, X., Tian, R., & Wong, D. F. (2000). Fast evaluation of sequence pair in block placement by longest common subsequence computation. *DATE 2000*, 106-111.
3. Murata, H., Fujiyoshi, K., Nakatake, S., & Kajitani, Y. (1996). VLSI module placement based on rectangle-packing by the sequence-pair. *IEEE TCAD*, 15(12), 1518-1524.
