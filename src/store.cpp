// store.cpp —— 数据存储层实现
#include "store.h"

string roleName(Role r) {
    switch (r) {
    case Role::Student: return "学生";
    case Role::Teacher: return "教师";
    case Role::Admin:   return "管理员";
    }
    return "未知";
}

string roleCode(Role r) {
    switch (r) {
    case Role::Student: return "S";
    case Role::Teacher: return "T";
    case Role::Admin:   return "A";
    }
    return "?";
}

Role parseRole(const string& s) {
    if (s == "S") return Role::Student;
    if (s == "T") return Role::Teacher;
    return Role::Admin;
}

// ================= 初始化 =================
void DataStore::initialize() {
    fs::create_directories(u8p(baseDir()) / "data");
    if (!fs::exists(dataPath("users.txt"))) {
        seedSampleData();   // 首次运行：生成示例数据
    } else {
        loadAll();
    }
}

void DataStore::loadAll() {
    loadUsers();
    loadSubjects();
    loadClasses();
    loadScores();
    loadLogs();
}

void DataStore::saveAll() {
    saveUsers();
    saveSubjects();
    saveClasses();
    saveScores();
    saveLogs();
}

// ================= 查询 =================
User* DataStore::findUser(const string& username) {
    for (auto& u : users)
        if (u->username() == username) return u.get();
    return nullptr;
}

StudentUser* DataStore::findStudent(const string& studentId) {
    for (auto& u : users) {
        if (u->role() != Role::Student) continue;
        auto* s = static_cast<StudentUser*>(u.get());
        if (s->studentId() == studentId) return s;
    }
    return nullptr;
}

vector<StudentUser*> DataStore::allStudents() const {
    vector<StudentUser*> out;
    for (auto& u : users)
        if (u->role() == Role::Student) out.push_back(static_cast<StudentUser*>(u.get()));
    return out;
}

vector<TeacherUser*> DataStore::allTeachers() const {
    vector<TeacherUser*> out;
    for (auto& u : users)
        if (u->role() == Role::Teacher) out.push_back(static_cast<TeacherUser*>(u.get()));
    return out;
}

Subject* DataStore::findSubject(const string& subjectId) {
    for (auto& s : subjects) if (s.id == subjectId) return &s;
    return nullptr;
}

Subject* DataStore::findSubjectByName(const string& name) {
    string n = trim(name);
    for (auto& s : subjects) if (s.name == n) return &s;
    return nullptr;
}

ClassInfo* DataStore::findClass(const string& classId) {
    for (auto& c : classes) if (c.id == classId) return &c;
    return nullptr;
}

map<string, int> DataStore::scoresOfStudent(const string& studentId) const {
    map<string, int> m;
    for (auto& sc : scores)
        if (sc.studentId == studentId) m[sc.subjectId] = sc.score;
    return m;
}

// ================= 日志 =================
void DataStore::addLog(const string& username, const string& role,
                       const string& action, const string& detail) {
    LogRecord r;
    r.time = nowStr();
    r.username = username;
    r.role = role;
    r.action = action;
    r.detail = detail;
    logs.push_back(r);
    saveLogs();   // 即时写盘，保证日志不丢失
}

// ================= 文件读写 =================
static string readFile(const fs::path& p) {
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs) return "";
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

static vector<string> readLines(const fs::path& p) {
    vector<string> lines;
    string content = readFile(p);
    if (content.empty()) return lines;
    std::istringstream iss(content);
    string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // 兼容 CRLF
        lines.push_back(stripBom(line));
    }
    return lines;
}

static bool writeLines(const fs::path& p, const vector<string>& lines) {
    std::ofstream ofs(p, std::ios::trunc);
    if (!ofs) return false;
    writeBom(ofs);
    for (auto& l : lines) ofs << l << '\n';
    ofs.close();
    return true;
}

void DataStore::loadUsers() {
    users.clear();
    for (auto& line : readLines(dataPath("users.txt"))) {
        if (trim(line).empty()) continue;
        vector<string> f = split(line, '|');
        while (f.size() < 6) f.push_back("");
        Role r = parseRole(f[2]);
        std::shared_ptr<User> u;
        if (r == Role::Student) {
            auto s = std::make_shared<StudentUser>();
            // 学生记录共 10 列：0账号 1密码 2角色 3姓名 4禁用 5学号 6性别 7年级 8班级 9联系方式
            while (f.size() < 10) f.push_back("");
            s->setStudentId(f[5]);
            s->setGender(f[6]);
            s->setGrade(f[7]);
            s->setClassId(f[8]);
            s->setContact(f[9]);
            u = s;
        } else if (r == Role::Teacher) {
            auto t = std::make_shared<TeacherUser>();
            if (f.size() > 5 && !f[5].empty()) {
                t->setClassIds(split(f[5], ','));
            }
            u = t;
        } else {
            u = std::make_shared<AdminUser>();
        }
        u->setUsername(f[0]);
        u->setPassword(f[1]);
        u->setName(f[3]);
        u->setDisabled(f[4] == "1");
        users.push_back(u);
    }
}

void DataStore::saveUsers() {
    vector<string> lines;
    for (auto& u : users) {
        string line = u->username() + "|" + u->password() + "|" + roleCode(u->role()) + "|"
                    + u->name() + "|" + (u->disabled() ? "1" : "0") + "|";
        if (u->role() == Role::Student) {
            auto* s = static_cast<StudentUser*>(u.get());
            line += s->studentId() + "|" + s->gender() + "|" + s->grade() + "|"
                  + s->classId() + "|" + s->contact();
        } else if (u->role() == Role::Teacher) {
            auto* t = static_cast<TeacherUser*>(u.get());
            for (size_t i = 0; i < t->classIds().size(); ++i) {
                if (i) line += ',';
                line += t->classIds()[i];
            }
        }
        lines.push_back(line);
    }
    writeLines(dataPath("users.txt"), lines);
}

void DataStore::loadSubjects() {
    subjects.clear();
    for (auto& line : readLines(dataPath("subjects.txt"))) {
        if (trim(line).empty()) continue;
        auto f = split(line, '|');
        if (f.size() < 2) continue;
        subjects.push_back({ trim(f[0]), trim(f[1]) });
    }
}

void DataStore::saveSubjects() {
    vector<string> lines;
    for (auto& s : subjects) lines.push_back(s.id + "|" + s.name);
    writeLines(dataPath("subjects.txt"), lines);
}

void DataStore::loadClasses() {
    classes.clear();
    for (auto& line : readLines(dataPath("classes.txt"))) {
        if (trim(line).empty()) continue;
        auto f = split(line, '|');
        if (f.size() < 2) continue;
        classes.push_back({ trim(f[0]), trim(f[1]) });
    }
}

void DataStore::saveClasses() {
    vector<string> lines;
    for (auto& c : classes) lines.push_back(c.id + "|" + c.name);
    writeLines(dataPath("classes.txt"), lines);
}

void DataStore::loadScores() {
    scores.clear();
    for (auto& line : readLines(dataPath("scores.txt"))) {
        if (trim(line).empty()) continue;
        auto f = split(line, '|');
        if (f.size() < 3) continue;
        ScoreRecord r;
        r.studentId = trim(f[0]);
        r.subjectId = trim(f[1]);
        try { r.score = std::stoi(trim(f[2])); } catch (...) { continue; }
        if (r.score < 0 || r.score > 100) continue;   // 容错：跳过非法数据
        scores.push_back(r);
    }
}

void DataStore::saveScores() {
    vector<string> lines;
    for (auto& r : scores)
        lines.push_back(r.studentId + "|" + r.subjectId + "|" + std::to_string(r.score));
    writeLines(dataPath("scores.txt"), lines);
}

void DataStore::loadLogs() {
    logs.clear();
    for (auto& line : readLines(dataPath("logs.txt"))) {
        if (trim(line).empty()) continue;
        auto f = split(line, '|');
        if (f.size() < 5) continue;
        LogRecord r;
        r.time = f[0];
        r.username = f[1];
        r.role = f[2];
        r.action = f[3];
        r.detail = f[4];
        logs.push_back(r);
    }
}

void DataStore::saveLogs() {
    vector<string> lines;
    for (auto& r : logs)
        lines.push_back(r.time + "|" + r.username + "|" + r.role + "|" + r.action + "|" + r.detail);
    writeLines(dataPath("logs.txt"), lines);
}

// ================= 备份 / 恢复 =================
bool DataStore::backup(const string& tag) {
    fs::path src = u8p(baseDir()) / "data";
    fs::path dst = u8p(baseDir()) / "backups" / tag;
    std::error_code ec;
    fs::create_directories(dst, ec);
    bool ok = true;
    for (auto& f : { "users.txt", "subjects.txt", "classes.txt", "scores.txt", "logs.txt" }) {
        fs::copy_file(src / f, dst / f, fs::copy_options::overwrite_existing, ec);
        if (ec) ok = false;
        ec.clear();
    }
    return ok;
}

bool DataStore::restore(const string& tag) {
    fs::path src = u8p(baseDir()) / "backups" / tag;
    fs::path dst = u8p(baseDir()) / "data";
    if (!fs::exists(src)) return false;
    std::error_code ec;
    bool ok = true;
    for (auto& f : { "users.txt", "subjects.txt", "classes.txt", "scores.txt", "logs.txt" }) {
        if (!fs::exists(src / f)) { ok = false; continue; }
        fs::copy_file(src / f, dst / f, fs::copy_options::overwrite_existing, ec);
        if (ec) ok = false;
        ec.clear();
    }
    if (ok) loadAll();   // 恢复后立即重载内存数据
    return ok;
}

vector<string> DataStore::listBackups() const {
    vector<string> out;
    fs::path dir = u8p(baseDir()) / "backups";
    std::error_code ec;
    if (fs::exists(dir)) {
        for (auto& e : fs::directory_iterator(dir, ec)) {
            if (e.is_directory()) out.push_back(e.path().filename().u8string());
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

// ================= 示例数据 =================
void DataStore::seedSampleData() {
    classes = {
        { "C01", "计算机2301班" },
        { "C02", "计算机2302班" }
    };
    subjects = {
        { "MATH01", "高等数学" },
        { "ENG01",  "大学英语" },
        { "CPP01",  "程序设计" },
        { "PHY01",  "大学物理" }
    };

    // 管理员
    auto admin = std::make_shared<AdminUser>();
    admin->setUsername("admin");
    admin->setPassword("123456");
    admin->setName("系统管理员");
    users.push_back(admin);

    // 教师
    auto t1 = std::make_shared<TeacherUser>();
    t1->setUsername("T001"); t1->setPassword("123456"); t1->setName("张伟");
    t1->setClassIds({ "C01", "C02" });
    users.push_back(t1);
    auto t2 = std::make_shared<TeacherUser>();
    t2->setUsername("T002"); t2->setPassword("123456"); t2->setName("李梅");
    t2->setClassIds({ "C02" });
    users.push_back(t2);

    // 学生：C01 班 10 人，C02 班 6 人
    struct Seed { string sid, name, gender, grade, classId, contact; };
    vector<Seed> seeds = {
        { "20230001", "王一",   "男", "2023", "C01", "13800000001" },
        { "20230002", "陈晨",   "女", "2023", "C01", "13800000002" },
        { "20230003", "刘洋",   "男", "2023", "C01", "13800000003" },
        { "20230004", "赵磊",   "男", "2023", "C01", "13800000004" },
        { "20230005", "孙悦",   "女", "2023", "C01", "13800000005" },
        { "20230006", "周杰",   "男", "2023", "C01", "13800000006" },
        { "20230007", "吴桐",   "女", "2023", "C01", "13800000007" },
        { "20230008", "郑爽",   "女", "2023", "C01", "13800000008" },
        { "20230009", "钱进",   "男", "2023", "C01", "13800000009" },
        { "20230010", "冯雪",   "女", "2023", "C01", "13800000010" },
        { "20240001", "蒋涛",   "男", "2024", "C02", "13900000001" },
        { "20240002", "沈梦",   "女", "2024", "C02", "13900000002" },
        { "20240003", "韩旭",   "男", "2024", "C02", "13900000003" },
        { "20240004", "杨帆",   "男", "2024", "C02", "13900000004" },
        { "20240005", "朱琳",   "女", "2024", "C02", "13900000005" },
        { "20240006", "秦凯",   "男", "2024", "C02", "13900000006" }
    };
    for (auto& sd : seeds) {
        auto s = std::make_shared<StudentUser>();
        s->setUsername(sd.sid);        // 学生账号 = 学号
        s->setPassword("123456");
        s->setName(sd.name);
        s->setStudentId(sd.sid);
        s->setGender(sd.gender);
        s->setGrade(sd.grade);
        s->setClassId(sd.classId);
        s->setContact(sd.contact);
        users.push_back(s);
    }

    // 生成确定性的示例成绩：保证分布有一定差异
    scores.clear();
    int idx = 0;
    for (auto& sd : seeds) {
        for (size_t j = 0; j < subjects.size(); ++j) {
            int score = 55 + (idx * 7 + (int)j * 13) % 46;   // 55..100
            ScoreRecord r;
            r.studentId = sd.sid;
            r.subjectId = subjects[j].id;
            r.score = score;
            scores.push_back(r);
        }
        idx++;
    }

    logs.clear();
    saveAll();
    addLog("system", "系统", "初始化", "首次运行，生成示例数据");
}
