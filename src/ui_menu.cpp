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

namespace {


bool isDigitChar(char c) { return c >= '0' && c <= '9'; }

// 学号：1~20 位纯数字（与 B 的 fileio 一致）
bool isValidStudentId(const std::string& id) {
    if (id.empty() || id.size() > 20) return false;
    for (char c : id) {
        if (!isDigitChar(c)) return false;
    }
    return true;
}

// 考试编号：1~20 位，数字/字母/下划线
bool isValidExamId(const std::string& examId) 
{
    if (examId.empty() || examId.size() > 20) return false;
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

// 读一个合法学号：不合法就重读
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
    // ---------- 子菜单：考试维护（待实现） ----------

void menuExam(ExamList& exams, StudentList& students) {
    (void)exams;
    (void)students;
    std::cout << "考试信息管理待实现。\n";
}

// ---------- 子菜单：排序（待实现） ----------

void menuSort(ExamList& exams, StudentList& students) 
{
    (void)exams;
    (void)students;
    std::cout << "排序待实现。\n";
}

// ---------- 子菜单：排名（待实现） ----------

void menuRank(const ExamList& exams, const StudentList& students) 
{

    (void)exams;
    (void)students;
    std::cout << "排名待实现。\n";
}

// ---------- 子菜单：统计（待实现） ----------

void menuStat(const ExamList& exams, const StudentList& students) {
    (void)exams;
    (void)students;
    std::cout << "统计待实现。\n";
}


} // namespace

namespace ui {

void showMainMenu() {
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