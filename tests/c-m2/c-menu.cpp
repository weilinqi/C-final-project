// C 模块 M2 菜单测试：用脚本化输入驱动真实 menu 代码（ui_menu.cpp + ui_input.cpp）。
// 覆盖 A《给 C 的 M2 修复与补齐任务说明》第六节“菜单”行的全部场景：
// 选项可达、返回上级、非法输入、连续操作、小数/缺考、输入中途结束、统计结果显示。
//
// 本程序把 std::cin 换成脚本、把 std::cout 换成缓冲区，再像 main.cpp 一样
// 重复调用 ui::showMainMenu() / ui::readInt() / ui::handleMenuChoice()，
// 因此测试的就是用户真实敲键盘时走的那段代码。
//
// 编译运行见 tools/test-c-m2.ps1（与另外两个测试同一个入口）。

#include <iostream>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "c-fixture.h"   // 真实链表夹具与输出捕获工具
#include "ui_input.h"
#include "ui_menu.h"

namespace
{

    int checks = 0;
    int failures = 0;

    void check(bool ok, const std::string& label)
    {
        ++checks;
        if (!ok)
        {
            ++failures;
            std::cout << "FAIL: " << label << "\n";
        }
    }

    struct Session
    {
        std::string output;
        bool inputEnded = false;
    };

    // 按 main.cpp 的主循环驱动真实菜单代码。
    // 脚本用完后 ui::readInt 会抛 ui::InputEnded，这里捕获后视为“输入中途结束”。
    Session runSession(const std::string& script, ExamList& exams, StudentList& students,
        int maxChoices = 120)
    {
        std::istringstream input(script);
        std::ostringstream output;
        std::streambuf* oldIn = std::cin.rdbuf(input.rdbuf());
        std::streambuf* oldOut = std::cout.rdbuf(output.rdbuf());

        Session session;
        try
        {
            for (int i = 0; i < maxChoices; ++i)
            {
                ui::showMainMenu();
                const int choice = ui::readInt("请选择功能：", 0, 9);
                if (choice == 0)
                {
                    break;
                }
                if (choice == 9)
                {
                    continue;  // 保存由 main.cpp 负责，菜单测试不涉及文件
                }
                ui::handleMenuChoice(choice, exams, students);
            }
        }
        catch (const ui::InputEnded&)
        {
            session.inputEnded = true;
        }

        std::cin.rdbuf(oldIn);
        std::cout.rdbuf(oldOut);
        std::cin.clear();
        std::cout.clear();
        session.output = output.str();
        return session;
    }

    double totalOf(const StudentList& students, const std::string& studentId,
        const std::string& examId)
    {
        const StudentNode* student = students.find(studentId);
        if (student == nullptr)
        {
            return -1.0;
        }
        const ScoreNode* node = student->scores.find(examId);
        return node == nullptr ? -1.0 : node->total;
    }

    bool hasSubjectScore(const StudentList& students, const std::string& studentId,
        const std::string& examId, int subject, bool& value)
    {
        const StudentNode* student = students.find(studentId);
        if (student == nullptr)
        {
            return false;
        }
        const ScoreNode* node = student->scores.find(examId);
        if (node == nullptr)
        {
            return false;
        }
        value = node->hasScore[subject];
        return true;
    }

    // ============================================================
    // 1. 主菜单 1~8 全部可达，每个子菜单都能返回上级
    // ============================================================
    void verifyMenuReachability()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        const std::string script =
            "1\n0\n"   // 学生信息管理
            "2\n0\n"   // 考试信息管理
            "3\n0\n"   // 成绩信息管理
            "4\n0\n"   // 查询
            "5\n0\n"   // 排序
            "6\n0\n"   // 排名
            "7\n0\n"   // 统计
            "8\n0\n"   // 分析与图表（M3 子菜单）
            "0\n";     // 退出

        const Session s = runSession(script, exams, students);
        check(!s.inputEnded, "菜单：脚本输入正常结束");
        check(has(s.output, "--- 学生信息管理 ---"), "菜单：选项 1 可达");
        check(has(s.output, "--- 考试信息管理 ---"), "菜单：选项 2 可达");
        check(has(s.output, "--- 成绩信息管理 ---"), "菜单：选项 3 可达");
        check(has(s.output, "--- 查询 ---"), "菜单：选项 4 可达");
        check(has(s.output, "--- 排序 ---"), "菜单：选项 5 可达");
        check(has(s.output, "--- 排名 ---"), "菜单：选项 6 可达");
        check(has(s.output, "--- 统计 ---"), "菜单：选项 7 可达");
        check(has(s.output, "--- 分析与图表 ---"), "菜单：选项 8 进入分析与图表子菜单");
        check(countOf(s.output, "========== 学生成绩管理系统 ==========") >= 9,
            "菜单：每个子菜单返回后回到主菜单");
        check(exams.size() == 3 && students.size() == 6, "菜单：只进不做的操作不改变数据");
    }

    // ============================================================
    // 2. 学生菜单：格式非法循环重问、新增、修改不存在、删除
    // ============================================================
    void verifyStudentMenu()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        const std::string script =
            "1\n"            // 主菜单：学生信息管理
            "1\n"            // 子菜单：新增学生
            "12a\n"          // 非法学号，应提示重新输入
            "20230109\n"     // 合法学号
            "周九\n"         // 姓名
            "计科2303\n"     // 班级
            "\n"             // 暂停
            "3\n"            // 子菜单：修改学生
            "99999999\n"     // 不存在的学号
            "改名\n"
            "计科2301\n"
            "\n"
            "2\n"            // 子菜单：删除学生
            "20230109\n"
            "\n"
            "2\n"            // 子菜单：删除学生（不存在）
            "99999999\n"
            "\n"
            "0\n"            // 返回上级
            "0\n";           // 退出

        const Session s = runSession(script, exams, students);
        check(!s.inputEnded, "学生菜单：脚本输入正常结束");
        check(has(s.output, "请输入学号："), "学生菜单：显示学号输入提示");
        check(has(s.output, "❌ 输入无效，请重新输入"), "学生菜单：非法学号被拦下并重新提问");
        check(has(s.output, "✅ 学生 [周九] 新增成功"), "学生菜单：新增学生成功提示");
        check(has(s.output, "❌ 未找到"), "学生菜单：修改不存在学号给出未找到");
        check(has(s.output, "✅ 删除成功"), "学生菜单：删除学生成功提示");
        check(students.size() == 6, "学生菜单：新增后又删除，人数回到 6");
        check(students.find("20230109") == nullptr, "学生菜单：被删除学生不再存在");
        check(countOf(s.output, "❌ 未找到") == 2,
            "学生菜单：修改不存在与删除不存在各提示一次未找到");
    }

    // ============================================================
    // 3. 成绩菜单：新增成绩（小数、跳过不考科目、非法分数重问）
    // ============================================================
    void verifyScoreMenuAdd()
    {
        ExamList exams;
        StudentList students;
        buildExams(exams);
        addStudentNode(students, "20230102", "李四", "计科2301");

        // E02 的物理、化学不考：菜单只问计入的 7 科
        const std::string script =
            "3\n"            // 成绩信息管理
            "1\n"            // 新增成绩
            "20230102\n"     // 学号
            "E02\n"          // 考试编号
            "999\n"          // 语文：超过满分，应重新输入
            "90\n"           // 语文
            "90.5\n"         // 数学（一位小数）
            "60\n"           // 英语
            "88\n"           // 政治
            "77\n"           // 历史
            "66\n"           // 地理
            "55\n"           // 生物
            "\n"             // 暂停
            "0\n"
            "0\n";

        const Session s = runSession(script, exams, students);
        check(!s.inputEnded, "成绩菜单：脚本输入正常结束");
        check(has(s.output, "❌ 未找到考试") == false, "成绩菜单：E02 存在，不提示未找到考试");
        check(countOf(s.output, "请输入语文成绩（- 表示缺考）：") == 2,
            "成绩菜单：超满分成绩被拒后重新询问语文");
        check(has(s.output, "输入无效，请输入 0 到 150 的成绩（最多两位小数），或输入 - 表示缺考。"),
            "成绩菜单：分数非法有明确提示");
        check(countOf(s.output, "请输入物理成绩（- 表示缺考）：") == 0,
            "成绩菜单：不考科目物理不被询问");
        check(countOf(s.output, "请输入化学成绩（- 表示缺考）：") == 0,
            "成绩菜单：不考科目化学不被询问");
        check(countOf(s.output, "请输入政治成绩（- 表示缺考）：") == 1,
            "成绩菜单：计入科目政治被询问一次");
        check(has(s.output, "✅ 已新增 20230102 的 E02 考试成绩"),
            "成绩菜单：新增成绩成功提示");

        check(students.find("20230102")->scores.find("E02") != nullptr,
            "成绩菜单：成绩记录已写入链表");
        check(totalOf(students, "20230102", "E02") == 526.5,
            "成绩菜单：新增成绩总分 526.5（90+90.5+60+88+77+66+55）");
        bool physics = true;
        bool chemistry = true;
        bool chinese = false;
        check(hasSubjectScore(students, "20230102", "E02", SUB_PHYSICS, physics) && !physics,
            "成绩菜单：不考科目物理标记为无成绩");
        check(hasSubjectScore(students, "20230102", "E02", SUB_CHEMISTRY, chemistry) && !chemistry,
            "成绩菜单：不考科目化学标记为无成绩");
        check(hasSubjectScore(students, "20230102", "E02", SUB_CHINESE, chinese) && chinese,
            "成绩菜单：计入科目语文标记为有成绩");
    }

    // ============================================================
    // 4. 成绩菜单：修改成绩（不考科目提示、改为缺考、小数、删除、无记录）
    // ============================================================
    void verifyScoreMenuUpdate()
    {
        ExamList exams;
        StudentList students;
        buildExams(exams);
        addStudentNode(students, "20230102", "李四", "计科2301");
        const double e02[SUBJECT_COUNT] = {90, 90.5, 60, 0, 0, 88, 77, 66, 55};
        addRecordNode(students, "20230102", "E02", e02, kIncE02);
        check(totalOf(students, "20230102", "E02") == 526.5, "成绩菜单：初值总分 526.5");

        // 选到不考科目：只提示，不改数据
        Session s = runSession(
            "3\n2\n20230102\nE02\n4\n\n0\n0\n", exams, students);
        check(has(s.output, "请输入科目编号（1-9）："), "成绩菜单：修改成绩显示科目编号提示");
        check(has(s.output, "❌ 该场考试不考 物理"), "成绩菜单：选到不考科目有明确提示");
        check(totalOf(students, "20230102", "E02") == 526.5, "成绩菜单：不考科目提示后数据不变");

        // 改为缺考：- 传入 hasScore=false
        s = runSession("3\n2\n20230102\nE02\n1\n-\n\n0\n0\n", exams, students);
        check(has(s.output, "✅ 成绩已更新"), "成绩菜单：改缺考成功提示");
        bool chinese = true;
        check(hasSubjectScore(students, "20230102", "E02", SUB_CHINESE, chinese) && !chinese,
            "成绩菜单：语文改为缺考标记 false");
        check(totalOf(students, "20230102", "E02") == 436.5, "成绩菜单：改缺考后总分 436.5");

        // 缺考恢复为小数
        s = runSession("3\n2\n20230102\nE02\n1\n85.5\n\n0\n0\n", exams, students);
        check(has(s.output, "✅ 成绩已更新"), "成绩菜单：缺考恢复成功提示");
        check(hasSubjectScore(students, "20230102", "E02", SUB_CHINESE, chinese) && chinese,
            "成绩菜单：语文恢复为有成绩");
        check(totalOf(students, "20230102", "E02") == 522, "成绩菜单：恢复 85.5 后总分 522");

        // 删除成绩
        s = runSession("3\n3\n20230102\nE02\n\n0\n0\n", exams, students);
        check(has(s.output, "✅ 已删除该场考试成绩"), "成绩菜单：删除成绩成功提示");
        check(students.find("20230102")->scores.find("E02") == nullptr,
            "成绩菜单：删除后成绩记录不存在");

        // 无记录时修改
        s = runSession("3\n2\n20230102\nE02\n1\n80\n\n0\n0\n", exams, students);
        check(has(s.output, "❌ 未找到该学生或该场成绩记录"),
            "成绩菜单：无成绩记录时修改给出未找到提示");
        check(students.find("20230102")->scores.find("E02") == nullptr,
            "成绩菜单：无记录修改不产生记录");
    }

    // ============================================================
    // 5. 查询 / 排序 / 排名 / 统计 菜单显示
    // ============================================================
    void verifyQueryMenu()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // 按考试查询：输出里只应出现被查询的那一场。
        Session s = runSession(
            "4\n"                 // 主菜单：查询
            "4\nE01\n\n"        // 子菜单：按考试查询
            "0\n"                 // 返回上级
            "0\n",                // 退出
            exams, students);
        check(!s.inputEnded, "查询菜单：脚本输入正常结束");
        check(has(s.output, "期中考试（E01）"), "查询菜单：按考试查询显示指定考试");
        check(!has(s.output, "期末考试"), "查询菜单：按考试查询不显示其他考试");
        check(!has(s.output, "阶段测验"), "查询菜单：按考试查询不显示第三场考试");
        check(countOf(s.output, "学号：") == 6, "查询菜单：E01 输出六名学生");

        // 按姓名模糊查询：命中一人。
        s = runSession(
            "4\n"                 // 主菜单：查询
            "2\n张\n\n"         // 子菜单：按姓名查询（模糊）
            "0\n"
            "0\n",
            exams, students);
        check(!s.inputEnded, "查询菜单：姓名查询脚本正常结束");
        check(has(s.output, "张三"), "查询菜单：按姓名模糊查询命中张三");
        check(countOf(s.output, "学号：") == 1, "查询菜单：姓名查询只输出一名学生");
        check(has(s.output, "期末考试"), "查询菜单：按学号/姓名展示该生全部考试");
    }

    void verifySortAndRankMenu()
    {
        // 排序会话使用独立数据，避免排序结果影响后面的排名同分顺序断言。
        ExamList sortExams;
        StudentList sortStudents;
        buildRealData(sortExams, sortStudents);

        // 一次进入排序子菜单，依次做四次排序，最后返回上级。
        Session s = runSession(
            "5\n"               // 主菜单：排序
            "1\nE01\n2\n\n"     // 按总分排序 E01 降序
            "2\nE02\n4\n\n"     // 按单科排序 E02 物理（不考）
            "3\n1\n\n"          // 按学号升序
            "4\n2\n\n"          // 按姓名降序
            "0\n"               // 返回上级
            "0\n",              // 退出
            sortExams, sortStudents);
        check(!s.inputEnded, "排序菜单：脚本输入正常结束");
        check(has(s.output, "✅ 排序完成"), "排序菜单：排序完成提示");
        check(has(s.output, "1. 20230103  王五"), "排序菜单：按总分降序后第一名是 1050 的王五");
        check(has(s.output, "❌ 科目无效，或该场考试不考这一科"),
            "排序菜单：单科排序选到不考科目有提示");
        check(orderOf(sortStudents) == "20230105,20230104,20230103,00000006,20230102,20230101",
            "排序菜单：最后一次按姓名降序生效");

        // 排名与统计会话使用全新数据，链表保持 data/*.txt 的原始顺序。
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        s = runSession(
            "6\n"               // 主菜单：排名
            "1\nE01\n\n"        // 总分排名
            "2\nE01\n3\n\n"     // 单科排名：英语
            "0\n"
            "0\n",
            exams, students);
        check(!s.inputEnded, "排名菜单：脚本输入正常结束");
        check(has(s.output, "=== 期中考试（E01）总分排名 ==="), "排名菜单：总分排名标题");
        check(has(s.output, "第 1 名  20230103  王五  总分=1050"), "排名菜单：总分第 1 名");
        check(has(s.output, "第 2 名  20230101  张三  总分=899"), "排名菜单：总分第 2 名");
        check(has(s.output, "第 2 名  00000006  林八  总分=899（并列）"), "排名菜单：同分并列");
        check(has(s.output, "第 4 名  20230102  李四  总分=0"), "排名菜单：并列后跳号到第 4 名");
        check(orderOf(students) == "20230101,20230102,20230103,20230104,20230105,00000006",
            "排名菜单：排名不改变链表顺序");
        check(has(s.output, "=== 期中考试（E01）英语 单科排名 ==="), "排名菜单：单科排名标题");
        check(has(s.output, "第 4 名  20230104  赵六  英语=110"), "排名菜单：单科第 4 名 110");
        check(has(s.output, "第 5 名  20230102  李四  英语=0"), "排名菜单：单科完整零分排第 5 名");

        s = runSession(
            "7\n"               // 主菜单：统计
            "1\nE01\n\n"        // 总分统计
            "2\nE02\n\n"        // 单科统计
            "1\nE99\n\n"        // 考试不存在
            "0\n"
            "0\n",
            exams, students);
        check(!s.inputEnded, "统计菜单：脚本输入正常结束");
        check(has(s.output, "=== E01 总分统计 ==="), "统计菜单：总分统计标题");
        check(has(s.output, "有效人数：4"), "统计菜单：E01 总分有效人数 4");
        check(has(s.output, "平均分：712"), "统计菜单：E01 平均分 712");
        check(has(s.output, "最高分：1050"), "统计菜单：E01 最高分 1050");
        check(has(s.output, "最低分：0"), "统计菜单：E01 最低分 0");
        check(has(s.output, "及格率：75%"), "统计菜单：E01 及格率 75%");
        check(has(s.output, "  1  0  0  2  1"), "统计菜单：E01 总分五档分布 1,0,0,2,1");
        check(has(s.output, "=== E02 单科统计 ==="), "统计菜单：单科统计标题");
        check(has(s.output, "语文：有效人数=4  平均=115.25  最高=150  最低=90  满分=150"),
            "统计菜单：E02 语文单科指标（含最高最低）");
        check(has(s.output, "物理：有效人数=0"), "统计菜单：E02 物理不考，有效人数 0");
        check(has(s.output, "❌ 未找到考试 E99"), "统计菜单：考试不存在有提示");
    }

    // ============================================================
    // 6. 非法输入与输入中途结束
    // ============================================================
    void verifyIllegalInputAndEnding()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // 主菜单非法输入：非整数、超范围、负数都要重新提问
        Session s = runSession("abc\n99\n-1\n0\n", exams, students);
        check(!s.inputEnded, "非法输入：最终输入 0 正常退出");
        check(countOf(s.output, "输入无效，请输入 0 到 9 之间的整数。") == 3,
            "非法输入：三次非法主菜单选择都被拦下");
        check(countOf(s.output, "========== 学生成绩管理系统 ==========") == 1,
            "非法输入：三次非法输入都在同一次主菜单循环内重问，不重新显示主菜单");

        // 空脚本：一进入就输入结束
        s = runSession("", exams, students);
        check(s.inputEnded, "输入结束：空脚本立即抛出 InputEnded");
        check(students.size() == 6, "输入结束：空脚本不改变数据");

        // 子菜单中途结束：不会产生半条学生记录
        s = runSession("1\n1\n20230110\n", exams, students);
        check(s.inputEnded, "输入结束：子菜单读到一半抛出 InputEnded");
        check(students.find("20230110") == nullptr,
            "输入结束：输入未完成时不写入学生记录");
        check(students.size() == 6, "输入结束：人数保持不变");

        // 成绩录入中途结束：同样不产生半条成绩（20230104 原本没有 E03 记录）
        check(students.find("20230104")->scores.find("E03") == nullptr,
            "输入结束：20230104 起始没有 E03 记录");
        s = runSession("3\n1\n20230104\nE03\n90\n", exams, students);
        check(s.inputEnded, "输入结束：成绩录入中途结束");
        check(students.find("20230104")->scores.find("E03") == nullptr,
            "输入结束：成绩未录完时不写入记录");
        check(students.find("20230104")->scores.size() == 2,
            "输入结束：20230104 成绩条数不变");
    }

    // ============================================================
    // 7. 连续操作：同一会话里 新增学生 → 新增成绩 → 查询 → 排序 → 排名 → 统计
    // ============================================================
    void verifyContinuousOperation()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        const std::string script =
            "1\n1\n20230110\n周九\n计科2303\n\n0\n"          // 新增学生
            "3\n1\n20230110\nE03\n90\n90\n90\n90\n90\n90\n90\n90\n90\n\n0\n"  // 新增 E03 成绩
            "4\n1\n20230110\n\n0\n"                          // 按学号查询
            "5\n1\nE03\n2\n\n0\n"                            // 按 E03 总分降序
            "6\n1\nE03\n\n0\n"                               // E03 总分排名
            "7\n1\nE03\n\n0\n"                               // E03 总分统计
            "0\n";                                           // 退出

        const Session s = runSession(script, exams, students, 60);
        check(!s.inputEnded, "连续操作：整个脚本被完整消费");
        check(has(s.output, "✅ 学生 [周九] 新增成功"), "连续操作：新增学生成功");
        check(has(s.output, "✅ 已新增 20230110 的 E03 考试成绩"), "连续操作：新增成绩成功");
        check(has(s.output, "阶段测验："), "连续操作：按学号查询显示阶段测验");
        check(has(s.output, "✅ 排序完成"), "连续操作：排序完成");
        check(has(s.output, "=== 阶段测验（E03）总分排名 ==="), "连续操作：总分排名输出");
        check(has(s.output, "=== E03 总分统计 ==="), "连续操作：总分统计输出");

        check(students.size() == 7, "连续操作：学生数 7");
        check(totalOf(students, "20230110", "E03") == 810,
            "连续操作：新增学生 E03 总分 810（九科各 90）");
        check(has(s.output, "第 1 名  20230103  王五  总分=900"),
            "连续操作：E03 排名第 1 名 900");
        check(has(s.output, "第 2 名  20230110  周九  总分=810"),
            "连续操作：E03 排名第 2 名 810");
        check(has(s.output, "第 3 名  20230101  张三  总分=750.75"),
            "连续操作：E03 排名第 3 名 750.75（小数）");
        check(has(s.output, "第 4 名  20230102  李四  总分=540"),
            "连续操作：E03 排名第 4 名 540");
        check(has(s.output, "有效人数：4"), "连续操作：E03 总分统计有效人数 4");
    }

    // ============================================================
    // 9. 分析与图表（菜单 8，M3 特色功能与导出）
    // ============================================================
    bool fileContains(const std::string& path, const std::string& needle)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open())
        {
            return false;
        }
        std::ostringstream buffer;
        buffer << file.rdbuf();
        return buffer.str().find(needle) != std::string::npos;
    }

    void verifyAnalysisMenu(const std::string& outDir)
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // ---------- 8.1 个人 trends：总分 / 单科 / 学号不存在 ----------
        Session s = runSession(
            "8\n"
            "1\n20230101\n0\n\n"      // 个人总分趋势
            "1\n20230101\n2\n\n"      // 个人数学趋势
            "1\n99999999\n0\n\n"      // 学号不存在
            "0\n"
            "0\n",
            exams, students);
        check(!s.inputEnded, "分析菜单：个人趋势脚本正常结束");
        check(has(s.output, "--- 分析与图表 ---"), "分析菜单：菜单 8 可进入");
        check(has(s.output, "1. 个人成绩趋势") && has(s.output, "6. 导出雷达图"),
            "分析菜单：六个特色功能全部列出");
        check(has(s.output, "=== 20230101 总分 成绩趋势（按考试日期升序）==="),
            "分析菜单：个人总分趋势标题");
        check(has(s.output, "E01  期中考试  2026-04-20  899"), "分析菜单：E01 总分 899");
        check(has(s.output, "E03  阶段测验  2026-09-20  750.75"), "分析菜单：E03 小数总分 750.75");
        check(has(s.output, "第 2 名"), "分析菜单：个人总分显示名次");
        check(has(s.output, "=== 20230101 数学 成绩趋势（按考试日期升序）==="),
            "分析菜单：个人单科趋势标题");
        check(has(s.output, "E01  期中考试  2026-04-20  132"), "分析菜单：个人数学 E01 得 132");
        check(has(s.output, "无排名"), "分析菜单：单科有效点显示无排名");
        check(has(s.output, "❌ 未找到学生 99999999"), "分析菜单：学号不存在有提示");

        // ---------- 8.2 班级趋势：正常 / 班级不存在 ----------
        s = runSession(
            "8\n"
            "2\n计科2301\n2\n\n"     // 班级数学趋势
            "2\n无此班级\n0\n\n"      // 班级不存在
            "0\n"
            "0\n",
            exams, students);
        check(has(s.output, "=== 计科2301 数学 成绩趋势（按考试日期升序）==="),
            "分析菜单：班级趋势标题");
        check(has(s.output, "E01  期中考试  2026-04-20  94"), "分析菜单：计科2301 数学 E01 均分 94");
        check(has(s.output, "❌ 未找到班级 无此班级"), "分析菜单：班级不存在有提示");

        // ---------- 8.3 学科强弱项：全体 / 班级 / 个人 ----------
        s = runSession(
            "8\n"
            "3\n1\nE01\n\n"           // 全体
            "3\n2\nE01\n计科2301\n\n" // 班级
            "3\n3\nE02\n20230104\n\n" // 个人（英语缺考、物理化学不考）
            "0\n"
            "0\n",
            exams, students);
        check(has(s.output, "=== E01 全体 九科强弱项（强项>=90%、弱项<60%）==="),
            "分析菜单：全体强弱项标题");
        check(has(s.output, "语文：有效人数=5  平均=97.2  满分=150  得分率=64.8%  状态=普通"),
            "分析菜单：全体语文指标与状态");
        check(has(s.output, "弱项（得分率<60%）共 0 科"), "分析菜单：全体弱项统计来自 findWeakSubjects");
        check(has(s.output, "=== E01 计科2301 九科强弱项（强项>=90%、弱项<60%）==="),
            "分析菜单：班级强弱项标题");
        check(has(s.output, "语文：有效人数=3  平均=89.3333  满分=150  得分率=59.5556%  状态=弱项"),
            "分析菜单：班级语文判为弱项");
        check(has(s.output, "=== E02 20230104 九科强弱项（强项>=90%、弱项<60%）==="),
            "分析菜单：个人强弱项标题");
        check(has(s.output, "英语：无数据"), "分析菜单：缺考科目显示无数据");
        check(has(s.output, "物理：无数据") && has(s.output, "化学：无数据"),
            "分析菜单：不考科目显示无数据而非 0 分");

        // ---------- 8.4 进步与退步榜 ----------
        s = runSession(
            "8\n"
            "4\nE01\nE02\n\n"
            "4\nE01\nE99\n\n"
            "4\nE01\nE01\n\n"
            "0\n"
            "0\n",
            exams, students);
        check(has(s.output, "进步榜：E01 -> E02"), "分析菜单：进步榜标题");
        check(has(s.output, "20230102 李四 计科2301 4 3 1 前进"), "分析菜单：李四前进 1 名");
        check(has(s.output, "汇总：前进 1 人，后退 0 人，持平 2 人。"), "分析菜单：进步榜汇总");
        check(has(s.output, "进步榜：考试不存在，无法比较。"), "分析菜单：进步榜考试不存在提示");
        check(has(s.output, "进步榜：两场考试相同，无法比较。"), "分析菜单：进步榜两场相同提示");

        // ---------- 8.5 趋势图导出：成功 / 失败路径 ----------
        const std::string trendPath = outDir + "/c-menu-trend.html";
        std::remove(trendPath.c_str());
        s = runSession(
            "8\n"
            "5\n1\n20230101\n0\nC 个人趋势图\n" + trendPath + "\n\n"
            "5\n2\n计科2301\n2\n计科2301 数学趋势\n" + outDir + "/c-menu-trend-class.html\n\n"
            "5\n1\n20230101\n0\n坏路径\n" + outDir + "/no-such-dir/c-menu-bad.html\n\n"
            "0\n"
            "0\n",
            exams, students);
        check(has(s.output, "✅ 趋势图已导出：" + trendPath), "分析菜单：趋势图导出成功并回报完整路径");
        check(has(s.output, "3 个考试数据点"), "分析菜单：趋势图导出提示数据点数");
        check(fileContains(trendPath, "<svg"), "分析菜单：趋势图文件真实写出且含 SVG");
        check(fileContains(trendPath, "C 个人趋势图"), "分析菜单：趋势图标题写入文件");
        check(fileContains(outDir + "/c-menu-trend-class.html", "计科2301 数学趋势"),
            "分析菜单：班级趋势图对象一致");
        check(has(s.output, "❌ 导出失败"), "分析菜单：目录不存在时导出失败有提示");

        // ---------- 8.6 雷达图导出：个人 / 班级 / 双组提示 ----------
        const std::string radarPath = outDir + "/c-menu-radar.html";
        const std::string radarClassPath = outDir + "/c-menu-radar-class.html";
        std::remove(radarPath.c_str());
        std::remove(radarClassPath.c_str());
        const std::string radarComparePath = outDir + "/c-menu-radar-compare.html";
        std::remove(radarComparePath.c_str());
        s = runSession(
            "8\n"
            "6\n1\n20230101\nE01\nC 个人雷达图\n" + radarPath + "\n\n"
            "6\n2\n计科2301\nE01\nC 班级雷达图\n" + radarClassPath + "\n\n"
            "6\n3\n20230101\nE01\nC 个人与班级对比\n" + radarComparePath + "\n\n"
            "0\n"
            "0\n",
            exams, students);
        check(has(s.output, "✅ 雷达图已导出：" + radarPath), "分析菜单：个人雷达图导出成功");
        check(fileContains(radarPath, "<svg"), "分析菜单：雷达图文件真实写出且含 SVG");
        check(fileContains(radarPath, "C 个人雷达图"), "分析菜单：雷达图标题写入文件");
        check(has(s.output, "✅ 雷达图已导出：" + radarClassPath), "分析菜单：班级雷达图导出成功");
        check(fileContains(radarClassPath, "计科2301"), "分析菜单：班级雷达图对象一致");
        check(has(s.output, "✅ 对比雷达图已导出：" + radarComparePath),
            "分析菜单：个人与班级对比雷达图导出成功");
        check(fileContains(radarComparePath, "<svg"), "分析菜单：对比雷达图文件真实写出且含 SVG");
        check(fileContains(radarComparePath, "20230101 张三") &&
                  fileContains(radarComparePath, "计科2301"),
            "分析菜单：对比雷达图同时含个人与班级对象");
        check(has(s.output, "20230101 张三 vs 计科2301"), "分析菜单：对比雷达图回报两个对象");
        check(fileContains(radarPath, "对象：20230101 张三"), "分析菜单：个人雷达图对象为学号加姓名");

        // ---------- 菜单 8 返回上级后主菜单仍可用 ----------
        check(countOf(s.output, "========== 学生成绩管理系统 ==========") >= 2,
            "分析菜单：返回上级后回到主菜单");
    }

} // namespace

int main(int argc, char** argv)
{
    // 图表导出测试的落盘目录：由脚本传入 build 目录，默认当前目录
    const std::string outDir = argc > 1 ? argv[1] : ".";

    verifyMenuReachability();
    verifyStudentMenu();
    verifyScoreMenuAdd();
    verifyScoreMenuUpdate();
    verifyQueryMenu();
    verifySortAndRankMenu();
    verifyIllegalInputAndEnding();
    verifyContinuousOperation();
    verifyAnalysisMenu(outDir);

    std::cout << "C 菜单 checks " << checks << ", failures " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
