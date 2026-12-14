// services.cpp —— 业务服务层实现
#include "services.h"

static bool writeUtf8File(const fs::path& p, const vector<string>& lines) {
    std::ofstream ofs(p, std::ios::trunc);
    if (!ofs) return false;
    writeBom(ofs);
    for (auto& l : lines) ofs << l << '\n';
    return true;
}

// 保留 1 位小数的字符串
static string fmt1(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v;
    return oss.str();
}

// ================= 认证服务 =================
bool AuthService::login(DataStore& store, const string& username, const string& pwd,
                        User*& out, string& err) {
    User* u = store.findUser(username);
    if (!u) { err = "账号不存在"; return false; }
    if (u->disabled()) { err = "该账号已被禁用，请联系管理员"; return false; }
    if (u->password() != pwd) { err = "密码错误"; return false; }
    out = u;
    store.addLog(username, u->roleName(), "登录", "登录成功");
    return true;
}

bool AuthService::changePassword(DataStore& store, User* u,
                                 const string& oldPwd, const string& newPwd, string& err) {
    if (u->password() != oldPwd) { err = "原密码不正确"; return false; }
    if (newPwd.size() < 4 || newPwd.size() > 20) { err = "新密码长度需为 4-20 位"; return false; }
    u->setPassword(newPwd);
    store.saveUsers();
    store.addLog(u->username(), u->roleName(), "修改密码", "修改个人登录密码");
    return true;
}

// ================= 学生信息服务 =================
vector<StudentUser*> StudentService::listByClass(DataStore& store, const string& classId) {
    vector<StudentUser*> out;
    for (auto* s : store.allStudents())
        if (s->classId() == classId) out.push_back(s);
    std::sort(out.begin(), out.end(),
              [](StudentUser* a, StudentUser* b) { return a->studentId() < b->studentId(); });
    return out;
}

vector<StudentUser*> StudentService::fuzzySearch(DataStore& store, const string& kw) {
    vector<StudentUser*> out;
    string k = toLower(trim(kw));
    for (auto* s : store.allStudents()) {
        if (k.empty() || toLower(s->studentId()).find(k) != string::npos
            || toLower(s->name()).find(k) != string::npos)
            out.push_back(s);
    }
    return out;
}

bool StudentService::updateInfo(DataStore& store, User* actor, StudentUser* s,
                                const string& field, const string& val, string& err) {
    string v = trim(val);
    if (field == "姓名") {
        if (v.empty()) { err = "姓名不能为空"; return false; }
        s->setName(v);
    } else if (field == "性别") {
        if (v != "男" && v != "女") { err = "性别只能为 男 或 女"; return false; }
        s->setGender(v);
    } else if (field == "年级") {
        if (v.empty()) { err = "年级不能为空"; return false; }
        s->setGrade(v);
    } else if (field == "班级") {
        if (!store.findClass(v)) { err = "班级不存在"; return false; }
        s->setClassId(v);
    } else if (field == "联系方式") {
        s->setContact(v);
    } else {
        err = "不支持的字段"; return false;
    }
    store.saveUsers();
    store.addLog(actor->username(), actor->roleName(), "修改学生信息",
                 "学号 " + s->studentId() + " 修改" + field + "为 " + v);
    return true;
}

bool StudentService::addStudent(DataStore& store, User* actor, const string& sid,
                                const string& name, const string& gender,
                                const string& grade, const string& classId,
                                const string& contact, string& err) {
    string s = trim(sid);
    if (s.empty()) { err = "学号不能为空"; return false; }
    if (store.findStudent(s) || store.findUser(s)) { err = "学号/账号已存在"; return false; }
    if (trim(name).empty()) { err = "姓名不能为空"; return false; }
    if (gender != "男" && gender != "女") { err = "性别只能为 男 或 女"; return false; }
    if (!store.findClass(classId)) { err = "班级不存在"; return false; }
    auto stu = std::make_shared<StudentUser>();
    stu->setUsername(s);
    stu->setPassword("123456");
    stu->setName(trim(name));
    stu->setStudentId(s);
    stu->setGender(gender);
    stu->setGrade(trim(grade));
    stu->setClassId(classId);
    stu->setContact(trim(contact));
    store.users.push_back(stu);
    store.saveUsers();
    store.addLog(actor->username(), actor->roleName(), "新增学生账号",
                 "学号 " + s + " 姓名 " + trim(name) + "，班级 " + classId);
    return true;
}

bool StudentService::removeStudent(DataStore& store, User* actor, const string& sid, string& err) {
    StudentUser* s = store.findStudent(sid);
    if (!s) { err = "未找到该学号的学生"; return false; }
    string name = s->name();
    store.users.erase(
        std::remove_if(store.users.begin(), store.users.end(),
                       [&](const std::shared_ptr<User>& u) { return u.get() == s; }),
        store.users.end());
    store.scores.erase(
        std::remove_if(store.scores.begin(), store.scores.end(),
                       [&](const ScoreRecord& r) { return r.studentId == sid; }),
        store.scores.end());
    store.saveAll();
    store.addLog(actor->username(), actor->roleName(), "删除学生账号",
                 "学号 " + sid + " 姓名 " + name + "（含其全部成绩）");
    return true;
}

bool StudentService::setDisabled(DataStore& store, User* actor, const string& username,
                                 bool disabled, string& err) {
    User* u = store.findUser(username);
    if (!u) { err = "账号不存在"; return false; }
    if (u->role() == Role::Admin) { err = "不能禁用管理员账号"; return false; }
    u->setDisabled(disabled);
    store.saveUsers();
    store.addLog(actor->username(), actor->roleName(),
                 disabled ? "禁用账号" : "启用账号", "账号 " + username);
    return true;
}

bool StudentService::resetPassword(DataStore& store, User* actor, const string& username,
                                   string& err) {
    User* u = store.findUser(username);
    if (!u) { err = "账号不存在"; return false; }
    u->setPassword("123456");
    store.saveUsers();
    store.addLog(actor->username(), actor->roleName(), "重置密码",
                 "账号 " + username + " 已重置为默认密码");
    return true;
}

// ================= 成绩服务 =================
bool ScoreService::setScore(DataStore& store, User* actor, const string& studentId,
                            const string& subjectId, int score, string& err) {
    if (!store.findStudent(studentId)) { err = "学号不存在"; return false; }
    if (!store.findSubject(subjectId)) { err = "科目不存在"; return false; }
    if (score < 0 || score > 100) { err = "成绩必须在 0-100 之间"; return false; }
    bool exist = false;
    for (auto& r : store.scores) {
        if (r.studentId == studentId && r.subjectId == subjectId) {
            exist = true;
            store.addLog(actor->username(), actor->roleName(), "修改成绩",
                         "学号 " + studentId + " 科目 " + subjectId
                         + "：" + std::to_string(r.score) + " -> " + std::to_string(score));
            r.score = score;
        }
    }
    if (!exist) {
        ScoreRecord r;
        r.studentId = studentId;
        r.subjectId = subjectId;
        r.score = score;
        store.scores.push_back(r);
        store.addLog(actor->username(), actor->roleName(), "录入成绩",
                     "学号 " + studentId + " 科目 " + subjectId + "：" + std::to_string(score));
    }
    store.saveScores();
    return true;
}

bool ScoreService::removeScore(DataStore& store, User* actor, const string& studentId,
                               const string& subjectId, string& err) {
    auto it = std::find_if(store.scores.begin(), store.scores.end(),
                           [&](const ScoreRecord& r) {
                               return r.studentId == studentId && r.subjectId == subjectId;
                           });
    if (it == store.scores.end()) { err = "该学生该科目没有成绩记录"; return false; }
    store.scores.erase(it);
    store.saveScores();
    store.addLog(actor->username(), actor->roleName(), "删除成绩",
                 "学号 " + studentId + " 科目 " + subjectId);
    return true;
}

bool ScoreService::clearStudentScores(DataStore& store, User* actor,
                                      const string& studentId, string& err) {
    if (!store.findStudent(studentId)) { err = "学号不存在"; return false; }
    size_t before = store.scores.size();
    store.scores.erase(
        std::remove_if(store.scores.begin(), store.scores.end(),
                       [&](const ScoreRecord& r) { return r.studentId == studentId; }),
        store.scores.end());
    size_t removed = before - store.scores.size();
    store.saveScores();
    store.addLog(actor->username(), actor->roleName(), "清理成绩",
                 "学号 " + studentId + "，清除成绩 " + std::to_string(removed) + " 条");
    return true;
}

// 内部辅助：导入单条成绩
static void importOne(DataStore& store, User* actor, const string& sid, const string& subId,
                      const string& scoreStr, const string& allowedClass, int lineNo,
                      int& imported, vector<string>& errors);

int ScoreService::importFromFile(DataStore& store, User* actor, const string& path,
                                 const string& allowedClass, vector<string>& errors) {
    std::ifstream ifs(u8p(path), std::ios::binary);
    // 相对路径时尝试相对程序目录解析，保证在任意工作目录下运行都能找到文件
    if (!ifs && !path.empty() && path[0] != '\\' && path[0] != '/'
        && !(path.size() > 1 && path[1] == ':')) {
        ifs.open(u8p(baseDir()) / u8p(path), std::ios::binary);
    }
    if (!ifs) { errors.push_back("无法打开文件：" + path); return 0; }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    std::istringstream iss(stripBom(oss.str()));
    string line;
    int lineNo = 0, imported = 0;
    string curSubject;    // 当前科目（文件头“科目: xxx”指定）
    while (std::getline(iss, line)) {
        lineNo++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        string t = trim(line);
        if (t.empty()) continue;
        if (t[0] == '#') continue;   // 注释行
        const string subjPrefix = "科目:";
        if (startsWith(t, subjPrefix)) {
            string sn = trim(t.substr(subjPrefix.size()));
            Subject* sub = store.findSubjectByName(sn);
            if (!sub) { errors.push_back("第 " + std::to_string(lineNo) + " 行：科目不存在（" + sn + "）"); curSubject.clear(); }
            else curSubject = sub->id;
            continue;
        }
        // 按空白切分
        std::istringstream ls(t);
        vector<string> tok;
        string w;
        while (ls >> w) tok.push_back(w);
        if (tok.size() == 2) {
            // 学号 成绩（科目取文件头）
            if (curSubject.empty()) { errors.push_back("第 " + std::to_string(lineNo) + " 行：缺少科目定义（请先写 科目: xxx）"); continue; }
            importOne(store, actor, tok[0], curSubject, tok[1], allowedClass, lineNo, imported, errors);
        } else if (tok.size() == 3) {
            // 学号 科目ID 成绩
            importOne(store, actor, tok[0], tok[1], tok[2], allowedClass, lineNo, imported, errors);
        } else {
            errors.push_back("第 " + std::to_string(lineNo) + " 行：格式错误（应为“学号 成绩”或“学号 科目ID 成绩”）");
        }
    }
    if (imported > 0) {
        store.saveScores();
        store.addLog(actor->username(), actor->roleName(), "批量导入成绩",
                     "文件 " + u8p(path).filename().u8string() + "，成功导入 " + std::to_string(imported) + " 条");
    }
    return imported;
}

static void importOne(DataStore& store, User* actor, const string& sid, const string& subId,
                      const string& scoreStr, const string& allowedClass, int lineNo,
                      int& imported, vector<string>& errors) {
    string tag = "第 " + std::to_string(lineNo) + " 行：";
    StudentUser* stu = store.findStudent(sid);
    if (!stu) { errors.push_back(tag + "学号不存在（" + sid + "）"); return; }
    if (!allowedClass.empty() && stu->classId() != allowedClass) {
        errors.push_back(tag + "学生 " + sid + " 不属于可导入的班级"); return;
    }
    if (!store.findSubject(subId)) {
        errors.push_back(tag + "科目不存在（" + subId + "）"); return;
    }
    int score = 0;
    try { score = std::stoi(scoreStr); }
    catch (...) { errors.push_back(tag + "成绩不是数字（" + scoreStr + "）"); return; }
    if (score < 0 || score > 100) {
        errors.push_back(tag + "成绩超出 0-100 区间（" + scoreStr + "）"); return;
    }
    bool exist = false;
    for (auto& r : store.scores)
        if (r.studentId == sid && r.subjectId == subId) { r.score = score; exist = true; }
    if (!exist) {
        ScoreRecord r;
        r.studentId = sid; r.subjectId = subId; r.score = score;
        store.scores.push_back(r);
    }
    imported++;
}

// ================= 统计 / 排名 / 绩点服务 =================
int StatService::totalScore(DataStore& store, const string& studentId) {
    int sum = 0;
    for (auto& kv : store.scoresOfStudent(studentId)) sum += kv.second;
    return sum;
}

double StatService::avgScore(DataStore& store, const string& studentId) {
    auto m = store.scoresOfStudent(studentId);
    if (m.empty()) return 0;
    int sum = 0;
    for (auto& kv : m) sum += kv.second;
    return (double)sum / m.size();
}

double StatService::scoreToGpa(int score) {
    if (score >= 90) return 4.0;
    if (score >= 80) return 3.0;
    if (score >= 70) return 2.0;
    if (score >= 60) return 1.0;
    return 0.0;
}

double StatService::gpaOf(DataStore& store, const string& studentId) {
    auto m = store.scoresOfStudent(studentId);
    if (m.empty()) return 0;
    double sum = 0;
    for (auto& kv : m) sum += scoreToGpa(kv.second);
    return sum / m.size();
}

vector<RankItem> StatService::rankByTotal(DataStore& store, const string& classId, bool desc) {
    vector<RankItem> items;
    for (auto* s : StudentService::listByClass(store, classId)) {
        RankItem it;
        it.student = s;
        it.total = totalScore(store, s->studentId());
        it.avg = avgScore(store, s->studentId());
        items.push_back(it);
    }
    if (desc)
        std::sort(items.begin(), items.end(), [](const RankItem& a, const RankItem& b) {
            if (a.total != b.total) return a.total > b.total;
            return a.avg > b.avg;
        });
    else
        std::sort(items.begin(), items.end(), [](const RankItem& a, const RankItem& b) {
            if (a.total != b.total) return a.total < b.total;
            return a.avg < b.avg;
        });
    for (size_t i = 0; i < items.size(); ++i) items[i].rank = (int)i + 1;
    return items;
}

vector<RankItem> StatService::rankBySubject(DataStore& store, const string& classId,
                                            const string& subjectId, bool desc) {
    vector<RankItem> items;
    for (auto* s : StudentService::listByClass(store, classId)) {
        auto m = store.scoresOfStudent(s->studentId());
        auto it = m.find(subjectId);
        if (it == m.end()) continue;   // 未录入该科的学生不参与排名
        RankItem r;
        r.student = s;
        r.total = it->second;
        r.avg = it->second;
        items.push_back(r);
    }
    if (desc)
        std::sort(items.begin(), items.end(), [](const RankItem& a, const RankItem& b) {
            return a.total > b.total;
        });
    else
        std::sort(items.begin(), items.end(), [](const RankItem& a, const RankItem& b) {
            return a.total < b.total;
        });
    for (size_t i = 0; i < items.size(); ++i) items[i].rank = (int)i + 1;
    return items;
}

vector<SubjectStat> StatService::classStats(DataStore& store, const string& classId) {
    auto stus = StudentService::listByClass(store, classId);
    vector<SubjectStat> out;
    // 各科统计
    for (auto& sub : store.subjects) {
        SubjectStat st;
        st.subjectName = sub.name;
        int sum = 0;
        for (auto* s : stus) {
            auto m = store.scoresOfStudent(s->studentId());
            auto it = m.find(sub.id);
            if (it == m.end()) continue;
            int sc = it->second;
            sum += sc;
            st.count++;
            st.maxScore = std::max(st.maxScore, sc);
            st.minScore = std::min(st.minScore, sc);
            if (sc >= 60) st.passCnt++; else st.failCnt++;
        }
        if (st.count > 0) {
            st.avg = (double)sum / st.count;
            st.passRate = (double)st.passCnt / st.count * 100.0;
        } else {
            st.maxScore = 0; st.minScore = 0;
        }
        out.push_back(st);
    }
    // 全班综合行
    SubjectStat all;
    all.subjectName = "全班综合";
    int sum = 0;
    for (auto* s : stus) {
        for (auto& kv : store.scoresOfStudent(s->studentId())) {
            int sc = kv.second;
            sum += sc;
            all.count++;
            all.maxScore = std::max(all.maxScore, sc);
            all.minScore = std::min(all.minScore, sc);
            if (sc >= 60) all.passCnt++; else all.failCnt++;
        }
    }
    if (all.count > 0) {
        all.avg = (double)sum / all.count;
        all.passRate = (double)all.passCnt / all.count * 100.0;
    } else { all.maxScore = 0; all.minScore = 0; }
    out.push_back(all);
    return out;
}

vector<pair<string, int>> StatService::gradeDistribution(DataStore& store, const string& classId) {
    map<string, int> bands = { {"优(90-100)", 0}, {"良(80-89)", 0}, {"中(70-79)", 0},
                               {"及格(60-69)", 0}, {"不及格(0-59)", 0} };
    auto stus = StudentService::listByClass(store, classId);
    for (auto* s : stus) {
        for (auto& kv : store.scoresOfStudent(s->studentId())) {
            int sc = kv.second;
            if (sc >= 90) bands["优(90-100)"]++;
            else if (sc >= 80) bands["良(80-89)"]++;
            else if (sc >= 70) bands["中(70-79)"]++;
            else if (sc >= 60) bands["及格(60-69)"]++;
            else bands["不及格(0-59)"]++;
        }
    }
    vector<pair<string, int>> out;
    for (auto& kv : bands) out.push_back(kv);
    return out;
}

vector<pair<string, int>> StatService::scoreSegments(DataStore& store, const string& classId,
                                                     const string& subjectId) {
    map<string, int> segs = { {"0-59", 0}, {"60-69", 0}, {"70-79", 0}, {"80-89", 0}, {"90-100", 0} };
    auto stus = StudentService::listByClass(store, classId);
    for (auto* s : stus) {
        auto m = store.scoresOfStudent(s->studentId());
        auto it = m.find(subjectId);
        if (it == m.end()) continue;
        int sc = it->second;
        if (sc >= 90) segs["90-100"]++;
        else if (sc >= 80) segs["80-89"]++;
        else if (sc >= 70) segs["70-79"]++;
        else if (sc >= 60) segs["60-69"]++;
        else segs["0-59"]++;
    }
    vector<pair<string, int>> out;
    for (auto& kv : segs) out.push_back(kv);
    return out;
}

string StatService::className(DataStore& store, const string& classId) {
    ClassInfo* c = store.findClass(classId);
    return c ? c->name : classId;
}

string StatService::subjectName(DataStore& store, const string& subjectId) {
    Subject* s = store.findSubject(subjectId);
    return s ? s->name : subjectId;
}

// ================= 日志服务 =================
void LogService::add(DataStore& store, User* u, const string& action, const string& detail) {
    if (u) store.addLog(u->username(), u->roleName(), action, detail);
    else store.addLog("system", "系统", action, detail);
}

vector<LogRecord> LogService::search(DataStore& store, const string& kw,
                                     const string& account, const string& role,
                                     const string& datePrefix) {
    vector<LogRecord> out;
    string k = toLower(trim(kw));
    for (auto& r : store.logs) {
        if (!account.empty() && r.username != account) continue;
        if (!role.empty() && r.role != role) continue;
        if (!datePrefix.empty() && !startsWith(r.time, datePrefix)) continue;
        if (!k.empty()) {
            string hay = toLower(r.username + " " + r.action + " " + r.detail);
            if (hay.find(k) == string::npos) continue;
        }
        out.push_back(r);
    }
    return out;
}

vector<LogRecord> LogService::loginRecordsOf(DataStore& store, const string& username) {
    vector<LogRecord> out;
    for (auto& r : store.logs)
        if (r.username == username && r.action.find("登录") != string::npos)
            out.push_back(r);
    return out;
}

bool LogService::exportAll(DataStore& store, string& outPath) {
    fs::path dir = exportDir("logs");
    outPath = (dir / u8p("操作日志_" + dateCompact() + ".txt")).u8string();
    vector<string> lines;
    lines.push_back("操作日志导出 时间：" + nowStr());
    lines.push_back("时间 | 账号 | 身份 | 操作 | 内容");
    lines.push_back("----------------------------------------");
    for (auto& r : store.logs)
        lines.push_back(r.time + " | " + r.username + " | " + r.role + " | " + r.action + " | " + r.detail);
    return writeUtf8File(u8p(outPath), lines);
}

// ================= 导出服务 =================
bool ExportService::exportStudentInfo(DataStore& store, const vector<StudentUser*>& stus,
                                      const string& title, string& outPath) {
    fs::path dir = exportDir("student_info");
    outPath = (dir / u8p("学生信息_" + title + "_" + dateCompact() + ".txt")).u8string();
    vector<string> lines;
    lines.push_back("学生信息表（" + title + "）  导出时间：" + nowStr());
    lines.push_back("学号|姓名|性别|年级|班级|联系方式");
    for (auto* s : stus)
        lines.push_back(s->studentId() + "|" + s->name() + "|" + s->gender() + "|"
                        + s->grade() + "|" + StatService::className(store, s->classId()) + "|" + s->contact());
    return writeUtf8File(u8p(outPath), lines);
}

bool ExportService::exportScoreSheet(DataStore& store, const string& classId, string& outPath) {
    fs::path dir = exportDir("scores");
    outPath = (dir / u8p("全科成绩单_" + classId + "_" + dateCompact() + ".txt")).u8string();
    auto stus = StudentService::listByClass(store, classId);
    vector<string> lines;
    lines.push_back("全科成绩单（" + StatService::className(store, classId) + "）  导出时间：" + nowStr());
    string head = "学号|姓名";
    for (auto& sub : store.subjects) head += "|" + sub.name;
    head += "|总分|平均分";
    lines.push_back(head);
    for (auto* s : stus) {
        auto m = store.scoresOfStudent(s->studentId());
        string row = s->studentId() + "|" + s->name();
        for (auto& sub : store.subjects) {
            auto it = m.find(sub.id);
            row += "|" + (it == m.end() ? "-" : std::to_string(it->second));
        }
        row += "|" + std::to_string(StatService::totalScore(store, s->studentId()))
             + "|" + fmt1(StatService::avgScore(store, s->studentId()));
        lines.push_back(row);
    }
    return writeUtf8File(u8p(outPath), lines);
}

bool ExportService::exportRankings(DataStore& store, const string& classId, string& outPath) {
    fs::path dir = exportDir("rankings");
    outPath = (dir / u8p("排名表_" + classId + "_" + dateCompact() + ".txt")).u8string();
    vector<string> lines;
    lines.push_back("排名表（" + StatService::className(store, classId) + "）  导出时间：" + nowStr());
    lines.push_back("");
    lines.push_back("【总分排名（降序）】");
    lines.push_back("名次|学号|姓名|总分|平均分");
    for (auto& it : StatService::rankByTotal(store, classId, true))
        lines.push_back(std::to_string(it.rank) + "|" + it.student->studentId() + "|"
                        + it.student->name() + "|" + std::to_string(it.total) + "|"
                        + fmt1(it.avg));
    for (auto& sub : store.subjects) {
        lines.push_back("");
        lines.push_back("【" + sub.name + " 单科排名（降序）】");
        lines.push_back("名次|学号|姓名|成绩");
        for (auto& it : StatService::rankBySubject(store, classId, sub.id, true))
            lines.push_back(std::to_string(it.rank) + "|" + it.student->studentId() + "|"
                            + it.student->name() + "|" + std::to_string(it.total));
    }
    return writeUtf8File(u8p(outPath), lines);
}

bool ExportService::exportStats(DataStore& store, const string& classId, string& outPath) {
    fs::path dir = exportDir("stats");
    outPath = (dir / u8p("统计报表_" + classId + "_" + dateCompact() + ".txt")).u8string();
    vector<string> lines;
    lines.push_back("班级统计报表（" + StatService::className(store, classId) + "）  导出时间：" + nowStr());
    lines.push_back("科目|人数|平均分|最高分|最低分|及格人数|不及格人数|及格率(%)");
    for (auto& st : StatService::classStats(store, classId))
        lines.push_back(st.subjectName + "|" + std::to_string(st.count) + "|" + fmt1(st.avg)
                        + "|" + std::to_string(st.maxScore) + "|" + std::to_string(st.minScore)
                        + "|" + std::to_string(st.passCnt) + "|" + std::to_string(st.failCnt)
                        + "|" + fmt1(st.passRate));
    return writeUtf8File(u8p(outPath), lines);
}

bool ExportService::exportStudentReport(DataStore& store, StudentUser* s,
                                        const string& subjectId, string& outPath) {
    fs::path dir = exportDir("personal");
    outPath = (dir / u8p("个人成绩报表_" + s->studentId() + "_" + dateCompact() + ".txt")).u8string();
    vector<string> lines;
    lines.push_back("个人成绩报表  导出时间：" + nowStr());
    lines.push_back("学号：" + s->studentId() + "  姓名：" + s->name());
    lines.push_back("性别：" + s->gender() + "  年级：" + s->grade()
                    + "  班级：" + StatService::className(store, s->classId())
                    + "  联系方式：" + s->contact());
    lines.push_back("");
    auto m = store.scoresOfStudent(s->studentId());
    if (subjectId.empty()) {
        lines.push_back("【各科成绩】");
        lines.push_back("科目|成绩|绩点");
        for (auto& sub : store.subjects) {
            auto it = m.find(sub.id);
            if (it == m.end()) continue;
            lines.push_back(sub.name + "|" + std::to_string(it->second)
                            + "|" + fmt1(StatService::scoreToGpa(it->second)));
        }
        lines.push_back("总分：" + std::to_string(StatService::totalScore(store, s->studentId())));
        lines.push_back("平均分：" + fmt1(StatService::avgScore(store, s->studentId())));
        lines.push_back("平均绩点：" + fmt1(StatService::gpaOf(store, s->studentId())));
        lines.push_back("");
        lines.push_back("【班级总分排名】");
        int myRank = 0;
        for (auto& it : StatService::rankByTotal(store, s->classId(), true))
            if (it.student->studentId() == s->studentId()) { myRank = it.rank; break; }
        lines.push_back("总分排名：" + std::to_string(myRank) + " / "
                        + std::to_string(StudentService::listByClass(store, s->classId()).size()));
        lines.push_back("");
        lines.push_back("【各科班级排名】");
        for (auto& sub : store.subjects) {
            auto it = m.find(sub.id);
            if (it == m.end()) continue;
            int rk = 0;
            for (auto& ri : StatService::rankBySubject(store, s->classId(), sub.id, true))
                if (ri.student->studentId() == s->studentId()) { rk = ri.rank; break; }
            lines.push_back(sub.name + "：" + std::to_string(rk) + " 名");
        }
    } else {
        // 单科报表
        Subject* sub = store.findSubject(subjectId);
        string subName = sub ? sub->name : subjectId;
        auto it = m.find(subjectId);
        lines.push_back("【" + subName + " 成绩】");
        if (it == m.end()) {
            lines.push_back("该科目暂无成绩记录");
        } else {
            lines.push_back("成绩：" + std::to_string(it->second)
                            + "   绩点：" + fmt1(StatService::scoreToGpa(it->second)));
            int rk = 0;
            for (auto& ri : StatService::rankBySubject(store, s->classId(), subjectId, true))
                if (ri.student->studentId() == s->studentId()) { rk = ri.rank; break; }
            lines.push_back("班级单科排名：" + std::to_string(rk) + " / "
                            + std::to_string(StatService::rankBySubject(store, s->classId(), subjectId, true).size()));
        }
    }
    return writeUtf8File(u8p(outPath), lines);
}
