#include "ui_menu.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include "chart.h"      // M3 图表导出：exportTrendHtml / exportRadarHtml 单组与双组
#include "service.h"    // 汇总头：query:: 与 stats::
#include "ui_input.h"   // readInt / readLine / readScore / pauseScreen

// ============================================================
// 学生成绩管理系统 —— 菜单实现（C 张梓玥）
//
// 说明：
//  1. main.cpp 已处理菜单项 0（退出）和 9（保存），
//     本文件的 handleMenuChoice 只处理 1~8。
//  2. 读输入用 ui::readInt / readLine / readScore。
//  3. 子菜单函数放在匿名命名空间，不对外暴露。
// ============================================================

namespace
{


    bool isDigitChar(char c)
    {
        return c >= '0' && c <= '9';
    }

    // 学号：1~20 位纯数字（与 B 的 fileio 一致）
    bool isValidStudentId(const std::string& id)
    {
        if (id.empty() || id.size() > 20)
        {
            return false;
        }
        for (char c : id)
        {
            if (!isDigitChar(c))
            {
                return false;
            }
        }
        return true;
    }

    // 考试编号：1~20 位，数字/字母/下划线
    bool isValidExamId(const std::string& examId)
    {
        if (examId.empty() || examId.size() > 20)
        {
            return false;
        }
        for (char c : examId)
        {
            if (isDigitChar(c))
            {
                continue;
            }
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')
            {
                continue;
            }
            return false;
        }
        return true;
    }

    // 姓名/班级/考试名称：非空、不含 | 和控制字符
    bool isValidText(const std::string& s)
    {
        if (s.empty())
        {
            return false;
        }
        for (unsigned char c : s)
        {
            if (c < 32 || c == 127 || c == '|')
            {
                return false;
            }
        }
        return true;
    }

    bool isValidDate(const std::string& date)
    {
        if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        {
            return false;
        }
        for (int i = 0; i < 10; ++i)
        {
            if (i == 4 || i == 7)
            {
                continue;
            }
            if (date[i] < '0' || date[i] > '9')
            {
                return false;
            }
        }
        const int y = std::stoi(date.substr(0, 4));
        const int m = std::stoi(date.substr(5, 2));
        const int d = std::stoi(date.substr(8, 2));
        if (y < 1 || m < 1 || m > 12 || d < 1)
        {
            return false;
        }
        static const int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        int maxDay = days[m - 1];
        if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        {
            maxDay = 29;
        }
        return d <= maxDay;
    }


    std::string readValidStudentId(const std::string& prompt)
    {
        while (true)
        {
            const std::string id = ui::readLine(prompt, false);
            if (isValidStudentId(id))
            {
                return id;
            }
            std::cout << "❌ 输入无效，请重新输入\n";
        }
    }

    // 读一个合法文本（姓名/班级/考试名称）：不合法就重读
    std::string readValidText(const std::string& prompt)
    {
        while (true)
        {
            const std::string s = ui::readLine(prompt, false);
            if (isValidText(s))
            {
                return s;
            }
            std::cout << "❌ 输入无效，请重新输入\n";
        }
    }

    // 读一个合法考试编号
    std::string readValidExamId(const std::string& prompt)
    {
        while (true)
        {
            const std::string examId = ui::readLine(prompt, false);
            if (isValidExamId(examId))
            {
                return examId;
            }
            std::cout << "❌ 输入无效，请重新输入\n";
        }
    }

    std::string readValidDate()
    {
        while (true)
        {
            const std::string text = ui::readLine("请输入考试日期（YYYY-MM-DD）：", false);
            if (isValidDate(text))
            {
                return text;
            }
            std::cout << "❌ 输入无效，请重新输入\n";
        }
    }

    void readExamConfig(double fullScores[SUBJECT_COUNT], bool included[SUBJECT_COUNT])
    {
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            while (true)
            {
                const std::string text = ui::readLine(
                    std::string("请输入") + SUBJECT_NAMES[i] + "满分（不考填 -）：", false);
                if (text == "-")
                {
                    fullScores[i] = 0.0; included[i] = false; break;
                }
                try
                {
                    size_t pos = 0;
                    const double v = std::stod(text, &pos);
                    if (pos != text.size() || !std::isfinite(v) || v <= 0.0 || v > 1000.0
                        || std::fabs(v * 100.0 - std::round(v * 100.0)) > 1e-6)
                    {
                        std::cout << "❌ 输入无效，请重新输入\n";
                        continue;
                    }
                    fullScores[i] = v; included[i] = true; break;
                }
                catch (const std::exception&)
                {
                    std::cout << "❌ 输入无效，请重新输入\n";
                }
            }
        }
    }

    // 读取排序方向：1 升序、2 降序
    bool readAscending()
    {
        const int c = ui::readInt("请选择排序方向（1 升序 / 2 降序）：", 1, 2);
        return c == 1;
    }

    // 选择科目并返回 SubjectIndex（菜单显示 1~9，对应 0~8）
    SubjectIndex readSubject()
    {
        std::cout << "可选科目：\n";
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            std::cout << "  " << (i + 1) << ". " << SUBJECT_NAMES[i] << "\n";
        }
        const int c = ui::readInt("请输入科目编号（1-9）：", 1, SUBJECT_COUNT);
        return static_cast<SubjectIndex>(c - 1);
    }

    // 打印当前学生顺序（排序后查看效果）
    void printStudentOrder(const StudentList& students)
    {
        int idx = 1;
        for (const StudentNode* s = students.head(); s != nullptr; s = s->next)
        {
            std::cout << "  " << idx++ << ". " << s->id << "  " << s->name << "\n";
        }
    }
    // ---------- 子菜单：学生维护 ----------
    void menuStudent(ExamList& exams, StudentList& students)
    {
        (void)exams;   // 学生菜单不用考试数据，保留统一签名
        while (true)
        {
            std::cout << "\n--- 学生信息管理 ---\n"
                << "1. 新增学生信息\n"
                << "2. 删除学生信息\n"
                << "3. 修改学生信息\n"
                << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 3);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string id=readValidStudentId("请输入学号：");
                    const std::string name=readValidText("请输入姓名：");
                    const std::string className=readValidText("请输入班级：");
                    const Result r = query::addStudent(students, id, name, className);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 学生 [" << name << "] 新增成功\n";
                    }
                    else if (r == Result::DupId)
                    {
                        std::cout << " 学号 " << id << "❌ 已存在\n";
                    }
                    else if (r == Result::Invalid)
                    {
                        std::cout << "❌ 姓名或班级不能为空\n";
                    }
                    break;
                }
            case 2:
            {
                    const std::string id=readValidStudentId("请输入学号：");
                    const Result r=query::removeStudent(students, id);
                    std::cout << (r==Result::Ok ? "✅ 删除成功\n" : "❌ 未找到\n");
                    break;
                }
            case 3:
            {
                    const std::string id=readValidStudentId("请输入学号：");
                    const std::string name=readValidText("请输入新姓名：");
                    const std::string className=readValidText("请输入新班级：");
                    const Result r = query::updateStudent(students, id, name, className);
                    std::cout << (r == Result::Ok ? "✅ 修改成功\n"
                        : (r==Result::NotFound ? "❌ 未找到\n" : "❌ 输入无效\n"));
                    break;
                }
            default:
                    break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：成绩维护 ----------
    void menuScore(ExamList& exams, StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 成绩信息管理 ---\n"
                << "1. 新增成绩\n"
                << "2. 修改成绩\n"
                << "3. 删除成绩\n"
                << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 3);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string studentId=readValidStudentId("请输入学号：");
                    const std::string examId=readValidExamId("请输入考试编号：");
                    const ExamNode* exam = exams.find(examId);
                    if (exam == nullptr)
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n";
                        break;
                    }
                    double scores[SUBJECT_COUNT] = {0.0};
                    bool hasScore[SUBJECT_COUNT] = {false};
                    for (int i = 0; i < SUBJECT_COUNT; i++)
                    {
                        if (!exam->included[i])
                        {
                            continue;
                        }
                        hasScore[i] = ui::readScore(std::string("请输入") + SUBJECT_NAMES[i] + "成绩（- 表示缺考）：",
                            exam->fullScore[i], scores[i]);
                    }
                    const Result r = query::addScore(students, exams, studentId, examId,
                        scores, hasScore);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 已新增 " << studentId << " 的 " << examId << " 考试成绩\n";
                    }
                    else if (r == Result::DupId)
                    {
                        std::cout << "❌ 该生该场考试已有成绩，无法重复新增\n";
                    }
                    else if (r == Result::NotFound)
                    {
                        std::cout << "❌ 未找到学生或考试\n";
                    }
                    else
                    {
                        std::cout << "❌ 输入无效（分数超出满分）\n";
                    }
                    break;
                }
            case 2:
            {             // 修改成绩
                    const std::string studentId = readValidStudentId("请输入学号：");
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const ExamNode* exam = exams.find(examId);
                    if (exam == nullptr)
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n";
                        break;
                    }
                    std::cout << "可选科目：\n";
                    for (int i = 0; i < SUBJECT_COUNT; ++i)
                    {
                        std::cout << "  " << (i + 1) << ". " << SUBJECT_NAMES[i] << "\n";
                    }
                    const int si = ui::readInt("请输入科目编号（1-9）：", 1, SUBJECT_COUNT);
                    const SubjectIndex subject = static_cast<SubjectIndex>(si - 1);
                    if (!exam->included[subject])
                    {
                        std::cout << "❌ 该场考试不考 " << SUBJECT_NAMES[subject] << "\n";
                        break;
                    }
                    double score = 0.0;
                    const bool hasScore = ui::readScore(
                        std::string("请输入") + SUBJECT_NAMES[subject] + "成绩（- 表示缺考）：",
                        exam->fullScore[subject], score);
                    const Result r = query::updateScore(students, exams, studentId, examId,
                        subject, score, hasScore);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 成绩已更新\n";
                    }
                    else if (r == Result::NotFound)
                    {
                        std::cout << "❌ 未找到该学生或该场成绩记录\n";
                    }
                    else
                    {
                        std::cout << "❌ 输入无效\n";
                    }
                    break;
                }
            case 3:
            {   // 删除成绩
                    const std::string studentId = readValidStudentId("请输入学号：");
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const Result r = query::deleteScore(students, studentId, examId);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 已删除该场考试成绩\n";
                    }
                    else
                    {
                        std::cout << "❌ 未找到该学生或该场成绩记录\n";
                    }
                    break;
                }
            default:
                    break;
            }
            ui::pauseScreen();
        }
    }



    // ---------- 子菜单：查询 ----------
    void menuQuery(const ExamList& exams, const StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 查询 ---\n"
                << "1. 按学号查询\n"
                << "2. 按姓名查询（模糊）\n"
                << "3. 按班级查询\n"
                << "4. 按考试查询\n"
                << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 4);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string id=readValidStudentId("请输入学号：");
                    query::queryByStudentId(students, exams, id);
                    break;
                }
            case 2:
            {
                    const std::string name=readValidText("请输入姓名关键字：");
                    query::queryByName(students, exams, name);
                    break;
                }
            case 3:
            {
                    const std::string className=readValidText("请输入班级：");
                    query::queryByClass(students, exams, className);
                    break;
                }
            case 4:
            {
                    const std::string examId=readValidExamId("请输入考试编号：");
                    query::queryByExam(students, exams, examId);
                    break;
                }
            default:
                    break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：考试维护 ----------

    void menuExam(ExamList& exams, StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 考试信息管理 ---\n"
                << "1. 新增考试\n" << "2. 删除考试\n" << "3. 修改考试\n" << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 3);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string id = readValidExamId("请输入考试编号：");
                    const std::string name = readValidText("请输入考试名称：");
                    const std::string date = readValidDate();
                    double fullScores[SUBJECT_COUNT] = {0.0};
                    bool included[SUBJECT_COUNT] = {false};
                    readExamConfig(fullScores, included);
                    const Result r = query::addExam(exams, id, name, date, fullScores, included);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 考试 " << id << " 新增成功\n";
                    }
                    else if (r == Result::DupId)
                    {
                        std::cout << "❌ 考试编号 " << id << " 已存在\n";
                    }
                    else
                    {
                        std::cout << "❌ 输入无效（日期或九科配置不合法）\n";
                    }
                    break;
                }
            case 2:
            {
                    const std::string id = readValidExamId("请输入考试编号：");
                    const Result r = query::removeExam(exams, students, id);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 已删除考试 " << id << "\n";
                    }
                    else if (r == Result::NotFound)
                    {
                        std::cout << "❌ 未找到考试 " << id << "\n";
                    }
                    else
                    {
                        std::cout << "❌ 该考试已有成绩记录，无法删除\n";
                    }
                    break;
                }
            case 3:
            {
                    const std::string id = readValidExamId("请输入考试编号：");
                    const ExamNode* old = exams.find(id);
                    if (old == nullptr)
                    {
                        std::cout << "❌ 未找到考试 " << id << "\n";
                        break;
                    }
                    std::cout << "当前考试：" << old->name << " | " << old->date << "\n";
                    const std::string name = readValidText("请输入新的考试名称：");
                    const std::string date = readValidDate();
                    double fullScores[SUBJECT_COUNT] = {0.0};
                    bool included[SUBJECT_COUNT] = {false};
                    readExamConfig(fullScores, included);
                    const Result r = query::updateExam(exams, students, id, name, date,
                        fullScores, included);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 考试信息已更新\n";
                    }
                    else if (r == Result::NotFound)
                    {
                        std::cout << "❌ 未找到考试 " << id << "\n";
                    }
                    else
                    {
                        std::cout << "❌ 该考试已有成绩，不允许缩小满分或修改计入状态\n";
                    }
                    break;
                }
            default: break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：排序 ----------

    void menuSort(ExamList& exams, StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 排序 ---\n"
                << "1. 按总分排序\n" << "2. 按单科排序\n"
                << "3. 按学号排序\n" << "4. 按姓名排序\n" << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 4);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const bool asc = readAscending();
                    const Result r = query::sortStudentsByTotal(students, exams, examId, asc);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 排序完成\n";
                        printStudentOrder(students);
                    }
                    else
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n";
                    }
                    break;
                }
            case 2:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const SubjectIndex subject = readSubject();
                    const bool asc = readAscending();
                    const Result r = query::sortStudentsBySubject(students, exams, examId, subject, asc);
                    if (r == Result::Ok)
                    {
                        std::cout << "✅ 排序完成\n";
                        printStudentOrder(students);
                    }
                    else if (r == Result::NotFound)
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n";
                    }
                    else
                    {
                        std::cout << "❌ 科目无效，或该场考试不考这一科\n";
                    }
                    break;
                }
            case 3:
            {
                    const bool asc = readAscending();
                    query::sortStudentsById(students, asc);
                    std::cout << "✅ 排序完成\n"; printStudentOrder(students);
                    break;
                }
            case 4:
            {
                    const bool asc = readAscending();
                    query::sortStudentsByName(students, asc);
                    std::cout << "✅ 排序完成\n"; printStudentOrder(students);
                    break;
                }
            default: break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：排名 ----------

    void menuRank(const ExamList& exams, const StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 排名 ---\n"
                << "1. 单场考试总分排名\n" << "2. 单场考试单科排名\n" << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 2);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    query::rankExam(students, exams, examId);
                    break;
                }
            case 2:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const SubjectIndex subject = readSubject();
                    query::rankExamBySubject(students, exams, examId, subject);
                    break;
                }
            default: break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：统计 ----------

    void menuStat(const ExamList& exams, const StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 统计 ---\n"
                << "1. 总分统计\n" << "2. 单科统计\n" << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 2);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    if (exams.find(examId) == nullptr)
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n"; break;
                    }
                    ExamStats es;
                    stats::calcExamStats(students, exams, examId, es);
                    if (es.validCount == 0)
                    {
                        std::cout << "该场考试暂无有效成绩（有效人数 0）\n"; break;
                    }
                    std::cout << "\n=== " << examId << " 总分统计 ===\n"
                        << "有效人数：" << es.validCount << "\n"
                        << "平均分：" << es.averageTotal << "\n"
                        << "最高分：" << es.maxTotal << "\n"
                        << "最低分：" << es.minTotal << "\n"
                        << "及格率：" << es.passRate * 100.0 << "%\n"
                        << "分数段分布（<60% / 60~70% / 70~80% / 80~90% / >=90%）：\n";
                    for (int i = 0; i < 5; ++i)
                    {
                        std::cout << "  " << es.distribution[i];
                    }
                    std::cout << "\n";
                    break;
                }
            case 2:
            {
                    const std::string examId = readValidExamId("请输入考试编号：");
                    if (exams.find(examId) == nullptr)
                    {
                        std::cout << "❌ 未找到考试 " << examId << "\n"; break;
                    }
                    SubjectRate rates[SUBJECT_COUNT];
                    const int n = stats::calcSubjectStats(students, exams, examId, rates, SUBJECT_COUNT);
                    std::cout << "\n=== " << examId << " 单科统计 ===\n";
                    if (n <= 0)
                    {
                        std::cout << "暂无有效成绩\n"; break;
                    }
                    for (int i = 0; i < n; ++i)
                    {
                        std::cout << SUBJECT_NAMES[rates[i].subject] << "："
                            << "有效人数=" << rates[i].validCount
                            << "  平均=" << rates[i].averageScore
                            << "  最高=" << rates[i].maxScore
                            << "  最低=" << rates[i].minScore
                            << "  满分=" << rates[i].fullScore
                            << "  得分率=" << rates[i].rate * 100.0 << "%"
                            << "  及格率=" << rates[i].passRate * 100.0 << "%\n";
                    }
                    break;
                }
            default: break;
            }
            ui::pauseScreen();
        }
    }

    // ---------- 子菜单：分析与图表（M3） ----------

    // 读取趋势科目：0 表示总分，1~9 为单科
    int readTrendSubject()
    {
        std::cout << "科目范围：0 总分";
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            std::cout << "、" << (i + 1) << " " << SUBJECT_NAMES[i];
        }
        std::cout << "\n";
        const int c = ui::readInt("请输入科目编号（0 总分 / 1-9 单科）：", 0, SUBJECT_COUNT);
        return c == 0 ? ALL_SUBJECTS : c - 1;
    }

    // 趋势结果容量按当前考试数申请，由调用方用完 delete[]
    TrendPoint* newTrendBuffer(const ExamList& exams, int& capacity)
    {
        capacity = exams.size();
        const int size = capacity > 0 ? capacity : 1;
        return new TrendPoint[size];
    }

    // 打印趋势表；withRank 为 true 时显示个人总分名次
    void printTrendPoints(const ExamList& exams, const TrendPoint points[], int count,
        const std::string& label, bool withRank)
    {
        std::cout << "\n=== " << label << " 成绩趋势（按考试日期升序）===\n";
        if (count <= 0)
        {
            std::cout << "暂无趋势数据\n";
            return;
        }
        std::cout << "考试编号  考试名称  日期  得分  得分率  名次\n";
        for (int i = 0; i < count; ++i)
        {
            const ExamNode* exam = exams.find(points[i].examId);
            const std::string examName = (exam == nullptr) ? "-" : exam->name;
            const std::string examDate = (exam == nullptr) ? "-" : exam->date;
            std::cout << points[i].examId << "  " << examName << "  " << examDate << "  ";
            if (points[i].rank == -1)
            {
                std::cout << "无数据\n";
                continue;
            }
            std::cout << points[i].averageScore << "  " << points[i].rate * 100.0 << "%  ";
            if (!withRank)
            {
                std::cout << "无排名\n";
            }
            else if (points[i].rank > 0)
            {
                std::cout << "第 " << points[i].rank << " 名\n";
            }
            else
            {
                std::cout << "无排名\n";
            }
        }
    }

    // 得分率状态：强项 >=90%、弱项 <60%，无有效成绩为无数据
    const char* rateStatusText(const SubjectRate& rate)
    {
        if (rate.validCount <= 0 || rate.fullScore <= 0.0)
        {
            return "无数据";
        }
        if (rate.rate >= 0.9)
        {
            return "强项";
        }
        if (rate.rate < 0.6)
        {
            return "弱项";
        }
        return "普通";
    }

    // 打印九科得分率与强/普通/弱/无数据状态
    void printSubjectStatus(const SubjectRate rates[], int count, const std::string& title)
    {
        std::cout << "\n=== " << title << " 九科强弱项（强项>=90%、弱项<60%）===\n";
        if (count <= 0)
        {
            std::cout << "暂无单科数据\n";
            return;
        }
        for (int i = 0; i < count; ++i)
        {
            const SubjectRate& rate = rates[i];
            std::cout << SUBJECT_NAMES[rate.subject] << "：";
            if (rate.validCount <= 0 || rate.fullScore <= 0.0)
            {
                std::cout << "无数据\n";
                continue;
            }
            std::cout << "有效人数=" << rate.validCount
                << "  平均=" << rate.averageScore
                << "  满分=" << rate.fullScore
                << "  得分率=" << rate.rate * 100.0 << "%"
                << "  状态=" << rateStatusText(rate) << "\n";
        }
    }

    // 收集标题与路径后调用 D 的雷达图导出，并反馈实际文件位置
    void exportRadarFor(const std::string& label, const SubjectRate rates[], int count,
        const std::string& examId, const std::string& failHint)
    {
        const std::string title = ui::readLine("请输入图表标题：", false);
        const std::string filePath = ui::readLine("请输入导出文件完整路径（如 out/radar.html）：", false);
        if (chart::exportRadarHtml(filePath, title, label, rates, count))
        {
            std::cout << "✅ 雷达图已导出：" << filePath
                << "（" << examId << "，" << label << "，可用浏览器离线打开）\n";
        }
        else
        {
            std::cout << "❌ 导出失败：" << failHint << "，或目录不存在、不可写\n";
        }
    }

    // 8.6 第 3 项：个人与所属班级在同一场考试上的双组对比雷达图
    void exportCompareRadar(const StudentList& students, const ExamList& exams)
    {
        const std::string studentId = readValidStudentId("请输入学号：");
        const std::string examId = readValidExamId("请输入考试编号：");
        const StudentNode* student = students.find(studentId);
        if (student == nullptr || exams.find(examId) == nullptr)
        {
            std::cout << "❌ 未找到学生 " << studentId << " 或考试 " << examId << "\n";
            return;
        }
        const std::string className = student->className;
        SubjectRate studentRates[SUBJECT_COUNT];
        SubjectRate classRates[SUBJECT_COUNT];
        const int studentCount = stats::calcStudentSubjectRates(students, exams, studentId, examId,
            studentRates, SUBJECT_COUNT);
        const int classCount = stats::calcClassSubjectRates(students, exams, className, examId,
            classRates, SUBJECT_COUNT);
        if (studentCount <= 0 || classCount <= 0)
        {
            std::cout << "❌ 未找到 " << studentId << " 所在班级 " << className << " 的考试数据\n";
            return;
        }
        const std::string studentLabel = studentId + " " + student->name;
        const std::string title = ui::readLine("请输入图表标题：", false);
        const std::string filePath = ui::readLine("请输入导出文件完整路径（如 out/radar-compare.html）：", false);
        if (chart::exportRadarHtml(filePath, title, studentLabel, studentRates, className,
            classRates, SUBJECT_COUNT))
        {
            std::cout << "✅ 对比雷达图已导出：" << filePath
                << "（" << examId << "，" << studentLabel << " vs " << className
                << "，可用浏览器离线打开）\n";
        }
        else
        {
            std::cout << "❌ 导出失败：该生或该班在该场没有可用成绩，或目录不存在、不可写\n";
        }
    }

    void menuAnalysis(const ExamList& exams, const StudentList& students)
    {
        while (true)
        {
            std::cout << "\n--- 分析与图表 ---\n"
                << "1. 个人成绩趋势\n"
                << "2. 班级成绩趋势\n"
                << "3. 学科强弱项\n"
                << "4. 进步与退步榜\n"
                << "5. 导出趋势图\n"
                << "6. 导出雷达图\n"
                << "0. 返回上级\n";
            const int c = ui::readInt("请选择：", 0, 6);
            if (c == 0)
            {
                return;
            }
            switch (c)
            {
            case 1:
            {
                const std::string studentId = readValidStudentId("请输入学号：");
                const int subject = readTrendSubject();
                if (students.find(studentId) == nullptr)
                {
                    std::cout << "❌ 未找到学生 " << studentId << "\n";
                    break;
                }
                if (exams.size() == 0)
                {
                    std::cout << "❌ 当前没有考试，无法计算趋势\n";
                    break;
                }
                int capacity = 0;
                TrendPoint* points = newTrendBuffer(exams, capacity);
                const int count = stats::calcStudentTrend(students, exams, studentId, subject,
                    points, capacity);
                const std::string subjectName = subject == ALL_SUBJECTS ? "总分" : SUBJECT_NAMES[subject];
                printTrendPoints(exams, points, count, studentId + " " + subjectName, true);
                delete[] points;
                break;
            }
            case 2:
            {
                const std::string className = readValidText("请输入班级：");
                const int subject = readTrendSubject();
                if (exams.size() == 0)
                {
                    std::cout << "❌ 当前没有考试，无法计算趋势\n";
                    break;
                }
                int capacity = 0;
                TrendPoint* points = newTrendBuffer(exams, capacity);
                const int count = stats::calcClassTrend(students, exams, className, subject,
                    points, capacity);
                if (count <= 0)
                {
                    std::cout << "❌ 未找到班级 " << className << "\n";
                }
                else
                {
                    const std::string subjectName = subject == ALL_SUBJECTS ? "总分" : SUBJECT_NAMES[subject];
                    printTrendPoints(exams, points, count, className + " " + subjectName, false);
                }
                delete[] points;
                break;
            }
            case 3:
            {
                std::cout << "\n--- 学科强弱项 ---\n"
                    << "1. 全体学生\n" << "2. 指定班级\n" << "3. 指定学生\n" << "0. 返回\n";
                const int scope = ui::readInt("请选择范围（0-3）：", 0, 3);
                if (scope == 0)
                {
                    break;
                }
                const std::string examId = readValidExamId("请输入考试编号：");
                if (exams.find(examId) == nullptr)
                {
                    std::cout << "❌ 未找到考试 " << examId << "\n";
                    break;
                }
                if (scope == 1)
                {
                    SubjectRate rates[SUBJECT_COUNT];
                    const int count = stats::calcSubjectStats(students, exams, examId, rates,
                        SUBJECT_COUNT);
                    printSubjectStatus(rates, count, examId + " 全体");
                    SubjectRate weak[SUBJECT_COUNT];
                    const int weakCount = stats::findWeakSubjects(students, exams, examId, 0.6,
                        weak, SUBJECT_COUNT);
                    std::cout << "弱项（得分率<60%）共 " << weakCount << " 科";
                    for (int i = 0; i < weakCount; ++i)
                    {
                        std::cout << "、" << SUBJECT_NAMES[weak[i].subject];
                    }
                    std::cout << "\n";
                    break;
                }
                SubjectRate rates[SUBJECT_COUNT];
                if (scope == 2)
                {
                    const std::string className = readValidText("请输入班级：");
                    const int count = stats::calcClassSubjectRates(students, exams, className, examId,
                        rates, SUBJECT_COUNT);
                    if (count <= 0)
                    {
                        std::cout << "❌ 未找到班级 " << className << "\n";
                        break;
                    }
                    printSubjectStatus(rates, count, examId + " " + className);
                    break;
                }
                const std::string studentId = readValidStudentId("请输入学号：");
                const int count = stats::calcStudentSubjectRates(students, exams, studentId, examId,
                    rates, SUBJECT_COUNT);
                if (count <= 0)
                {
                    std::cout << "❌ 未找到学生 " << studentId << "\n";
                    break;
                }
                printSubjectStatus(rates, count, examId + " " + studentId);
                break;
            }
            case 4:
            {
                const std::string firstExamId = readValidExamId("请输入前一场考试编号：");
                const std::string secondExamId = readValidExamId("请输入后一场考试编号：");
                stats::rankProgress(students, exams, firstExamId, secondExamId);
                break;
            }
            case 5:
            {
                std::cout << "\n导出对象：\n1. 个人趋势图\n2. 班级趋势图\n";
                const int scope = ui::readInt("请选择（1-2）：", 1, 2);
                const std::string target = (scope == 1)
                    ? readValidStudentId("请输入学号：")
                    : readValidText("请输入班级：");
                const int subject = readTrendSubject();
                if (exams.size() == 0)
                {
                    std::cout << "❌ 当前没有考试，无法导出趋势图\n";
                    break;
                }
                int capacity = 0;
                TrendPoint* points = newTrendBuffer(exams, capacity);
                const int count = (scope == 1)
                    ? stats::calcStudentTrend(students, exams, target, subject, points, capacity)
                    : stats::calcClassTrend(students, exams, target, subject, points, capacity);
                if (count <= 0)
                {
                    std::cout << "❌ " << (scope == 1 ? "未找到学生 " : "未找到班级 ") << target << "\n";
                    delete[] points;
                    break;
                }
                const std::string title = ui::readLine("请输入图表标题：", false);
                const std::string filePath = ui::readLine("请输入导出文件完整路径（如 out/trend.html）：", false);
                const bool exported = chart::exportTrendHtml(filePath, title, points, count);
                delete[] points;
                if (exported)
                {
                    std::cout << "✅ 趋势图已导出：" << filePath
                        << "（" << count << " 个考试数据点，可直接用浏览器离线打开）\n";
                }
                else
                {
                    std::cout << "❌ 导出失败，请检查目录是否存在、是否可写，以及所选对象是否有有效数据\n";
                }
                break;
            }
            case 6:
            {
                std::cout << "\n导出对象：\n1. 个人九科雷达图\n2. 班级九科雷达图\n"
                    << "3. 个人与所属班级同场对比\n";
                const int scope = ui::readInt("请选择（1-3）：", 1, 3);
                if (scope == 3)
                {
                    exportCompareRadar(students, exams);
                    break;
                }
                SubjectRate rates[SUBJECT_COUNT];
                if (scope == 1)
                {
                    const std::string studentId = readValidStudentId("请输入学号：");
                    const std::string examId = readValidExamId("请输入考试编号：");
                    const int count = stats::calcStudentSubjectRates(students, exams, studentId,
                        examId, rates, SUBJECT_COUNT);
                    if (count <= 0)
                    {
                        std::cout << "❌ 未找到学生 " << studentId << " 或考试 " << examId << "\n";
                        break;
                    }
                    const StudentNode* student = students.find(studentId);
                    const std::string label = (student == nullptr)
                        ? studentId
                        : studentId + " " + student->name;
                    exportRadarFor(label, rates, count, examId, "该生该场没有可用成绩");
                    break;
                }
                const std::string className = readValidText("请输入班级：");
                const std::string examId = readValidExamId("请输入考试编号：");
                const int count = stats::calcClassSubjectRates(students, exams, className, examId,
                    rates, SUBJECT_COUNT);
                if (count <= 0)
                {
                    std::cout << "❌ 未找到班级 " << className << " 或考试 " << examId << "\n";
                    break;
                }
                exportRadarFor(className, rates, count, examId, "该班该场没有可用成绩");
                break;
            }
            default: break;
            }
            ui::pauseScreen();
        }
    }

}
// namespace

namespace ui
{

    void showMainMenu()
    {
        std::cout << "\n========== 学生成绩管理系统 ==========\n"
            << " 1. 学生信息管理\n"
            << " 2. 考试信息管理\n"
            << " 3. 成绩信息管理\n"
            << " 4. 查询\n"
            << " 5. 排序\n"
            << " 6. 排名\n"
            << " 7. 统计\n"
            << " 8. 分析与图表\n"
            << " 9. 保存数据\n"
            << " 0. 退出\n"
            << "======================================\n";
    }

    bool handleMenuChoice(int choice, ExamList& exams, StudentList& students)
    {
        switch (choice)
        {
        case 1:
                menuStudent(exams, students);
            break;
        case 2:
                menuExam(exams, students);
            break;
        case 3:
                menuScore(exams, students);
            break;
        case 4:
                menuQuery(exams, students);
            break;
        case 5:
                menuSort(exams, students);
            break;
        case 6:
                menuRank(exams, students);
            break;
        case 7:
                menuStat(exams, students);
            break;
        case 8:
                menuAnalysis(exams, students);
            break;
        default:
                std::cout << "无效选择。\n";
            break;
        }
        return true;
    }

}
