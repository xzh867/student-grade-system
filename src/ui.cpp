// ui.cpp —— 控制台界面实现
#include "ui.h"

// ================= 公共界面辅助 =================
static void banner() {
    std::cout << "============================================\n";
    std::cout << "        学 生 成 绩 管 理 系 统\n";
    std::cout << "   面向对象程序设计（C++）课程实践项目\n";
    std::cout << "============================================\n";
}

static void showErr(const string& err) {
    if (!err.empty()) std::cout << "【提示】" << err << "\n";
}

// 从班级表选择班级，返回班级ID（取消返回空串）
static string pickClass(DataStore& store, const string& title) {
    if (store.classes.empty()) { std::cout << "暂无班级数据。\n"; return ""; }
    std::cout << title << "\n";
    for (size_t i = 0; i < store.classes.size(); ++i)
        std::cout << "  " << (i + 1) << ". " << store.classes[i].id
                  << "  " << store.classes[i].name << "\n";
    int c = readInt("请选择班级序号（0 取消）：", 0, (int)store.classes.size());
    if (c == 0) return "";
    return store.classes[c - 1].id;
}

// 教师选择自己管辖的班级
static string pickTeacherClass(DataStore& store, TeacherUser* t) {
    if (t->classIds().empty()) { std::cout << "您暂无管辖班级，请联系管理员分配。\n"; return ""; }
    if (t->classIds().size() == 1) return t->classIds()[0];
    std::cout << "请选择班级：\n";
    for (size_t i = 0; i < t->classIds().size(); ++i)
        std::cout << "  " << (i + 1) << ". " << StatService::className(store, t->classIds()[i]) << "\n";
    int c = readInt("请选择班级序号（0 取消）：", 0, (int)t->classIds().size());
    if (c == 0) return "";
    return t->classIds()[c - 1];
}

// 选择科目，返回科目ID（取消返回空串）
static string pickSubject(DataStore& store, const string& title) {
    if (store.subjects.empty()) { std::cout << "暂无科目数据。\n"; return ""; }
    std::cout << title << "\n";
    for (size_t i = 0; i < store.subjects.size(); ++i)
        std::cout << "  " << (i + 1) << ". " << store.subjects[i].id
                  << "  " << store.subjects[i].name << "\n";
    int c = readInt("请选择科目序号（0 取消）：", 0, (int)store.subjects.size());
    if (c == 0) return "";
    return store.subjects[c - 1].id;
}

// 选择升降序：true=降序
static bool pickOrder() {
    std::cout << "排序方式：1. 降序（高分在前）  2. 升序（低分在前）\n";
    int c = readInt("请选择：", 1, 2);
    return c == 1;
}

static void printStudents(DataStore& store, const vector<StudentUser*>& stus) {
    if (stus.empty()) { std::cout << "（无学生数据）\n"; return; }
    std::cout << "学号      | 姓名 | 性别 | 年级 | 班级          | 联系方式\n";
    std::cout << "----------+------+------+------+---------------+------------\n";
    for (auto* s : stus)
        std::cout << s->studentId() << " | " << s->name() << " | " << s->gender()
                  << " | " << s->grade() << " | "
                  << StatService::className(store, s->classId()) << " | " << s->contact() << "\n";
    std::cout << "共 " << stus.size() << " 人\n";
}

static void printRankItems(DataStore& store, const vector<RankItem>& items, bool withSubject) {
    if (items.empty()) { std::cout << "（无数据）\n"; return; }
    if (withSubject) {
        std::cout << "名次 | 学号      | 姓名 | 成绩\n";
        for (auto& it : items)
            std::cout << "  " << it.rank << "  | " << it.student->studentId() << " | "
                      << it.student->name() << " | " << it.total << "\n";
    } else {
        std::cout << "名次 | 学号      | 姓名 | 总分 | 平均分\n";
        for (auto& it : items)
            std::cout << "  " << it.rank << "  | " << it.student->studentId() << " | "
                      << it.student->name() << " | " << it.total << " | "
                      << std::fixed << std::setprecision(1) << it.avg << "\n";
    }
}

static void printStats(const vector<SubjectStat>& stats) {
    std::cout << "科目      | 人数 | 平均分 | 最高分 | 最低分 | 及格 | 不及格 | 及格率\n";
    std::cout << "----------+------+--------+--------+--------+------+--------+--------\n";
    for (auto& st : stats)
        std::cout << st.subjectName << " | " << st.count << " | "
                  << std::fixed << std::setprecision(1) << st.avg << " | "
                  << st.maxScore << " | " << st.minScore << " | "
                  << st.passCnt << " | " << st.failCnt << " | "
                  << std::fixed << std::setprecision(1) << st.passRate << "%\n";
}

static void printLogs(const vector<LogRecord>& logs, int limit) {
    if (logs.empty()) { std::cout << "（暂无日志）\n"; return; }
    int n = (int)logs.size();
    int from = std::max(0, n - limit);
    for (int i = from; i < n; ++i)
        std::cout << logs[i].time << " | " << logs[i].username << " | " << logs[i].role
                  << " | " << logs[i].action << " | " << logs[i].detail << "\n";
    if (limit > 0 && n > limit)
        std::cout << "……共 " << n << " 条，仅显示最近 " << limit << " 条\n";
}

// 学生成绩表
static void printStudentScores(DataStore& store, StudentUser* s) {
    auto m = store.scoresOfStudent(s->studentId());
    std::cout << "科目 | 成绩 | 绩点\n";
    std::cout << "-----+------+------\n";
    for (auto& sub : store.subjects) {
        auto it = m.find(sub.id);
        if (it == m.end()) continue;
        std::cout << sub.name << " | " << it->second << " | "
                  << std::fixed << std::setprecision(1) << StatService::scoreToGpa(it->second) << "\n";
    }
    std::cout << "总分：" << StatService::totalScore(store, s->studentId())
              << "   平均分：" << std::fixed << std::setprecision(1)
              << StatService::avgScore(store, s->studentId())
              << "   平均绩点：" << std::fixed << std::setprecision(1)
              << StatService::gpaOf(store, s->studentId()) << "\n";
}

// ================= 学生菜单（只读） =================
static void studentMenu(DataStore& store, StudentUser* s) {
    while (true) {
        clearScreen();
        banner();
        std::cout << "===== 学生菜单（" << s->name() << " " << s->studentId() << "）=====\n";
        std::cout << "1. 查看个人信息\n";
        std::cout << "2. 查看个人成绩\n";
        std::cout << "3. 查看绩点与班级排名\n";
        std::cout << "4. 查看个人登录记录\n";
        std::cout << "5. 修改登录密码\n";
        std::cout << "6. 导出个人成绩报表\n";
        std::cout << "0. 退出登录\n";
        int c = readInt("请选择：", 0, 6);
        if (c == 0) break;
        if (c == 1) {
            std::cout << "学号：" << s->studentId() << "  姓名：" << s->name() << "\n";
            std::cout << "性别：" << s->gender() << "  年级：" << s->grade() << "\n";
            std::cout << "班级：" << StatService::className(store, s->classId())
                      << "  联系方式：" << s->contact() << "\n";
        } else if (c == 2) {
            printStudentScores(store, s);
        } else if (c == 3) {
            bool desc = pickOrder();
            std::cout << "\n【班级总分排名】\n";
            printRankItems(store, StatService::rankByTotal(store, s->classId(), desc), false);
            std::cout << "\n【单科排名】\n";
            for (auto& sub : store.subjects) {
                std::cout << "— " << sub.name << " —\n";
                printRankItems(store, StatService::rankBySubject(store, s->classId(), sub.id, desc), true);
            }
        } else if (c == 4) {
            auto recs = LogService::loginRecordsOf(store, s->username());
            printLogs(recs, 10);
        } else if (c == 5) {
            string oldPwd = readLine("原密码：");
            string newPwd = readLine("新密码（4-20 位）：");
            string err;
            if (AuthService::changePassword(store, s, oldPwd, newPwd, err)) {
                std::cout << "密码修改成功。\n";
            } else showErr(err);
        } else if (c == 6) {
            std::cout << "1. 导出全部成绩报表  2. 导出单科成绩报表\n";
            int k = readInt("请选择：", 1, 2);
            string sid2 = "";
            if (k == 2) {
                sid2 = pickSubject(store, "请选择要导出的科目：");
                if (sid2.empty()) { std::cout << "已取消。\n"; pause(); continue; }
            }
            string outPath;
            if (ExportService::exportStudentReport(store, s, sid2, outPath))
                std::cout << "导出成功：" << outPath << "\n";
            else
                std::cout << "导出失败。\n";
            LogService::add(store, s, "导出报表", "导出个人成绩报表（" + (sid2.empty() ? string("全部") : sid2) + "）");
        }
        pause();
    }
}

// ================= 教师菜单 =================
static void teacherStudentInfo(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    while (true) {
        clearScreen();
        std::cout << "===== 学生信息管理（" << StatService::className(store, cid) << "）=====\n";
        std::cout << "1. 查看班级学生列表\n";
        std::cout << "2. 模糊检索学生\n";
        std::cout << "3. 编辑学生信息\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 3);
        if (c == 0) break;
        if (c == 1) {
            printStudents(store, StudentService::listByClass(store, cid));
            pause();
        } else if (c == 2) {
            string kw = readLine("输入检索关键词（学号/姓名，空为全部）：");
            auto res = StudentService::fuzzySearch(store, kw);
            // 仅显示本班
            vector<StudentUser*> mine;
            for (auto* s : res) if (s->classId() == cid) mine.push_back(s);
            printStudents(store, mine);
            pause();
        } else if (c == 3) {
            string sid = readLine("输入要编辑的学生学号：");
            StudentUser* s = store.findStudent(sid);
            if (!s || s->classId() != cid) { showErr("该学号不存在或不属于您的班级"); pause(); continue; }
            std::cout << "可编辑字段：1. 姓名  2. 性别  3. 年级  4. 联系方式\n";
            int f = readInt("请选择：", 1, 4);
            string field = (f == 1 ? "姓名" : f == 2 ? "性别" : f == 3 ? "年级" : "联系方式");
            string val = readLine("请输入新的" + field + "：");
            string err;
            if (StudentService::updateInfo(store, t, s, field, val, err))
                std::cout << "修改成功。\n";
            else showErr(err);
            pause();
        }
    }
}

static void teacherScoreManage(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    while (true) {
        clearScreen();
        std::cout << "===== 成绩管理（" << StatService::className(store, cid) << "）=====\n";
        std::cout << "1. 录入 / 修改成绩\n";
        std::cout << "2. 删除某学生某科成绩\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 2);
        if (c == 0) break;
        string sid = readLine("学号：");
        StudentUser* s = store.findStudent(sid);
        if (!s || s->classId() != cid) { showErr("该学号不存在或不属于您的班级"); pause(); continue; }
        if (c == 1) {
            string subId = pickSubject(store, "选择科目：");
            if (subId.empty()) { pause(); continue; }
            int score = readInt("成绩（0-100）：", 0, 100);
            string err;
            if (ScoreService::setScore(store, t, sid, subId, score, err))
                std::cout << "成绩保存成功。\n";
            else showErr(err);
        } else if (c == 2) {
            string subId = pickSubject(store, "选择科目：");
            if (subId.empty()) { pause(); continue; }
            string err;
            if (ScoreService::removeScore(store, t, sid, subId, err))
                std::cout << "删除成功。\n";
            else showErr(err);
        }
        pause();
    }
}

static void teacherRank(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    bool desc = pickOrder();
    clearScreen();
    std::cout << "===== 排名（" << StatService::className(store, cid)
              << "，" << (desc ? "降序" : "升序") << "）=====\n";
    std::cout << "\n【总分 / 平均分排名】\n";
    printRankItems(store, StatService::rankByTotal(store, cid, desc), false);
    std::cout << "\n【单科排名】\n";
    for (auto& sub : store.subjects) {
        std::cout << "— " << sub.name << " —\n";
        printRankItems(store, StatService::rankBySubject(store, cid, sub.id, desc), true);
    }
    pause();
}

static void teacherStat(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    clearScreen();
    std::cout << "===== 班级统计（" << StatService::className(store, cid) << "）=====\n";
    printStats(StatService::classStats(store, cid));
    // 统计数据持久化保存
    string outPath;
    if (ExportService::exportStats(store, cid, outPath))
        std::cout << "统计报表已持久化保存：" << outPath << "\n";
    pause();
}

static void teacherVisual(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    clearScreen();
    std::cout << "班级：" << StatService::className(store, cid) << "\n";
    Visualizer::pie("成绩分布", StatService::gradeDistribution(store, cid));
    string subId = pickSubject(store, "选择分数段柱状图的科目：");
    if (subId.empty()) return;
    Visualizer::bar(subId + " 分数段人数", StatService::scoreSegments(store, cid, subId));
    pause();
}

static void teacherImport(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    std::cout << "导入文件格式说明：\n";
    std::cout << "  # 注释行以 # 开头；第一行可用“科目: 科目名称”指定科目\n";
    std::cout << "  # 之后每行：学号 成绩    或    学号 科目ID 成绩\n";
    string path = readLine("请输入成绩文件路径（支持绝对/相对路径）：");
    vector<string> errors;
    int n = ScoreService::importFromFile(store, t, path, cid, errors);
    std::cout << "成功导入 " << n << " 条成绩。\n";
    if (!errors.empty()) {
        std::cout << "以下行未导入（原因）：\n";
        for (auto& e : errors) std::cout << "  " << e << "\n";
    }
    pause();
}

static void teacherExport(DataStore& store, TeacherUser* t) {
    string cid = pickTeacherClass(store, t);
    if (cid.empty()) return;
    while (true) {
        clearScreen();
        std::cout << "===== 批量导出（" << StatService::className(store, cid) << "）=====\n";
        std::cout << "1. 导出学生信息\n";
        std::cout << "2. 导出全科成绩单\n";
        std::cout << "3. 导出排名表\n";
        std::cout << "4. 导出统计报表\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 4);
        if (c == 0) break;
        string outPath;
        bool ok = false;
        if (c == 1) {
            ok = ExportService::exportStudentInfo(store, StudentService::listByClass(store, cid), cid, outPath);
            LogService::add(store, t, "导出数据", "导出班级学生信息（" + cid + "）");
        } else if (c == 2) {
            ok = ExportService::exportScoreSheet(store, cid, outPath);
            LogService::add(store, t, "导出数据", "导出全科成绩单（" + cid + "）");
        } else if (c == 3) {
            ok = ExportService::exportRankings(store, cid, outPath);
            LogService::add(store, t, "导出数据", "导出排名表（" + cid + "）");
        } else if (c == 4) {
            ok = ExportService::exportStats(store, cid, outPath);
            LogService::add(store, t, "导出数据", "导出统计报表（" + cid + "）");
        }
        if (ok) std::cout << "导出成功：" << outPath << "\n";
        else std::cout << "导出失败。\n";
        pause();
    }
}

static void teacherMenu(DataStore& store, TeacherUser* t) {
    while (true) {
        clearScreen();
        banner();
        std::cout << "===== 教师菜单（" << t->name() << " " << t->username() << "）=====\n";
        std::cout << "1. 学生信息管理（查询 / 检索 / 编辑）\n";
        std::cout << "2. 成绩管理（录入 / 修改 / 删除）\n";
        std::cout << "3. 排名管理（总分 / 单科，升降序）\n";
        std::cout << "4. 班级数据统计\n";
        std::cout << "5. 数据可视化（饼图 / 柱状图）\n";
        std::cout << "6. 批量导入成绩\n";
        std::cout << "7. 批量导出数据\n";
        std::cout << "8. 修改登录密码\n";
        std::cout << "0. 退出登录\n";
        int c = readInt("请选择：", 0, 8);
        if (c == 0) break;
        switch (c) {
        case 1: teacherStudentInfo(store, t); break;
        case 2: teacherScoreManage(store, t); break;
        case 3: teacherRank(store, t); break;
        case 4: teacherStat(store, t); break;
        case 5: teacherVisual(store, t); break;
        case 6: teacherImport(store, t); break;
        case 7: teacherExport(store, t); break;
        case 8: {
            string oldPwd = readLine("原密码：");
            string newPwd = readLine("新密码（4-20 位）：");
            string err;
            if (AuthService::changePassword(store, t, oldPwd, newPwd, err)) {
                std::cout << "密码修改成功。\n";
            } else showErr(err);
            pause();
        } break;
        }
    }
}

// ================= 管理员菜单 =================
static void adminAccountManage(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        std::cout << "===== 账号管理 =====\n";
        std::cout << "1. 新增学生账号（单个）\n";
        std::cout << "2. 批量新增学生账号（连续录入）\n";
        std::cout << "3. 新增教师账号\n";
        std::cout << "4. 删除学生账号\n";
        std::cout << "5. 禁用 / 启用账号\n";
        std::cout << "6. 重置账号密码\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 6);
        if (c == 0) break;
        string err;
        if (c == 1) {
            string sid = readLine("学号（账号默认=学号）：");
            string name = readLine("姓名：");
            string gender = readLine("性别（男/女）：");
            string grade = readLine("年级：");
            string cid = pickClass(store, "选择班级：");
            if (cid.empty()) { pause(); continue; }
            string contact = readLine("联系方式：");
            if (StudentService::addStudent(store, a, sid, name, gender, grade, cid, contact, err))
                std::cout << "新增成功，初始密码 123456。\n";
            else showErr(err);
        } else if (c == 2) {
            int n = 0;
            while (true) {
                string sid = readLine("学号（直接回车结束批量录入）：");
                if (sid.empty()) break;
                string name = readLine("  姓名：");
                string gender = readLine("  性别（男/女）：");
                string grade = readLine("  年级：");
                string cid = pickClass(store, "  选择班级：");
                if (cid.empty()) break;
                string contact = readLine("  联系方式：");
                if (StudentService::addStudent(store, a, sid, name, gender, grade, cid, contact, err)) {
                    std::cout << "  ✓ " << sid << " " << name << " 新增成功\n";
                    n++;
                } else showErr(err);
            }
            std::cout << "本次共新增 " << n << " 个学生账号。\n";
        } else if (c == 3) {
            string uid = readLine("教师账号（如 T003）：");
            if (store.findUser(uid)) { showErr("账号已存在"); pause(); continue; }
            string name = readLine("姓名：");
            string cid = pickClass(store, "选择管辖班级（可多选，请输入序号，多个以逗号分隔，如 1,2）：");
            // 简化为单选；多班教师在示例数据中已有
            if (cid.empty()) { pause(); continue; }
            auto t = std::make_shared<TeacherUser>();
            t->setUsername(uid);
            t->setPassword("123456");
            t->setName(name);
            vector<string> ids;
            ids.push_back(cid);
            t->setClassIds(ids);
            store.users.push_back(t);
            store.saveUsers();
            store.addLog(a->username(), a->roleName(), "新增教师账号",
                         "账号 " + uid + " 姓名 " + name + "，管辖班级 " + cid);
            std::cout << "新增成功，初始密码 123456。\n";
        } else if (c == 4) {
            string sid = readLine("要删除的学生学号：");
            if (StudentService::removeStudent(store, a, sid, err))
                std::cout << "删除成功（含其全部成绩）。\n";
            else showErr(err);
        } else if (c == 5) {
            string uid = readLine("账号（学生/教师）：");
            std::cout << "1. 禁用  2. 启用\n";
            int k = readInt("请选择：", 1, 2);
            if (StudentService::setDisabled(store, a, uid, k == 1, err))
                std::cout << (k == 1 ? "已禁用。" : "已启用。") << "\n";
            else showErr(err);
        } else if (c == 6) {
            string uid = readLine("账号（学生/教师）：");
            if (StudentService::resetPassword(store, a, uid, err))
                std::cout << "已重置为默认密码 123456。\n";
            else showErr(err);
        }
        pause();
    }
}

static void adminStudentManage(DataStore& store, AdminUser* a) {
    string cid = pickClass(store, "选择班级（查看该班学生）：");
    if (cid.empty()) return;
    while (true) {
        clearScreen();
        std::cout << "===== 学生信息管理（" << StatService::className(store, cid) << "）=====\n";
        std::cout << "1. 查看班级学生列表\n";
        std::cout << "2. 模糊检索学生\n";
        std::cout << "3. 编辑学生信息\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 3);
        if (c == 0) break;
        if (c == 1) {
            printStudents(store, StudentService::listByClass(store, cid));
            pause();
        } else if (c == 2) {
            string kw = readLine("输入检索关键词（学号/姓名，空为全部）：");
            auto res = StudentService::fuzzySearch(store, kw);
            vector<StudentUser*> mine;
            for (auto* s : res) if (s->classId() == cid) mine.push_back(s);
            printStudents(store, mine);
            pause();
        } else if (c == 3) {
            string sid = readLine("输入要编辑的学生学号：");
            StudentUser* s = store.findStudent(sid);
            if (!s || s->classId() != cid) { showErr("该学号不存在或不在该班级"); pause(); continue; }
            std::cout << "可编辑字段：1. 姓名  2. 性别  3. 年级  4. 班级  5. 联系方式\n";
            int f = readInt("请选择：", 1, 5);
            string field = (f == 1 ? "姓名" : f == 2 ? "性别" : f == 3 ? "年级" : f == 4 ? "班级" : "联系方式");
            string val = readLine("请输入新的" + field + "：");
            string err;
            if (StudentService::updateInfo(store, a, s, field, val, err))
                std::cout << "修改成功。\n";
            else showErr(err);
            pause();
        }
    }
}

static void adminScoreManage(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        std::cout << "===== 成绩数据管理 =====\n";
        std::cout << "1. 录入 / 修改成绩\n";
        std::cout << "2. 删除某学生某科成绩\n";
        std::cout << "3. 清理某学生全部成绩\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 3);
        if (c == 0) break;
        string sid = readLine("学号：");
        if (!store.findStudent(sid)) { showErr("学号不存在"); pause(); continue; }
        string err;
        if (c == 1) {
            string subId = pickSubject(store, "选择科目：");
            if (subId.empty()) { pause(); continue; }
            int score = readInt("成绩（0-100）：", 0, 100);
            if (ScoreService::setScore(store, a, sid, subId, score, err))
                std::cout << "成绩保存成功。\n";
            else showErr(err);
        } else if (c == 2) {
            string subId = pickSubject(store, "选择科目：");
            if (subId.empty()) { pause(); continue; }
            if (ScoreService::removeScore(store, a, sid, subId, err))
                std::cout << "删除成功。\n";
            else showErr(err);
        } else if (c == 3) {
            if (confirm("确认清理该学生全部成绩？"))
                ScoreService::clearStudentScores(store, a, sid, err);
        }
        pause();
    }
}

static void adminClassSubject(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        std::cout << "===== 班级与科目管理 =====\n";
        std::cout << "1. 查看班级列表\n";
        std::cout << "2. 新增班级\n";
        std::cout << "3. 删除班级\n";
        std::cout << "4. 查看科目列表\n";
        std::cout << "5. 新增科目\n";
        std::cout << "6. 删除科目（同时删除相关成绩）\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 6);
        if (c == 0) break;
        if (c == 1) {
            for (auto& cl : store.classes)
                std::cout << cl.id << "  " << cl.name << "\n";
            if (store.classes.empty()) std::cout << "（暂无班级）\n";
        } else if (c == 2) {
            string id = readLine("班级编号（如 C03）：");
            string name = readLine("班级名称（如 计算机2303班）：");
            if (store.findClass(id)) { showErr("班级编号已存在"); }
            else {
                store.classes.push_back({ id, name });
                store.saveClasses();
                store.addLog(a->username(), a->roleName(), "新增班级", id + " " + name);
                std::cout << "新增成功。\n";
            }
        } else if (c == 3) {
            string id = readLine("班级编号：");
            if (!store.findClass(id)) { showErr("班级不存在"); }
            else {
                bool hasStudent = false;
                for (auto* s : store.allStudents()) if (s->classId() == id) hasStudent = true;
                if (hasStudent) { showErr("该班级仍有学生，无法删除（请先调整学生班级）"); }
                else {
                    store.classes.erase(
                        std::remove_if(store.classes.begin(), store.classes.end(),
                                       [&](const ClassInfo& cl) { return cl.id == id; }),
                        store.classes.end());
                    store.saveClasses();
                    store.addLog(a->username(), a->roleName(), "删除班级", id);
                    std::cout << "删除成功。\n";
                }
            }
        } else if (c == 4) {
            for (auto& sub : store.subjects)
                std::cout << sub.id << "  " << sub.name << "\n";
            if (store.subjects.empty()) std::cout << "（暂无科目）\n";
        } else if (c == 5) {
            string id = readLine("科目编号（如 MATH02）：");
            string name = readLine("科目名称：");
            if (store.findSubject(id)) { showErr("科目编号已存在"); }
            else {
                store.subjects.push_back({ id, name });
                store.saveSubjects();
                store.addLog(a->username(), a->roleName(), "新增科目", id + " " + name);
                std::cout << "新增成功。\n";
            }
        } else if (c == 6) {
            string id = readLine("科目编号：");
            if (!store.findSubject(id)) { showErr("科目不存在"); }
            else {
                store.subjects.erase(
                    std::remove_if(store.subjects.begin(), store.subjects.end(),
                                   [&](const Subject& sub) { return sub.id == id; }),
                    store.subjects.end());
                store.scores.erase(
                    std::remove_if(store.scores.begin(), store.scores.end(),
                                   [&](const ScoreRecord& r) { return r.subjectId == id; }),
                    store.scores.end());
                store.saveSubjects();
                store.saveScores();
                store.addLog(a->username(), a->roleName(), "删除科目", id + "（含相关成绩）");
                std::cout << "删除成功。\n";
            }
        }
        pause();
    }
}

static void adminLogManage(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        std::cout << "===== 操作日志管理 =====\n";
        std::cout << "1. 查看最近日志\n";
        std::cout << "2. 检索日志\n";
        std::cout << "3. 导出日志\n";
        std::cout << "4. 清空日志\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 4);
        if (c == 0) break;
        if (c == 1) {
            printLogs(store.logs, 30);
        } else if (c == 2) {
            string kw = readLine("关键词（账号/操作/内容，空为不限）：");
            string account = readLine("限定账号（空为不限）：");
            string role = readLine("限定身份（学生/教师/管理员，空为不限）：");
            string date = readLine("限定日期（YYYY-MM-DD，空为不限）：");
            auto res = LogService::search(store, kw, account, role, date);
            printLogs(res, 0);
            std::cout << "共 " << res.size() << " 条。\n";
        } else if (c == 3) {
            string outPath;
            if (LogService::exportAll(store, outPath))
                std::cout << "导出成功：" << outPath << "\n";
            else std::cout << "导出失败。\n";
            LogService::add(store, a, "导出日志", "导出全部操作日志");
        } else if (c == 4) {
            if (confirm("确认清空全部操作日志？此操作不可恢复")) {
                store.logs.clear();
                store.saveLogs();
                store.addLog(a->username(), a->roleName(), "清空日志", "清空全部操作日志");
                std::cout << "日志已清空。\n";
            }
        }
        pause();
    }
}

static void adminBackup(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        std::cout << "===== 数据备份与恢复 =====\n";
        std::cout << "1. 创建备份\n";
        std::cout << "2. 查看备份列表\n";
        std::cout << "3. 恢复备份\n";
        std::cout << "0. 返回\n";
        int c = readInt("请选择：", 0, 3);
        if (c == 0) break;
        if (c == 1) {
            string tag = dateCompact();
            if (store.backup(tag)) {
                std::cout << "备份成功：" << u8p(baseDir()).u8string() << "\\backups\\" << tag << "\n";
                store.addLog(a->username(), a->roleName(), "创建备份", tag);
            } else std::cout << "备份失败。\n";
        } else if (c == 2) {
            auto list = store.listBackups();
            if (list.empty()) std::cout << "（暂无备份）\n";
            for (auto& t : list) std::cout << "  " << t << "\n";
        } else if (c == 3) {
            auto list = store.listBackups();
            if (list.empty()) { std::cout << "（暂无备份）\n"; pause(); continue; }
            for (size_t i = 0; i < list.size(); ++i)
                std::cout << "  " << (i + 1) << ". " << list[i] << "\n";
            int k = readInt("选择要恢复的备份序号（0 取消）：", 0, (int)list.size());
            if (k > 0 && confirm("恢复将覆盖当前全部数据，确认继续？")) {
                if (store.restore(list[k - 1])) {
                    std::cout << "恢复成功。\n";
                    store.addLog(a->username(), a->roleName(), "恢复备份", list[k - 1]);
                } else std::cout << "恢复失败。\n";
            }
        }
        pause();
    }
}

static void adminMenu(DataStore& store, AdminUser* a) {
    while (true) {
        clearScreen();
        banner();
        std::cout << "===== 超级管理员菜单（" << a->name() << "）=====\n";
        std::cout << "1. 账号管理（新增 / 删除 / 禁用 / 重置密码）\n";
        std::cout << "2. 学生信息管理\n";
        std::cout << "3. 成绩数据管理\n";
        std::cout << "4. 班级与科目管理\n";
        std::cout << "5. 操作日志管理\n";
        std::cout << "6. 批量导入成绩\n";
        std::cout << "7. 批量导出数据\n";
        std::cout << "8. 数据可视化\n";
        std::cout << "9. 数据备份与恢复\n";
        std::cout << "10. 修改登录密码\n";
        std::cout << "0. 退出登录\n";
        int c = readInt("请选择：", 0, 10);
        if (c == 0) break;
        switch (c) {
        case 1: adminAccountManage(store, a); break;
        case 2: adminStudentManage(store, a); break;
        case 3: adminScoreManage(store, a); break;
        case 4: adminClassSubject(store, a); break;
        case 5: adminLogManage(store, a); break;
        case 6: {
            string cid = pickClass(store, "选择导入目标班级：");
            if (cid.empty()) break;
            string path = readLine("请输入成绩文件路径：");
            vector<string> errors;
            int n = ScoreService::importFromFile(store, a, path, cid, errors);
            std::cout << "成功导入 " << n << " 条成绩。\n";
            for (auto& e : errors) std::cout << "  " << e << "\n";
            pause();
        } break;
        case 7: {
            string cid = pickClass(store, "选择导出班级：");
            if (cid.empty()) break;
            string outPath;
            bool ok = ExportService::exportStudentInfo(store, StudentService::listByClass(store, cid), cid, outPath);
            if (ok) std::cout << "学生信息：" << outPath << "\n";
            ok = ExportService::exportScoreSheet(store, cid, outPath);
            if (ok) std::cout << "全科成绩单：" << outPath << "\n";
            ok = ExportService::exportRankings(store, cid, outPath);
            if (ok) std::cout << "排名表：" << outPath << "\n";
            ok = ExportService::exportStats(store, cid, outPath);
            if (ok) std::cout << "统计报表：" << outPath << "\n";
            LogService::add(store, a, "导出数据", "批量导出班级数据（" + cid + "）");
            pause();
        } break;
        case 8: {
            string cid = pickClass(store, "选择可视化班级：");
            if (cid.empty()) break;
            clearScreen();
            Visualizer::pie("成绩分布", StatService::gradeDistribution(store, cid));
            string subId = pickSubject(store, "选择分数段柱状图的科目：");
            if (!subId.empty())
                Visualizer::bar(subId + " 分数段人数", StatService::scoreSegments(store, cid, subId));
            pause();
        } break;
        case 9: adminBackup(store, a); break;
        case 10: {
            string oldPwd = readLine("原密码：");
            string newPwd = readLine("新密码（4-20 位）：");
            string err;
            if (AuthService::changePassword(store, a, oldPwd, newPwd, err)) {
                std::cout << "密码修改成功。\n";
            } else showErr(err);
            pause();
        } break;
        }
    }
}

// ================= 主入口 =================
void runApp(DataStore& store) {
    while (true) {
        clearScreen();
        banner();
        std::cout << "===== 登录 =====\n";
        string username = readLine("账号（直接回车退出）：");
        if (username.empty()) break;
        string pwd = readLine("密码：");
        User* u = nullptr;
        string err;
        if (!AuthService::login(store, username, pwd, u, err)) {
            showErr("登录失败：" + err);
            pause();
            continue;
        }
        std::cout << "欢迎，" << u->name() << "（" << u->roleName() << "）！\n";
        pause();
        if (u->role() == Role::Student)
            studentMenu(store, static_cast<StudentUser*>(u));
        else if (u->role() == Role::Teacher)
            teacherMenu(store, static_cast<TeacherUser*>(u));
        else
            adminMenu(store, static_cast<AdminUser*>(u));
    }
    std::cout << "已退出系统，再见！\n";
}
