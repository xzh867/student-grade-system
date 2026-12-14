// services.h —— 业务服务层：认证、学生管理、成绩管理、统计排名、日志、导入导出
#pragma once
#include "store.h"

// ============ 认证服务 ============
class AuthService {
public:
    // 登录：成功返回 true 并设置 out；失败返回 false 并给出 err
    static bool login(DataStore& store, const string& username, const string& pwd,
                      User*& out, string& err);
    // 修改密码
    static bool changePassword(DataStore& store, User* u,
                               const string& oldPwd, const string& newPwd, string& err);
};

// ============ 学生信息服务 ============
class StudentService {
public:
    // 班级学生列表（按学号排序）
    static vector<StudentUser*> listByClass(DataStore& store, const string& classId);
    // 模糊检索（学号/姓名，忽略大小写；空关键词返回全部）
    static vector<StudentUser*> fuzzySearch(DataStore& store, const string& kw);
    // 编辑学生信息：field ∈ {姓名,性别,年级,班级,联系方式}
    static bool updateInfo(DataStore& store, User* actor, StudentUser* s,
                           const string& field, const string& val, string& err);
    // 新增学生账号（管理员）：账号默认等于学号
    static bool addStudent(DataStore& store, User* actor, const string& sid, const string& name,
                           const string& gender, const string& grade,
                           const string& classId, const string& contact, string& err);
    // 删除学生账号及其成绩（管理员）
    static bool removeStudent(DataStore& store, User* actor, const string& sid, string& err);
    // 禁用 / 启用账号
    static bool setDisabled(DataStore& store, User* actor, const string& username,
                            bool disabled, string& err);
    // 重置密码为默认 123456
    static bool resetPassword(DataStore& store, User* actor, const string& username, string& err);
};

// ============ 成绩服务 ============
class ScoreService {
public:
    // 录入 / 修改成绩（0-100 校验）
    static bool setScore(DataStore& store, User* actor, const string& studentId,
                         const string& subjectId, int score, string& err);
    // 删除某学生某科成绩
    static bool removeScore(DataStore& store, User* actor, const string& studentId,
                            const string& subjectId, string& err);
    // 删除某学生全部成绩
    static bool clearStudentScores(DataStore& store, User* actor, const string& studentId,
                                   string& err);
    // 批量导入成绩文件：返回成功条数与错误信息；allowedClass 非空时仅允许导入该班级
    static int importFromFile(DataStore& store, User* actor, const string& path,
                              const string& allowedClass, vector<string>& errors);
};

// ============ 统计 / 排名 / 绩点服务 ============
struct SubjectStat {
    string subjectName;
    int count = 0;
    double avg = 0;
    int maxScore = 0, minScore = 100;
    int passCnt = 0, failCnt = 0;
    double passRate = 0;
};

struct RankItem {
    StudentUser* student = nullptr;
    int total = 0;
    double avg = 0;
    int rank = 0;   // 1 起
};

class StatService {
public:
    static int totalScore(DataStore& store, const string& studentId);
    static double avgScore(DataStore& store, const string& studentId);
    // 绩点（4.0 制）：>=90 为 4.0，80-89 为 3.0，70-79 为 2.0，60-69 为 1.0，<60 为 0
    static double scoreToGpa(int score);
    static double gpaOf(DataStore& store, const string& studentId);
    // 班级总分排名（desc=true 降序，即总分从高到低）
    static vector<RankItem> rankByTotal(DataStore& store, const string& classId, bool desc);
    // 班级单科排名
    static vector<RankItem> rankBySubject(DataStore& store, const string& classId,
                                          const string& subjectId, bool desc);
    // 班级各科统计（含全班综合行，subjectId=""）
    static vector<SubjectStat> classStats(DataStore& store, const string& classId);
    // 成绩分布（优/良/中/及格/不及格 人数，跨全部科目）
    static vector<pair<string, int>> gradeDistribution(DataStore& store, const string& classId);
    // 分数段统计（某科）：[0-59,60-69,70-79,80-89,90-100]
    static vector<pair<string, int>> scoreSegments(DataStore& store,
                                                   const string& classId, const string& subjectId);
    // 班级名
    static string className(DataStore& store, const string& classId);
    // 科目名
    static string subjectName(DataStore& store, const string& subjectId);
};

// ============ 日志服务 ============
class LogService {
public:
    static void add(DataStore& store, User* u, const string& action, const string& detail);
    // 检索：关键词命中 账号/操作/内容；可限定账号、角色、日期前缀(YYYY-MM-DD)
    static vector<LogRecord> search(DataStore& store, const string& kw,
                                    const string& account, const string& role,
                                    const string& datePrefix);
    // 某用户登录记录
    static vector<LogRecord> loginRecordsOf(DataStore& store, const string& username);
    static bool exportAll(DataStore& store, string& outPath);
};

// ============ 导出服务 ============
class ExportService {
public:
    // 学生信息表
    static bool exportStudentInfo(DataStore& store, const vector<StudentUser*>& stus,
                                  const string& title, string& outPath);
    // 全科成绩单（含总分/平均分）
    static bool exportScoreSheet(DataStore& store, const string& classId, string& outPath);
    // 排名表（总分排名 + 各科排名）
    static bool exportRankings(DataStore& store, const string& classId, string& outPath);
    // 统计报表
    static bool exportStats(DataStore& store, const string& classId, string& outPath);
    // 学生个人成绩报表（含绩点、班级排名、单科排名）；subjectId 非空时只导出该单科
    static bool exportStudentReport(DataStore& store, StudentUser* s,
                                    const string& subjectId, string& outPath);
};
