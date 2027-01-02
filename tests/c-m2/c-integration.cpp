// C 模块 M2 集成回归程序：自选目录加载 → 修改 → 主动保存 → 重启重读 → 数据与总分一致。
// 使用真实 src/list.cpp、src/service_query.cpp、src/fileio.cpp（B 的加载保存契约）。
//
// 专用数据位于 tests/c-m2/c-data/（E04 无任何成绩记录、E05 只有全缺考记录），
// 由 tools/test-c-m2.ps1 复制到 build/c-m2-tests/c-integration-data 后作为 argv[1] 传入。
//
// 说明：本程序第一轮读取并改动目录数据，因此每次运行前必须重新复制专用数据。

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>

#include "fileio.h"
#include "service_query.h"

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

    bool near(double a, double b)
    {
        return std::fabs(a - b) < 1e-9;
    }

    std::string capture(const std::function<void()>& action)
    {
        std::ostringstream buffer;
        std::streambuf* old = std::cout.rdbuf(buffer.rdbuf());
        try
        {
            action();
        }
        catch (...)
        {
            std::cout.rdbuf(old);
            throw;
        }
        std::cout.rdbuf(old);
        return buffer.str();
    }

    bool has(const std::string& text, const std::string& part)
    {
        return text.find(part) != std::string::npos;
    }

    std::string orderOf(const StudentList& students)
    {
        std::string result;
        for (const StudentNode* s = students.head(); s != nullptr; s = s->next)
        {
            if (!result.empty())
            {
                result += ",";
            }
            result += s->id;
        }
        return result;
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

    bool hasScoreOf(const StudentList& students, const std::string& studentId,
        const std::string& examId, int subject)
    {
        const StudentNode* student = students.find(studentId);
        if (student == nullptr)
        {
            return true;
        }
        const ScoreNode* node = student->scores.find(examId);
        if (node == nullptr)
        {
            return true;
        }
        return node->hasScore[subject];
    }

    const double kFull100[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};
    const bool kAllIncluded[SUBJECT_COUNT] = {true, true, true, true, true, true, true, true, true};

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cout << "用法：c-integration <数据目录>\n";
        return 2;
    }
    const std::string dataDir = argv[1];

    // ---------- 第一次启动：加载专用数据 ----------
    ExamList exams;
    StudentList students;
    LoadReport report;
    check(fileio::loadAll(dataDir, exams, students, report) == Result::Ok,
        "集成：首次加载专用数据返回 Ok");
    check(report.examCount == 4, "集成：加载考试 4 场");
    check(report.studentCount == 4, "集成：加载学生 4 人");
    check(report.scoreCount == 6, "集成：加载成绩 6 条");
    check(report.skippedCount == 0, "集成：加载跳过 0 条");

    check(near(totalOf(students, "20230101", "E01"), 899.0), "集成：20230101 E01 总分 899");
    check(near(totalOf(students, "20230102", "E01"), 750.75), "集成：20230102 E01 总分 750.75");
    check(near(totalOf(students, "20230103", "E01"), 670.0), "集成：20230103 E01 总分 670（缺数学）");
    check(near(totalOf(students, "00000006", "E01"), 0.0), "集成：00000006 E01 完整零分 0");
    check(near(totalOf(students, "20230101", "E02"), 752.0), "集成：20230101 E02 总分 752");
    check(near(totalOf(students, "20230102", "E05"), 0.0), "集成：20230102 E05 全缺考 0");
    check(hasScoreOf(students, "20230103", "E01", SUB_MATH) == false,
        "集成：20230103 数学缺考标记正确");
    check(hasScoreOf(students, "20230101", "E02", SUB_PHYSICS) == false,
        "集成：E02 物理不考标记正确");

    // ---------- 无成绩考试的删除与修改（专用数据 E04 / E05） ----------
    std::string out = capture([&]
    {
        query::queryByExam(students, exams, "E04");
    });
    check(has(out, "未找到"), "集成：E04 无任何成绩记录");

    check(query::removeExam(exams, students, "E05") == Result::Invalid,
        "集成：E05 只有全缺考记录，拒绝删除");
    check(query::removeExam(exams, students, "E01") == Result::Invalid,
        "集成：E01 有成绩记录，拒绝删除");
    check(query::removeExam(exams, students, "E02") == Result::Invalid,
        "集成：E02 有成绩记录，拒绝删除");

    double fullE04New[SUBJECT_COUNT] = {120, 120, 120, 0, 0, 100, 100, 100, 100};
    bool incE04New[SUBJECT_COUNT] = {true, true, true, false, false, true, true, true, true};
    check(query::updateExam(exams, students, "E04", "无成绩考试（改）", "2026-05-11",
        fullE04New, incE04New) == Result::Ok,
        "集成：无成绩考试 E04 可自由修改名称、日期、满分与计入状态");
    check(exams.find("E04")->fullScore[SUB_CHINESE] == 120.0,
        "集成：E04 新满分已生效");
    check(query::updateExam(exams, students, "E02", "期末考试", "2026-06-25",
        kFull100, kAllIncluded) == Result::Invalid,
        "集成：有成绩的 E02 不允许缩小满分与改计入状态");
    check(query::removeExam(exams, students, "E04") == Result::Ok,
        "集成：无成绩考试 E04 可删除");
    check(exams.find("E04") == nullptr, "集成：E04 删除后查不到");

    // ---------- 修改数据 ----------
    check(query::addStudent(students, "20230107", "周九", "计科2303") == Result::Ok,
        "集成：新增学生 20230107");
    const double newbie[SUBJECT_COUNT] = {100, 100, 100, 60, 60, 60, 60, 60, 60};
    check(query::addScore(students, exams, "20230107", "E01", newbie, kAllIncluded) == Result::Ok,
        "集成：为 20230107 新增 E01 成绩");
    check(near(totalOf(students, "20230107", "E01"), 660.0),
        "集成：20230107 新增成绩总分 660");

    check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 100.0) ==
        Result::Ok,
        "集成：20230101 E01 语文改为 100");
    check(near(totalOf(students, "20230101", "E01"), 881.0),
        "集成：20230101 修改后总分 881");

    check(query::updateScore(students, exams, "20230102", "E05", SUB_CHINESE, 88.0, true) ==
        Result::Ok,
        "集成：20230102 E05 全缺考记录恢复语文 88");
    check(near(totalOf(students, "20230102", "E05"), 88.0),
        "集成：20230102 E05 恢复后总分 88");

    // ---------- 排序与排名（保存前） ----------
    check(query::sortStudentsByTotal(students, exams, "E01", false) == Result::Ok,
        "集成：按 E01 总分降序成功");
    check(orderOf(students) == "20230101,20230102,20230103,20230107,00000006",
        "集成：排序顺序 881/750.75/670/660/0");

    out = capture([&]
    {
        query::rankExam(students, exams, "E01");
    });
    check(has(out, "第 1 名  20230101  张三  总分=881"), "集成：排名第 1 名 881");
    check(has(out, "第 2 名  20230102  李四  总分=750.75"), "集成：排名第 2 名 750.75");
    check(has(out, "第 3 名  20230107  周九  总分=660"), "集成：排名第 3 名 660");
    check(has(out, "第 4 名  00000006  林八  总分=0"), "集成：排名第 4 名完整零分");
    check(has(out, "  20230103  王五"), "集成：数学缺考者不参与总排名");

    // ---------- 主动保存 ----------
    check(fileio::saveAll(dataDir, exams, students) == Result::Ok,
        "集成：主动保存返回 Ok");

    // ---------- 重启：重新加载并核对 ----------
    ExamList exams2;
    StudentList students2;
    LoadReport report2;
    check(fileio::loadAll(dataDir, exams2, students2, report2) == Result::Ok,
        "集成：保存后重新加载返回 Ok");
    check(report2.examCount == 3, "集成：重读考试 3 场（E04 已删除）");
    check(report2.studentCount == 5, "集成：重读学生 5 人");
    check(report2.scoreCount == 7, "集成：重读成绩 7 条");
    check(report2.skippedCount == 0, "集成：重读跳过 0 条");

    check(exams2.find("E04") == nullptr, "集成：重新加载后 E04 仍不存在");
    check(near(totalOf(students2, "20230101", "E01"), 881.0),
        "集成：重读后 20230101 E01 总分仍为 881");
    check(near(totalOf(students2, "20230102", "E01"), 750.75),
        "集成：重读后 20230102 E01 总分仍为 750.75");
    check(near(totalOf(students2, "20230103", "E01"), 670.0),
        "集成：重读后 20230103 E01 总分仍为 670");
    check(near(totalOf(students2, "00000006", "E01"), 0.0),
        "集成：重读后 00000006 E01 完整零分仍为 0");
    check(near(totalOf(students2, "20230107", "E01"), 660.0),
        "集成：重读后新增学生 20230107 总分仍为 660");
    check(near(totalOf(students2, "20230101", "E02"), 752.0),
        "集成：重读后 20230101 E02 总分仍为 752");
    check(near(totalOf(students2, "20230102", "E05"), 88.0),
        "集成：重读后 20230102 E05 总分仍为 88");

    check(hasScoreOf(students2, "20230103", "E01", SUB_MATH) == false,
        "集成：重读后数学缺考标记保持");
    check(hasScoreOf(students2, "20230101", "E02", SUB_PHYSICS) == false &&
        hasScoreOf(students2, "20230101", "E02", SUB_CHEMISTRY) == false,
        "集成：重读后不考科目标记保持");
    check(hasScoreOf(students2, "20230102", "E05", SUB_CHINESE) == true &&
        hasScoreOf(students2, "20230102", "E05", SUB_MATH) == false,
        "集成：重读后 E05 只恢复语文一科");
    check(students2.find("20230107") != nullptr &&
        students2.find("20230107")->name == "周九" &&
        students2.find("20230107")->className == "计科2303",
        "集成：重读后新增学生信息完整");

    // 重读内存中的总分必须与“计入且有有效成绩”的合计一致
    bool totalMatches = true;
    for (const StudentNode* s = students2.head(); s != nullptr; s = s->next)
    {
        for (const ScoreNode* r = s->scores.head(); r != nullptr; r = r->next)
        {
            const ExamNode* e = exams2.find(r->examId);
            if (e == nullptr)
            {
                totalMatches = false;
                continue;
            }
            double sum = 0.0;
            for (int i = 0; i < SUBJECT_COUNT; ++i)
            {
                if (e->included[i] && r->hasScore[i])
                {
                    sum += r->score[i];
                }
            }
            if (!near(sum, r->total))
            {
                totalMatches = false;
            }
        }
    }
    check(totalMatches, "集成：重读后每条成绩的总分都等于计入且有成绩科目之和");

    // 重启后查询仍可用
    out = capture([&]
    {
        query::queryByExam(students2, exams2, "E01");
    });
    check(has(out, "期中考试（E01）"), "集成：重启后按考试查询可用");
    std::string::size_type pos = 0;
    int studentLines = 0;
    while ((pos = out.find("学号：", pos)) != std::string::npos)
    {
        ++studentLines;
        pos += 3;
    }
    check(studentLines == 5, "集成：重启后 E01 查询输出 5 名学生");

    out = capture([&]
    {
        query::queryByExam(students2, exams2, "E04");
    });
    check(has(out, "未找到考试 E04"), "集成：重启后按已删除的 E04 查询提示未找到");

    check(query::addExam(exams2, "E06", "新增考试", "2026-10-01", kFull100, kAllIncluded) ==
        Result::Ok,
        "集成：重启后仍可新增考试");
    check(exams2.find("E06") != nullptr, "集成：新增考试 E06 可查到");

    std::cout << "C 集成 checks " << checks << ", failures " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
