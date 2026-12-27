#include "ui_menu.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include "chart.h"      // M3 图表导出，暂未使用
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
                std::cout << "分析与图表将在 M3 实现。\n";
            break;
        default:
                std::cout << "无效选择。\n";
            break;
        }
        return true;
    }

}
