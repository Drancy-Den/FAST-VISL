%% matlab_plot.m
%% FAST-SP 布图规划结果可视化
%% 读取由 FAST-SP C++ 算法导出的数据并绘制布图规划图
%% 论文: Tang & Wong, "FAST-SP", ASP-DAC 2001

function matlab_plot(data_file)
    if nargin < 1
        data_file = 'output/demo2_data.m';
    end

    fprintf('========================================\n');
    fprintf('  FAST-SP 布图规划可视化 (MATLAB)\n');
    fprintf('========================================\n');
    fprintf('加载数据文件: %s\n', data_file);

    % 运行数据文件加载变量
    run(data_file);

    % =========================================
    % 图1: 布图规划图
    % =========================================
    figure('Name', 'FAST-SP 布图规划结果', 'Position', [100, 100, 900, 700]);

    % 预定义颜色方案
    colors = [
        0.2588, 0.5216, 0.9569;   % 蓝色
        0.8588, 0.2667, 0.2157;   % 红色
        0.9569, 0.6275, 0.0000;   % 橙色
        0.0588, 0.6157, 0.3451;   % 绿色
        0.6706, 0.2784, 0.7373;   % 紫色
        0.0000, 0.6745, 0.7569;   % 青色
        1.0000, 0.4392, 0.2627;   % 深橙
        0.2471, 0.3176, 0.7098;   % 靛蓝
        0.0000, 0.5882, 0.5333;   % 蓝绿
        0.9137, 0.1176, 0.3882;   % 粉色
        0.4745, 0.3333, 0.2824;   % 棕色
        0.3765, 0.4902, 0.5451;   % 灰蓝
    ];

    hold on;

    % 绘制每个模块
    for i = 1:num_blocks
        color_idx = mod(i-1, size(colors, 1)) + 1;
        c = colors(color_idx, :);

        % 绘制矩形模块
        rectangle('Position', [block_x(i), block_y(i), block_w(i), block_h(i)], ...
                  'FaceColor', c, 'EdgeColor', [0.2 0.2 0.2], ...
                  'LineWidth', 1.5, 'Curvature', [0.02 0.02]);

        % 模块名称标注（模块中心）
        cx = block_x(i) + block_w(i) / 2;
        cy = block_y(i) + block_h(i) / 2;
        text(cx, cy, block_names{i}, ...
             'HorizontalAlignment', 'center', ...
             'FontSize', 9, 'FontWeight', 'bold', 'Color', 'white');

        % 模块尺寸标注
        dim_str = sprintf('%.0f x %.0f', block_w(i), block_h(i));
        text(cx, cy - max(block_h(i)*0.15, 1), dim_str, ...
             'HorizontalAlignment', 'center', ...
             'FontSize', 7, 'Color', [1 1 1 0.8]);
    end

    % 绘制线网连接（如果存在）
    if exist('nets', 'var')
        for i = 1:size(nets, 1)
            net_name = nets{i, 1};
            indices = nets{i, 2};
            if length(indices) < 2
                continue;
            end

            % 计算连接的模块中心
            cx_arr = zeros(1, length(indices));
            cy_arr = zeros(1, length(indices));
            for j = 1:length(indices)
                idx = indices(j);
                cx_arr(j) = block_x(idx) + block_w(idx) / 2;
                cy_arr(j) = block_y(idx) + block_h(idx) / 2;
            end

            % 计算线网边界框中心
            net_cx = mean(cx_arr);
            net_cy = mean(cy_arr);

            % 绘制星型连接线
            for j = 1:length(indices)
                plot([net_cx, cx_arr(j)], [net_cy, cy_arr(j)], ...
                     '-', 'Color', [0.6 0.6 0.6], 'LineWidth', 0.5);
            end

            % 线网节点
            plot(net_cx, net_cy, 'o', 'MarkerSize', 4, ...
                 'MarkerFaceColor', [0.8 0.2 0.2], ...
                 'MarkerEdgeColor', 'white', 'LineWidth', 0.5);
        end
    end

    % 芯片边界
    plot([0, chip_width, chip_width, 0, 0], ...
         [0, 0, chip_height, chip_height, 0], ...
         'k-', 'LineWidth', 2);

    hold off;

    % 图表设置
    axis equal;
    xlim([-chip_width*0.05, chip_width*1.08]);
    ylim([-chip_height*0.05, chip_height*1.08]);
    xlabel('X 坐标（宽度方向）', 'FontSize', 12);
    ylabel('Y 坐标（高度方向）', 'FontSize', 12);
    title(sprintf('FAST-SP 布图规划结果\n芯片尺寸: %.1f x %.1f  面积: %.1f  模块数: %d', ...
          chip_width, chip_height, chip_area, num_blocks), ...
          'FontSize', 14, 'FontWeight', 'bold');
    grid on;
    set(gca, 'GridAlpha', 0.3);

    % 图例（仅显示模块名称）
    if num_blocks <= 12
        legend_entries = cell(1, num_blocks);
        for i = 1:num_blocks
            legend_entries{i} = sprintf('%s (%.0f x %.0f)', ...
                block_names{i}, block_w(i), block_h(i));
        end
        legend(legend_entries, 'Location', 'eastoutside', 'FontSize', 8);
    end

    % 保存图片
    [filepath, name, ~] = fileparts(data_file);
    saveas(gcf, fullfile(filepath, [name '_floorplan.png']));
    fprintf('布图规划图已保存至: %s\n', fullfile(filepath, [name '_floorplan.png']));

    % =========================================
    % 图2: 序列对可视化（如果存在）
    % =========================================
    if exist('gamma_plus', 'var') && exist('gamma_minus', 'var')
        figure('Name', '序列对可视化', 'Position', [150, 150, 800, 500]);

        subplot(2, 2, [1 2]);
        hold on;
        % 绘制Γ₊（正序列）
        for i = 1:length(gamma_plus)
            idx = gamma_plus(i);
            cx = i;
            cy = 1;
            plot(cx, cy, 's', 'MarkerSize', 20, ...
                 'MarkerFaceColor', colors(mod(idx-1, size(colors,1))+1, :), ...
                 'MarkerEdgeColor', [0.2 0.2 0.2], 'LineWidth', 1);
            if exist('block_names', 'var')
                text(cx, cy, block_names{idx}, ...
                     'HorizontalAlignment', 'center', 'FontSize', 8, 'FontWeight', 'bold');
            else
                text(cx, cy, num2str(idx), ...
                     'HorizontalAlignment', 'center', 'FontSize', 8);
            end
        end
        ylim([0.5 1.5]);
        xlim([0 length(gamma_plus)+1]);
        xlabel('位置索引', 'FontSize', 10);
        set(gca, 'YTick', []);
        title('正序列 Γ₊ (Gamma Plus)', 'FontSize', 13, 'FontWeight', 'bold');
        hold off;

        subplot(2, 2, [3 4]);
        hold on;
        % 绘制Γ₋（负序列）
        for i = 1:length(gamma_minus)
            idx = gamma_minus(i);
            cx = i;
            cy = 1;
            plot(cx, cy, 's', 'MarkerSize', 20, ...
                 'MarkerFaceColor', colors(mod(idx-1, size(colors,1))+1, :), ...
                 'MarkerEdgeColor', [0.2 0.2 0.2], 'LineWidth', 1);
            if exist('block_names', 'var')
                text(cx, cy, block_names{idx}, ...
                     'HorizontalAlignment', 'center', 'FontSize', 8, 'FontWeight', 'bold');
            else
                text(cx, cy, num2str(idx), ...
                     'HorizontalAlignment', 'center', 'FontSize', 8);
            end
        end
        ylim([0.5 1.5]);
        xlim([0 length(gamma_minus)+1]);
        xlabel('位置索引', 'FontSize', 10);
        set(gca, 'YTick', []);
        title('负序列 Γ₋ (Gamma Minus)', 'FontSize', 13, 'FontWeight', 'bold');
        hold off;

        saveas(gcf, fullfile(filepath, [name '_sequence_pair.png']));
        fprintf('序列对图已保存至: %s\n', fullfile(filepath, [name '_sequence_pair.png']));
    end

    fprintf('\n可视化完成！\n');
end
