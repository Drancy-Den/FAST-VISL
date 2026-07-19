%% run_all_matlab.m
%% FAST-SP 完整可视化脚本
%% 依次加载所有示例数据并绘制布图规划图
%% 论文: Tang & Wong, "FAST-SP", ASP-DAC 2001

clear; close all;

fprintf('========================================\n');
fprintf('  FAST-SP 布图规划结果可视化 (MATLAB)\n');
fprintf('  Tang & Wong, ASP-DAC 2001\n');
fprintf('========================================\n\n');

% ---- 示例1: 基本评估 ----
fprintf('[1/4] 示例1: FAST-SP 基本评估算法验证\n');
if exist('output/demo1_data.m', 'file')
    run('output/demo1_data.m');
    plot_floorplan(block_names, block_w, block_h, block_x, block_y, ...
                   chip_width, chip_height, chip_area, num_blocks, ...
                   [], '示例1: FAST-SP 基本评估验证', 'output/demo1');
    fprintf('  -> output/demo1_floorplan.png\n');
end

% ---- 示例2: 模拟退火优化 ----
fprintf('[2/4] 示例2: 基于模拟退火的FAST-SP布图优化\n');
if exist('output/demo2_data.m', 'file')
    clear block_names block_w block_h block_x block_y chip_width chip_height chip_area num_blocks nets
    run('output/demo2_data.m');
    net_info = [];
    if exist('nets', 'var')
        net_info = nets;
    end
    plot_floorplan(block_names, block_w, block_h, block_x, block_y, ...
                   chip_width, chip_height, chip_area, num_blocks, ...
                   net_info, '示例2: 模拟退火优化布图', 'output/demo2');
    fprintf('  -> output/demo2_floorplan.png\n');
end

% ---- 示例3: 带约束布图 ----
fprintf('[3/4] 示例3: 带约束的FAST-SP布图规划\n');
if exist('output/demo3_data.m', 'file')
    clear block_names block_w block_h block_x block_y chip_width chip_height chip_area num_blocks nets
    run('output/demo3_data.m');
    net_info = [];
    if exist('nets', 'var')
        net_info = nets;
    end
    plot_floorplan(block_names, block_w, block_h, block_x, block_y, ...
                   chip_width, chip_height, chip_area, num_blocks, ...
                   net_info, '示例3: 带约束布图规划', 'output/demo3');
    fprintf('  -> output/demo3_floorplan.png\n');
end

% ---- 示例4: 复杂度验证 ----
fprintf('[4/4] 示例4: 复杂度验证\n');
if exist('output/demo4_complexity.m', 'file')
    run('output/demo4_complexity.m');
    fprintf('  -> output/demo4_complexity.png\n');
end

fprintf('\n========================================\n');
fprintf('  全部可视化完成!\n');
fprintf('  图片保存在 output/ 目录下\n');
fprintf('========================================\n');

%% ====== 局部函数: 绘制布图规划图 ======
function plot_floorplan(names, w, h, x, y, cw, ch, area, n_blocks, net_info, title_str, out_prefix)
    colors = [
        0.2588 0.5216 0.9569;
        0.8588 0.2667 0.2157;
        0.9569 0.6275 0.0000;
        0.0588 0.6157 0.3451;
        0.6706 0.2784 0.7373;
        0.0000 0.6745 0.7569;
        1.0000 0.4392 0.2627;
        0.2471 0.3176 0.7098;
        0.0000 0.5882 0.5333;
        0.9137 0.1176 0.3882;
        0.4745 0.3333 0.2824;
        0.3765 0.4902 0.5451;
    ];

    figure('Name', title_str, 'Position', [100, 100, 900, 700]);
    hold on;

    % 绘制模块
    for i = 1:n_blocks
        ci = mod(i-1, size(colors,1)) + 1;
        rectangle('Position', [x(i), y(i), w(i), h(i)], ...
                  'FaceColor', colors(ci,:), 'EdgeColor', [0.2 0.2 0.2], ...
                  'LineWidth', 1.5, 'Curvature', [0.02 0.02]);
        cx = x(i) + w(i)/2;
        cy = y(i) + h(i)/2;
        text(cx, cy, names{i}, 'HorizontalAlignment', 'center', ...
             'FontSize', 10, 'FontWeight', 'bold', 'Color', 'white');
        text(cx, cy - max(h(i)*0.15, 0.5), sprintf('%.0fx%.0f', w(i), h(i)), ...
             'HorizontalAlignment', 'center', 'FontSize', 7, 'Color', [1 1 1 0.85]);
    end

    % 绘制线网
    if ~isempty(net_info)
        for i = 1:size(net_info, 1)
            idx_list = net_info{i, 2};
            if length(idx_list) < 2, continue; end
            cx_arr = zeros(1, length(idx_list));
            cy_arr = zeros(1, length(idx_list));
            for j = 1:length(idx_list)
                k = idx_list(j);
                cx_arr(j) = x(k) + w(k)/2;
                cy_arr(j) = y(k) + h(k)/2;
            end
            ncx = mean(cx_arr); ncy = mean(cy_arr);
            for j = 1:length(idx_list)
                plot([ncx cx_arr(j)], [ncy cy_arr(j)], '-', ...
                     'Color', [0.6 0.6 0.6], 'LineWidth', 0.5);
            end
            plot(ncx, ncy, 'o', 'MarkerSize', 5, ...
                 'MarkerFaceColor', [0.9 0.2 0.2], 'MarkerEdgeColor', 'w', 'LineWidth', 0.5);
        end
    end

    % 芯片边界
    plot([0 cw cw 0 0], [0 0 ch ch 0], 'k-', 'LineWidth', 2);
    axis equal;
    xlim([-cw*0.05 cw*1.08]);
    ylim([-ch*0.05 ch*1.08]);
    xlabel('X 坐标（宽度方向）', 'FontSize', 12);
    ylabel('Y 坐标（高度方向）', 'FontSize', 12);
    title(sprintf('%s\n尺寸: %.1f x %.1f  面积: %.1f  模块数: %d', ...
          title_str, cw, ch, area, n_blocks), 'FontSize', 14, 'FontWeight', 'bold');
    grid on; set(gca, 'GridAlpha', 0.3);
    hold off;

    saveas(gcf, [out_prefix '_floorplan.png']);
end
