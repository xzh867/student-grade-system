// common.cpp —— 公共工具模块实现
#include "common.h"

void setupConsole() {
#ifdef _WIN32
    // 控制台使用 UTF-8 代码页，保证中文输出与输入正确
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause() {
    std::cout << "\n按回车键继续...";
    std::cin.get();
    if (!std::cin) { /* EOF 时静默返回，避免死循环 */ }
}

string readLine(const string& prompt) {
    if (!prompt.empty()) std::cout << prompt;
    string line;
    if (!std::getline(std::cin, line)) return "";   // EOF
    return trim(line);
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        if (line.empty() && !std::cin) return 0;     // EOF -> 退出约定
        try {
            int v = std::stoi(line);
            if (v >= lo && v <= hi) return v;
            std::cout << "输入不合法，请输入 " << lo << "-" << hi << " 之间的整数。\n";
        } catch (...) {
            std::cout << "输入不合法，请输入整数。\n";
        }
    }
}

bool confirm(const string& prompt) {
    while (true) {
        string line = toLower(readLine(prompt + "（y=是 / n=否）："));
        if (line == "y" || line == "yes" || line == "是") return true;
        if (line == "n" || line == "no" || line == "否") return false;
        if (line.empty() && !std::cin) return false;  // EOF
        std::cout << "请回答 y 或 n。\n";
    }
}

string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

string toLower(string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

vector<string> split(const string& s, char sep) {
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur.push_back(c);
    }
    out.push_back(cur);
    return out;
}

bool startsWith(const string& s, const string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}

string nowStr() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

string dateCompact() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

string baseDir() {
#ifdef _WIN32
    static string dir = [] {
        wchar_t buf[MAX_PATH] = { 0 };
        GetModuleFileNameW(nullptr, buf, MAX_PATH);
        fs::path p(buf);
        fs::path d = p.parent_path();
        int len = WideCharToMultiByte(CP_UTF8, 0, d.c_str(), -1, nullptr, 0, nullptr, nullptr);
        string s(len > 0 ? len - 1 : 0, '\0');
        if (len > 1) WideCharToMultiByte(CP_UTF8, 0, d.c_str(), -1, &s[0], len, nullptr, nullptr);
        return s;
    }();
    return dir;
#else
    return fs::current_path().string();
#endif
}

fs::path u8p(const string& s) {
    // MSVC 下需要 u8path 才能正确处理中文路径；其他编译器直接构造
#if defined(_MSC_VER)
    return fs::u8path(s);
#else
    return fs::path(s);
#endif
}

fs::path dataPath(const string& file) {
    return u8p(baseDir()) / "data" / file;
}

fs::path exportDir(const string& sub) {
    fs::path d = u8p(baseDir()) / "export";
    if (!sub.empty()) d /= u8p(sub);
    std::error_code ec;
    fs::create_directories(d, ec);
    return d;
}

void writeBom(std::ofstream& ofs) {
    ofs << "\xEF\xBB\xBF";
}

string stripBom(string s) {
    if (s.size() >= 3 && (unsigned char)s[0] == 0xEF
        && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
        return s.substr(3);
    return s;
}
