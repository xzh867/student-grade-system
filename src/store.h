// store.h —— 数据存储层：全部数据在内存中维护，操作后写回 TXT 文件
#pragma once
#include "models.h"

class DataStore {
public:
    vector<std::shared_ptr<User>> users;      // 所有用户（学生/教师/管理员）
    vector<Subject> subjects;                 // 科目表
    vector<ClassInfo> classes;                // 班级表
    vector<ScoreRecord> scores;               // 成绩表
    vector<LogRecord> logs;                   // 操作日志

    // 初始化：确保 data 目录存在；若没有数据文件则生成示例数据
    void initialize();
    // 从磁盘加载全部数据
    void loadAll();
    // 把内存数据全部写回磁盘
    void saveAll();

    // ---------- 查询 ----------
    User* findUser(const string& username);
    StudentUser* findStudent(const string& studentId);
    vector<StudentUser*> allStudents() const;
    vector<TeacherUser*> allTeachers() const;
    Subject* findSubject(const string& subjectId);
    Subject* findSubjectByName(const string& name);
    ClassInfo* findClass(const string& classId);
    // 某学生全部成绩（科目ID -> 成绩）
    map<string, int> scoresOfStudent(const string& studentId) const;

    // ---------- 日志 ----------
    // 追加一条日志（内存 + 文件）
    void addLog(const string& username, const string& role, const string& action, const string& detail);

    // ---------- 持久化（供服务层按需写盘） ----------
    void saveUsers();
    void saveSubjects();
    void saveClasses();
    void saveScores();
    void saveLogs();

    // ---------- 备份 / 恢复 ----------
    // 把 data 目录整体备份到 backups/<tag>；tag 通常为时间戳
    bool backup(const string& tag);
    // 从 backups/<tag> 恢复数据并写回 data 目录
    bool restore(const string& tag);
    // 列出全部备份
    vector<string> listBackups() const;

private:
    // 生成一套可运行的示例数据（首次运行时调用）
    void seedSampleData();

    void loadUsers();
    void loadSubjects();
    void loadClasses();
    void loadScores();
    void loadLogs();
};
