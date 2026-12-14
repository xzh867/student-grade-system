// common.h —— 公共工具模块：控制台设置、字符串处理、安全输入、路径管理
#pragma once
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <ctime>
#include <iomanip>
#include <stdexcept>
#include <memory>
#include <cmath>
#include <cctype>
#ifdef _WIN32
#include <windows.h>
#endif

using std::string;
using std::vector;
using std::map;
using std::pair;
namespace fs = std::filesystem;

// ---------- 控制台 ----------
// 设置控制台代码页为 UTF-8，保证中文正常显示与输入（Windows）
void setupConsole();
void clearScreen();
// 按回车继续
void pause();
// 读取一行输入（带提示）；EOF 时返回空串
string readLine(const string& prompt);
// 读取整数，范围 [lo, hi]；EOF 时返回 0（约定 0 表示退出菜单）
int readInt(const string& prompt, int lo, int hi);
// 是/否确认；EOF 时返回 false
bool confirm(const string& prompt);

// ---------- 字符串 ----------
string trim(const string& s);
string toLower(string s);
// 按分隔符切分，保留空字段
vector<string> split(const string& s, char sep);
bool startsWith(const string& s, const string& p);
// 当前时间 YYYY-MM-DD HH:MM:SS
string nowStr();
// 当前日期 YYYYMMDD（用于文件命名）
string dateCompact();

// ---------- 路径 ----------
// 程序所在目录（保证双击运行时数据文件位置正确）
string baseDir();
// data 目录下某个文件的完整路径
fs::path dataPath(const string& file);
// export 目录下某个子目录的完整路径（不存在则创建）
fs::path exportDir(const string& sub);
// UTF-8 路径字符串 -> fs::path
fs::path u8p(const string& s);

// 写出 UTF-8 BOM（便于 Excel/记事本正确识别编码）
void writeBom(std::ofstream& ofs);
// 读取时剥离 UTF-8 BOM
string stripBom(string s);
