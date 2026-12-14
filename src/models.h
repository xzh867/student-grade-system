// models.h —— 数据模型：三类用户（继承体系）、科目、班级、成绩、日志
#pragma once
#include "common.h"

// 用户角色
enum class Role { Student, Teacher, Admin };

// 角色中文名（用于界面与日志）
string roleName(Role r);
// 角色单字母代码（用于文件存储）：S/T/A
string roleCode(Role r);
Role parseRole(const string& s);

// 科目
struct Subject {
    string id;     // 科目编号，如 MATH01
    string name;   // 科目名称
};

// 班级
struct ClassInfo {
    string id;     // 班级编号，如 C01
    string name;   // 班级名称，如 计算机2301班
};

// 一条成绩记录
struct ScoreRecord {
    string studentId;   // 学号
    string subjectId;   // 科目编号
    int score = 0;      // 成绩 0-100
};

// 一条操作日志
struct LogRecord {
    string time;     // 操作时间
    string username; // 账号
    string role;     // 用户身份（中文）
    string action;   // 操作类型
    string detail;   // 操作内容
};

// ============ 用户继承体系 ============
// 基类 User：所有用户共有的账号属性
class User {
public:
    User() = default;
    User(const string& username, const string& password, const string& name, Role role)
        : username_(username), password_(password), name_(name), role_(role) {}
    virtual ~User() = default;

    const string& username() const { return username_; }
    const string& password() const { return password_; }
    const string& name() const { return name_; }
    Role role() const { return role_; }
    bool disabled() const { return disabled_; }

    void setUsername(const string& v) { username_ = v; }
    void setPassword(const string& p) { password_ = p; }
    void setName(const string& n) { name_ = n; }
    void setDisabled(bool b) { disabled_ = b; }

    // 角色中文名（虚函数：体现多态）
    virtual string roleName() const { return ::roleName(role_); }

protected:
    string username_;
    string password_;
    string name_;
    Role role_ = Role::Student;
    bool disabled_ = false;
};

// 学生用户：在基类之上追加学籍信息
class StudentUser : public User {
public:
    StudentUser() : User("", "", "", Role::Student) {}

    const string& studentId() const { return studentId_; }
    const string& gender() const { return gender_; }
    const string& grade() const { return grade_; }
    const string& classId() const { return classId_; }
    const string& contact() const { return contact_; }

    void setStudentId(const string& v) { studentId_ = v; }
    void setGender(const string& v) { gender_ = v; }
    void setGrade(const string& v) { grade_ = v; }
    void setClassId(const string& v) { classId_ = v; }
    void setContact(const string& v) { contact_ = v; }

    string roleName() const override { return "学生"; }

private:
    string studentId_;  // 学号
    string gender_;     // 性别
    string grade_;      // 年级，如 2023
    string classId_;    // 班级编号
    string contact_;    // 联系方式
};

// 教师（班主任）用户：可管辖多个班级
class TeacherUser : public User {
public:
    TeacherUser() : User("", "", "", Role::Teacher) {}

    const vector<string>& classIds() const { return classIds_; }
    void addClassId(const string& cid) {
        if (!hasClass(cid)) classIds_.push_back(cid);
    }
    void setClassIds(const vector<string>& v) { classIds_ = v; }
    bool hasClass(const string& cid) const {
        return std::find(classIds_.begin(), classIds_.end(), cid) != classIds_.end();
    }
    string roleName() const override { return "教师"; }

private:
    vector<string> classIds_;  // 所辖班级编号列表
};

// 超级管理员用户
class AdminUser : public User {
public:
    AdminUser() : User("", "", "", Role::Admin) {}
    string roleName() const override { return "管理员"; }
};
