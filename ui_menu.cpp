#include "ui_menu.h"

#include <bits/stdc++.h>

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
                const std::string id=ui::readLine("请输入学号：", false);
                query::queryByStudentId(students, exams, id);
                break;
            }
            case 2: 
            {
                const std::string name=ui::readLine("请输入姓名关键字：", false);
                query::queryByName(students, exams, name);
                break;
            }
            case 3: 
            {
                const std::string className=ui::readLine("请输入班级：", false);
                query::queryByClass(students, exams, className);
                break;
            }
            case 4: 
            {
                const std::string examId=ui::readLine("请输入考试编号：", false);
                query::queryByExam(students, exams, examId);
                break;
            }
            default:
            break;
        }
        ui::pauseScreen();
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
                const std::string id=ui::readLine("请输入学号：", false);
                const std::string name=ui::readLine("请输入姓名：", false);
                const std::string className=ui::readLine("请输入班级：", false);
                const Result r = query::addStudent(students, id, name, className);
                if (r == Result::Ok) 
                {
                    std::cout << "✅ 学生 [" << name << "] 新增成功\n";
                }
                else if (r == Result::DupId) 
                {
                    std::cout << " 学号 " << id << " 已存在\n";
                } 
                else if (r == Result::Invalid) 
                {
                    std::cout << "❌ 姓名或班级不能为空\n";
                }
                break;
            }
            case 2: 
            {
                const std::string id=ui::readLine("请输入学号：", false);
                const Result r=query::removeStudent(students, id);
                std::cout << (r==Result::Ok ? "✅ 删除成功\n" : "❌ 未找到\n");
                break;
            }
            case 3: 
            {
                const std::string id=ui::readLine("请输入学号：", false);
                const std::string name=ui::readLine("请输入新姓名：", false);
                const std::string className=ui::readLine("请输入新班级：", false);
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

bool handleMenuChoice(int choice, ExamList& exams, StudentList& students) {
    switch (choice) {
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

} // namespace ui
