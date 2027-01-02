// C 模块 M2 测试公共夹具：真实链表数据构造与输出捕获工具。
// 只依赖 include/list.h 与 include/service_query.h，供 tests/c-m2/c-m2.cpp、tests/c-m2/c-menu.cpp 共用。
// tests/c-integration.cpp 走 fileio 从文件加载，不需要本夹具。

#pragma once

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>

#include "service_query.h"

// ---------- 场景数据（与 data/exams.txt / data/students.txt / data/scores.txt 一致） ----------

// E01 满分：语数英 150，其余 100；九科全部计入
const double kFullE01[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
const bool kAllIncluded[SUBJECT_COUNT] = {true, true, true, true, true, true, true, true, true};
// E02 满分：物理、化学不考
const double kFullE02[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
const bool kIncE02[SUBJECT_COUNT] = {true, true, true, false, false, true, true, true, true};
// E03 满分：九科各 100
const double kFullE03[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};
const double kFull100[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};

inline void fill(double target[SUBJECT_COUNT], double value)
{
    for (int i = 0; i < SUBJECT_COUNT; ++i)
    {
        target[i] = value;
    }
}

inline void fillBool(bool target[SUBJECT_COUNT], bool value)
{
    for (int i = 0; i < SUBJECT_COUNT; ++i)
    {
        target[i] = value;
    }
}

// 夹具构造直接使用 A 的链表接口写入，绕过 C 的业务校验，
// 这样被测函数面对的是真实链表与真实数据，而不是被测函数自己生成的数据。
inline void addExamNode(ExamList& exams, const std::string& id, const std::string& name,
    const std::string& date, const double full[SUBJECT_COUNT],
    const bool included[SUBJECT_COUNT])
{
    if (!exams.add(id, name, date, full, included))
    {
        std::cerr << "fixture addExam failed: " << id << "\n";
    }
}

inline void addStudentNode(StudentList& students, const std::string& id,
    const std::string& name, const std::string& className)
{
    if (!students.add(id, name, className))
    {
        std::cerr << "fixture addStudent failed: " << id << "\n";
    }
}

inline void addRecordNode(StudentList& students, const std::string& studentId,
    const std::string& examId, const double scores[SUBJECT_COUNT],
    const bool hasScore[SUBJECT_COUNT])
{
    StudentNode* s = students.find(studentId);
    if (s == nullptr)
    {
        std::cerr << "fixture addRecord missing student: " << studentId << "\n";
        return;
    }
    double clean[SUBJECT_COUNT] = {0.0};
    bool flags[SUBJECT_COUNT] = {false};
    double total = 0.0;
    for (int i = 0; i < SUBJECT_COUNT; ++i)
    {
        if (hasScore[i])
        {
            clean[i] = scores[i];
            flags[i] = true;
            total += scores[i];
        }
    }
    if (!s->scores.add(examId, clean, flags, total))
    {
        std::cerr << "fixture addRecord failed: " << studentId << "/" << examId << "\n";
    }
}

inline void buildExams(ExamList& exams)
{
    addExamNode(exams, "E01", "期中考试", "2026-04-20", kFullE01, kAllIncluded);
    addExamNode(exams, "E02", "期末考试", "2026-06-25", kFullE02, kIncE02);
    addExamNode(exams, "E03", "阶段测验", "2026-09-20", kFullE03, kAllIncluded);
}

// data/exams.txt + data/students.txt + data/scores.txt 原样构造：
// 三场考试、六名学生、十三条成绩记录。
inline void buildRealData(ExamList& exams, StudentList& students)
{
    buildExams(exams);

    addStudentNode(students, "20230101", "张三", "计科2301");
    addStudentNode(students, "20230102", "李四", "计科2301");
    addStudentNode(students, "20230103", "王五", "计科2301");
    addStudentNode(students, "20230104", "赵六", "计科2302");
    addStudentNode(students, "20230105", "陈七", "计科2302");
    addStudentNode(students, "00000006", "林八", "计科2302");

    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];

    // E01：20230101 = 899
    const double e01_1[SUBJECT_COUNT] = {118, 132, 126, 82, 88, 90, 85, 87, 91};
    addRecordNode(students, "20230101", "E01", e01_1, kAllIncluded);
    // E01：20230102 完整零分 = 0
    fill(sc, 0.0);
    fillBool(hs, true);
    addRecordNode(students, "20230102", "E01", sc, hs);
    // E01：20230103 满分 = 1050
    const double e01_3[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
    addRecordNode(students, "20230103", "E01", e01_3, kAllIncluded);
    // E01：20230104 数学缺考 = 670
    const double e01_4[SUBJECT_COUNT] = {100, 0, 110, 70, 80, 60, 75, 85, 90};
    bool hs4[SUBJECT_COUNT] = {true, false, true, true, true, true, true, true, true};
    addRecordNode(students, "20230104", "E01", e01_4, hs4);
    // E01：20230105 全缺考 = 0
    fill(sc, 0.0);
    fillBool(hs, false);
    addRecordNode(students, "20230105", "E01", sc, hs);
    // E01：00000006 = 899（与 20230101 同分）
    addRecordNode(students, "00000006", "E01", e01_1, kAllIncluded);

    // E02：物理、化学不考（hasScore=false）
    const double e02_1[SUBJECT_COUNT] = {121, 138, 130, 0, 0, 92, 88, 90, 93};
    const double e02_2[SUBJECT_COUNT] = {90, 90, 90, 0, 0, 60, 60, 60, 60};
    const double e02_3[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
    const double e02_4[SUBJECT_COUNT] = {100, 110, 0, 0, 0, 70, 70, 70, 70};
    bool hsE02_4[SUBJECT_COUNT] = {true, true, false, false, false, true, true, true, true};
    addRecordNode(students, "20230101", "E02", e02_1, kIncE02);   // = 752
    addRecordNode(students, "20230102", "E02", e02_2, kIncE02);   // = 510
    addRecordNode(students, "20230103", "E02", e02_3, kIncE02);   // = 850
    addRecordNode(students, "20230104", "E02", e02_4, hsE02_4);   // = 490，英语缺考

    // E03：含两位小数
    const double e03_1[SUBJECT_COUNT] = {80.5, 90, 85.25, 70, 80, 90, 80, 85, 90};
    const double e03_2[SUBJECT_COUNT] = {60, 60, 60, 60, 60, 60, 60, 60, 60};
    const double e03_3[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};
    addRecordNode(students, "20230101", "E03", e03_1, kAllIncluded);   // = 750.75
    addRecordNode(students, "20230102", "E03", e03_2, kAllIncluded);   // = 540
    addRecordNode(students, "20230103", "E03", e03_3, kAllIncluded);   // = 900
}

// 归一到“学号升序”的标准顺序，保证每个排序断言都有确定起点。
inline void resetOrder(StudentList& students)
{
    query::sortStudentsById(students, true);
}

// 当前链表顺序（学号以逗号连接）。
inline std::string orderOf(const StudentList& students)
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

// 捕获被测函数的打印输出，避免干扰汇总行。
inline std::string capture(const std::function<void()>& action)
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

inline bool has(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

inline int countOf(const std::string& text, const std::string& part)
{
    int total = 0;
    std::string::size_type pos = 0;
    while ((pos = text.find(part, pos)) != std::string::npos)
    {
        ++total;
        pos += part.size();
    }
    return total;
}
