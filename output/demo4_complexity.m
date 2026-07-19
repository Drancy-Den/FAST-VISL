%% 复杂度验证数据
test_sizes = [10 50 100 200 500];
test_times = [0.0008 0.0034 0.008 0.015 0.0344];
test_ratios = [1 0.85 1.17647 0.9375 0.917333];

%% 绘制复杂度曲线
figure('Name', 'FAST-SP 复杂度验证');
subplot(1,2,1);
plot(test_sizes, test_times, 'bo-', 'LineWidth', 1.5, 'MarkerSize', 8);
hold on;
n_log_n = test_sizes .* log2(test_sizes);
scale = test_times(end) / n_log_n(end);
plot(test_sizes, scale * n_log_n, 'r--', 'LineWidth', 1.5);
xlabel('模块数 n'); ylabel('运行时间 (ms)');
title('FAST-SP 评估时间 vs 模块数');
legend('实测时间', 'O(n log n) 拟合', 'Location', 'northwest');
grid on;
subplot(1,2,2);
plot(test_sizes, test_times ./ test_sizes, 'gs-', 'LineWidth', 1.5, 'MarkerSize', 8);
xlabel('模块数 n'); ylabel('时间/n (ms)');
title('时间/n（验证 O(n log n)）');
grid on;
saveas(gcf, 'output/demo4_complexity.png');
fprintf('复杂度图已保存至: output/demo4_complexity.png\n');
