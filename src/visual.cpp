// visual.cpp —— 控制台数据可视化实现
#include "visual.h"

// 保留 1 位小数的百分比
static string fmt2(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v;
    return oss.str();
}

void Visualizer::pie(const string& title, const vector<pair<string, int>>& data) {
    std::cout << "【" << title << " · 饼图】\n";
    int total = 0;
    for (auto& kv : data) total += kv.second;
    if (total == 0) { std::cout << "（暂无数据）\n\n"; return; }

    // 累积占比边界
    vector<double> cum;
    double acc = 0;
    for (auto& kv : data) {
        acc += (double)kv.second / total * 100.0;
        cum.push_back(acc);
    }

    // 扇区字符（按索引区分）
    const string marks = "#@%*+o";
    int R = 8;   // 半径（字符数）
    for (int dy = -R; dy <= R; ++dy) {
        string line;
        for (int dx = -2 * R; dx <= 2 * R; ++dx) {
            // 控制台字符宽高比约 1:2，x 方向放大一倍使圆不变形
            double xx = dx / 2.0, yy = dy;
            if (xx * xx + yy * yy > (double)R * R) { line += ' '; continue; }
            double angle = std::atan2(yy, xx);           // (-pi, pi]
            if (angle < 0) angle += 2 * std::acos(-1.0); // [0, 2pi)
            double pct = angle / (2 * std::acos(-1.0)) * 100.0;
            int seg = 0;
            for (size_t i = 0; i < cum.size(); ++i) {
                if (pct <= cum[i]) { seg = (int)i; break; }
                seg = (int)i;
            }
            line += marks[seg % marks.size()];
        }
        std::cout << line << '\n';
    }
    // 图例
    std::cout << "图例（" << marks << " 依次对应）：\n";
    for (size_t i = 0; i < data.size(); ++i) {
        std::cout << "  " << marks[i % marks.size()] << " " << data[i].first
                  << "： " << data[i].second << " 人（"
                  << fmt2((double)data[i].second / total * 100.0) << "%）\n";
    }
    std::cout << "合计 " << total << " 人次\n\n";
}

void Visualizer::bar(const string& title, const vector<pair<string, int>>& data) {
    std::cout << "【" << title << " · 柱状图】\n";
    int maxC = 1;
    for (auto& kv : data) maxC = std::max(maxC, kv.second);
    for (auto& kv : data) {
        std::cout << kv.first << " ";
        int pad = 10 - (int)kv.first.size();
        for (int i = 0; i < pad; ++i) std::cout << ' ';
        std::cout << '|';
        int n = (int)std::round((double)kv.second / maxC * 30);
        for (int i = 0; i < n; ++i) std::cout << "█";
        std::cout << "  " << kv.second << "\n";
    }
    std::cout << "\n";
}
