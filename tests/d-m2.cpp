// D 模块 M2 真实 C++ 统计验证程序。
// 使用真实 ExamList / StudentList / ScoreList 与真实 src/service_stat.cpp，
// 只依赖 include/list.h 与 include/service_stat.h，不依赖 B 的文件加载器。
//
// 数据来源：data/exams.txt、data/students.txt、data/scores.txt（E01/E02/E03 原样录入）
// 以及 A《给 D 的 M2 任务说明》第六节列出的边界场景。
//
// 编译运行见 tools/test-d-m2.ps1；期望输出见 tests/d-m2-expected.txt。

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include "service_stat.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const std::string& label) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << label << "\n";
    }
}

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

void checkNear(double actual, double expected, const std::string& label) {
    check(near(actual, expected), label);
}

void checkDist(const int actual[5], int a, int b, int c, int d, int e,
               const std::string& label) {
    const int expected[5] = {a, b, c, d, e};
    bool ok = true;
    for (int i = 0; i < 5; ++i) {
        if (actual[i] != expected[i]) ok = false;
    }
    check(ok, label);
}

// E01 满分：语数英 150，其余 100；全部计入
const double kFullE01[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
const bool kAllIncluded[SUBJECT_COUNT] = {true, true, true, true, true, true, true, true, true};
// E02 满分：物理、化学不考
const double kFullE02[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
const bool kIncE02[SUBJECT_COUNT] = {true, true, true, false, false, true, true, true, true};
// E03 满分：九科各 100
const double kFullE03[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};

double sumIncluded(const ExamNode* exam, const double scores[SUBJECT_COUNT],
                   const bool has[SUBJECT_COUNT]) {
    double sum = 0.0;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (exam->included[i] && has[i]) sum += scores[i];
    }
    return sum;
}

void addExam(ExamList& exams, const std::string& id, const std::string& name,
             const std::string& date, const double full[SUBJECT_COUNT],
             const bool included[SUBJECT_COUNT]) {
    if (!exams.add(id, name, date, full, included)) {
        std::cerr << "addExam failed: " << id << "\n";
    }
}

void addStudent(StudentList& students, const std::string& id,
                const std::string& name, const std::string& className) {
    if (!students.add(id, name, className)) {
        std::cerr << "addStudent failed: " << id << "\n";
    }
}

void addRecord(StudentList& students, const ExamList& exams,
               const std::string& studentId, const std::string& examId,
               const double scores[SUBJECT_COUNT], const bool has[SUBJECT_COUNT]) {
    StudentNode* s = students.find(studentId);
    const ExamNode* e = exams.find(examId);
    if (s == nullptr || e == nullptr) {
        std::cerr << "addRecord failed: " << studentId << "/" << examId << "\n";
        return;
    }
    if (!s->scores.add(examId, scores, has, sumIncluded(e, scores, has))) {
        std::cerr << "scores.add failed: " << studentId << "/" << examId << "\n";
    }
}

void makeBlank(double scores[SUBJECT_COUNT], bool has[SUBJECT_COUNT]) {
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        scores[i] = 0.0;
        has[i] = false;
    }
}

// 按 data/*.txt 原样构造三场考试、六名学生、十三条成绩记录。
void buildRealData(ExamList& exams, StudentList& students) {
    addExam(exams, "E01", "期中考试", "2026-04-20", kFullE01, kAllIncluded);
    addExam(exams, "E02", "期末考试", "2026-06-25", kFullE02, kIncE02);
    addExam(exams, "E03", "阶段测验", "2026-09-20", kFullE03, kAllIncluded);

    addStudent(students, "20230101", "张三", "计科2301");
    addStudent(students, "20230102", "李四", "计科2301");
    addStudent(students, "20230103", "王五", "计科2301");
    addStudent(students, "20230104", "赵六", "计科2302");
    addStudent(students, "20230105", "陈七", "计科2302");
    addStudent(students, "00000006", "林八", "计科2302");

    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];

    // E01: 20230101 899
    const double e01_1[SUBJECT_COUNT] = {118, 132, 126, 82, 88, 90, 85, 87, 91};
    addRecord(students, exams, "20230101", "E01", e01_1, kAllIncluded);
    // E01: 20230102 完整零分
    makeBlank(sc, hs);
    for (int i = 0; i < SUBJECT_COUNT; ++i) { sc[i] = 0; hs[i] = true; }
    addRecord(students, exams, "20230102", "E01", sc, hs);
    // E01: 20230103 满分 1050
    const double e01_3[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
    addRecord(students, exams, "20230103", "E01", e01_3, kAllIncluded);
    // E01: 20230104 数学缺考
    const double e01_4[SUBJECT_COUNT] = {100, 0, 110, 70, 80, 60, 75, 85, 90};
    bool hs4[SUBJECT_COUNT] = {true, false, true, true, true, true, true, true, true};
    addRecord(students, exams, "20230104", "E01", e01_4, hs4);
    // E01: 20230105 全缺考
    makeBlank(sc, hs);
    addRecord(students, exams, "20230105", "E01", sc, hs);
    // E01: 00000006 899
    addRecord(students, exams, "00000006", "E01", e01_1, kAllIncluded);

    // E02: 物理、化学不考（hasScore=false）
    const bool hsE02[SUBJECT_COUNT] = {true, true, true, false, false, true, true, true, true};
    const double e02_1[SUBJECT_COUNT] = {121, 138, 130, 0, 0, 92, 88, 90, 93};
    const double e02_2[SUBJECT_COUNT] = {90, 90, 90, 0, 0, 60, 60, 60, 60};
    const double e02_3[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
    const double e02_4[SUBJECT_COUNT] = {100, 110, 0, 0, 0, 70, 70, 70, 70};
    bool hsE02_4[SUBJECT_COUNT] = {true, true, false, false, false, true, true, true, true};
    addRecord(students, exams, "20230101", "E02", e02_1, hsE02);
    addRecord(students, exams, "20230102", "E02", e02_2, hsE02);
    addRecord(students, exams, "20230103", "E02", e02_3, hsE02);
    addRecord(students, exams, "20230104", "E02", e02_4, hsE02_4);

    // E03: 750.75 / 540 / 900
    const double e03_1[SUBJECT_COUNT] = {80.50, 90, 85.25, 70, 80, 90, 80, 85, 90};
    const double e03_2[SUBJECT_COUNT] = {60, 60, 60, 60, 60, 60, 60, 60, 60};
    const double e03_3[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};
    addRecord(students, exams, "20230101", "E03", e03_1, kAllIncluded);
    addRecord(students, exams, "20230102", "E03", e03_2, kAllIncluded);
    addRecord(students, exams, "20230103", "E03", e03_3, kAllIncluded);
}

void verifyE01(const ExamList& exams, const StudentList& students) {
    ExamStats st;
    stats::calcExamStats(students, exams, "E01", st);
    check(st.examId == "E01", "E01 examId 回填");
    check(st.validCount == 4, "E01 总分有效人数 4");
    checkNear(st.averageTotal, 712.0, "E01 平均总分 712");
    checkNear(st.maxTotal, 1050.0, "E01 最高总分 1050");
    checkNear(st.minTotal, 0.0, "E01 最低总分 0（完整零分计入）");
    checkNear(st.passRate, 0.75, "E01 及格率 0.75");
    checkDist(st.distribution, 1, 0, 0, 2, 1, "E01 五档 1/0/0/2/1");

    // ExamStats.subjects 九科顺序与单科口径
    check(st.subjects[SUB_CHINESE].subject == SUB_CHINESE, "E01 subjects[0] 下标");
    check(st.subjects[SUB_CHINESE].validCount == 5, "E01 语文有效人数 5");
    checkNear(st.subjects[SUB_CHINESE].averageScore, 97.2, "E01 语文平均 97.2");
    checkNear(st.subjects[SUB_CHINESE].fullScore, 150.0, "E01 语文满分 150");
    checkNear(st.subjects[SUB_CHINESE].passRate, 0.8, "E01 语文及格率 0.8");
    check(st.subjects[SUB_MATH].validCount == 4, "E01 嵌入数学有效人数 4");
    checkNear(st.subjects[SUB_MATH].averageScore, 103.5, "E01 嵌入数学平均 103.5");
    checkNear(st.subjects[SUB_MATH].rate, 0.69, "E01 嵌入数学得分率 0.69");
    checkNear(st.subjects[SUB_MATH].passRate, 0.75, "E01 嵌入数学及格率 0.75");
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        checkNear(st.subjects[i].fullScore, kFullE01[i], "E01 subjects 满分保留");
    }

    SubjectRate arr[SUBJECT_COUNT];
    const int n = stats::calcSubjectStats(students, exams, "E01", arr, SUBJECT_COUNT);
    check(n == 9, "E01 calcSubjectStats 返回 9 科");
    check(arr[SUB_MATH].validCount == 4, "E01 数学有效人数 4");
    checkNear(arr[SUB_MATH].averageScore, 103.5, "E01 数学平均 103.5");
    checkNear(arr[SUB_MATH].fullScore, 150.0, "E01 数学满分 150");
    checkNear(arr[SUB_MATH].rate, 0.69, "E01 数学得分率 0.69");
    checkNear(arr[SUB_MATH].passRate, 0.75, "E01 数学及格率 0.75");
}

void verifyE02(const ExamList& exams, const StudentList& students) {
    ExamStats st;
    stats::calcExamStats(students, exams, "E02", st);
    check(st.validCount == 3, "E02 完整人数 3");
    checkNear(st.averageTotal, 704.0, "E02 平均总分 704");
    checkNear(st.maxTotal, 850.0, "E02 最高总分 850");
    checkNear(st.minTotal, 510.0, "E02 最低总分 510");
    checkNear(st.passRate, 1.0, "E02 及格率 1.0");
    check(st.subjects[SUB_PHYSICS].validCount == 0, "E02 物理不考有效人数 0");
    checkNear(st.subjects[SUB_PHYSICS].fullScore, 0.0, "E02 物理不考满分 0");
    check(st.subjects[SUB_CHEMISTRY].validCount == 0, "E02 化学不考有效人数 0");
    checkNear(st.subjects[SUB_CHEMISTRY].fullScore, 0.0, "E02 化学不考满分 0");
    check(st.subjects[SUB_MATH].validCount == 4, "E02 数学有效人数 4");
    checkNear(st.subjects[SUB_MATH].averageScore, 122.0, "E02 数学平均 122");

    SubjectRate arr[SUBJECT_COUNT];
    check(stats::calcSubjectStats(students, exams, "E02", arr, SUBJECT_COUNT) == 9,
          "E02 calcSubjectStats 返回 9 科");
    check(arr[SUB_PHYSICS].validCount == 0 && near(arr[SUB_PHYSICS].fullScore, 0.0),
          "E02 单科返回物理不考也占位");
}

void verifyE03(const ExamList& exams, const StudentList& students) {
    ExamStats st;
    stats::calcExamStats(students, exams, "E03", st);
    check(st.validCount == 3, "E03 完整人数 3");
    checkNear(st.averageTotal, 730.25, "E03 平均总分 730.25");
    checkNear(st.maxTotal, 900.0, "E03 最高总分 900");
    checkNear(st.minTotal, 540.0, "E03 最低总分 540");
    checkNear(st.passRate, 1.0, "E03 及格率 1.0");
    checkDist(st.distribution, 0, 1, 0, 1, 1, "E03 五档 0/1/0/1/1");
}

void verifyEmptyAndAllAbsent(const ExamList& exams) {
    StudentList empty;
    ExamStats st;
    stats::calcExamStats(empty, exams, "E01", st);
    check(st.examId == "E01", "空学生链表 examId 回填");
    check(st.validCount == 0, "空学生链表 validCount 0");
    checkNear(st.averageTotal, 0.0, "空学生链表 averageTotal 0");
    checkNear(st.maxTotal, 0.0, "空学生链表 maxTotal 0");
    checkNear(st.minTotal, 0.0, "空学生链表 minTotal 0");
    checkNear(st.passRate, 0.0, "空学生链表 passRate 0");
    checkDist(st.distribution, 0, 0, 0, 0, 0, "空学生链表五档全 0");
    check(st.subjects[SUB_MATH].validCount == 0, "空学生链表数学有效人数 0");
    checkNear(st.subjects[SUB_MATH].fullScore, 150.0, "空学生链表仍保留考试满分");

    SubjectRate arr[SUBJECT_COUNT];
    check(stats::calcSubjectStats(empty, exams, "E01", arr, SUBJECT_COUNT) == 9,
          "空学生链表 calcSubjectStats 返回 9");
    check(arr[SUB_MATH].validCount == 0 && near(arr[SUB_MATH].fullScore, 150.0),
          "空学生链表单科无数据保留考试满分");

    // 全缺考：与空链表表现一致
    StudentList allAbsent;
    addStudent(allAbsent, "S1", "甲", "班1");
    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];
    makeBlank(sc, hs);
    addRecord(allAbsent, exams, "S1", "E01", sc, hs);
    ExamStats st2;
    stats::calcExamStats(allAbsent, exams, "E01", st2);
    check(st2.validCount == 0 && near(st2.averageTotal, 0.0), "全缺考总分均为 0");
    checkNear(st2.subjects[SUB_CHINESE].fullScore, 150.0, "全缺考仍保留语文满分");
    check(st2.subjects[SUB_CHINESE].validCount == 0, "全缺考语文有效人数 0");
}

void verifySingleStudentAndMissingOne(const ExamList& exams) {
    // 仅一人且成绩完整
    StudentList one;
    addStudent(one, "S1", "甲", "班1");
    const double sc1[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
    addRecord(one, exams, "S1", "E01", sc1, kAllIncluded);
    ExamStats st;
    stats::calcExamStats(one, exams, "E01", st);
    check(st.validCount == 1, "仅一人 validCount 1");
    checkNear(st.averageTotal, 1050.0, "仅一人平均 1050");
    checkNear(st.maxTotal, 1050.0, "仅一人最高 1050");
    checkNear(st.minTotal, 1050.0, "仅一人最低 1050");
    checkNear(st.passRate, 1.0, "仅一人及格率 1");
    checkDist(st.distribution, 0, 0, 0, 0, 1, "仅一人五档 0/0/0/0/1");

    // 仅一人且全部有效零分：完整零分是合法记录
    StudentList zero;
    addStudent(zero, "S1", "甲", "班1");
    double z[SUBJECT_COUNT];
    bool hz[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) { z[i] = 0; hz[i] = true; }
    addRecord(zero, exams, "S1", "E01", z, hz);
    ExamStats stz;
    stats::calcExamStats(zero, exams, "E01", stz);
    check(stz.validCount == 1, "仅一人全零分 validCount 1");
    checkNear(stz.averageTotal, 0.0, "仅一人全零分平均 0");
    checkNear(stz.maxTotal, 0.0, "仅一人全零分最高 0");
    checkNear(stz.minTotal, 0.0, "仅一人全零分最低 0");
    checkNear(stz.passRate, 0.0, "仅一人全零分及格率 0");
    checkDist(stz.distribution, 1, 0, 0, 0, 0, "仅一人全零分五档 1/0/0/0/0");
    checkNear(stz.subjects[SUB_MATH].averageScore, 0.0, "全零分单科平均 0");
    checkNear(stz.subjects[SUB_MATH].rate, 0.0, "全零分单科得分率 0");

    // 缺一科：总分排除，其他单科照常统计
    StudentList missOne;
    addStudent(missOne, "S1", "甲", "班1");
    addStudent(missOne, "S2", "乙", "班1");
    const double s1[SUBJECT_COUNT] = {100, 0, 110, 70, 80, 60, 75, 85, 90};
    const bool h1[SUBJECT_COUNT] = {true, false, true, true, true, true, true, true, true};
    addRecord(missOne, exams, "S1", "E01", s1, h1);
    addRecord(missOne, exams, "S2", "E01", sc1, kAllIncluded);
    ExamStats stm;
    stats::calcExamStats(missOne, exams, "E01", stm);
    check(stm.validCount == 1, "缺一科总分只算完整者 1 人");
    checkNear(stm.averageTotal, 1050.0, "缺一科总分平均 1050");
    check(stm.subjects[SUB_CHINESE].validCount == 2, "缺一科不影响语文有效人数 2");
    checkNear(stm.subjects[SUB_CHINESE].averageScore, 125.0, "缺一科语文平均 125");
    check(stm.subjects[SUB_MATH].validCount == 1, "缺一科数学有效人数 1");
    checkNear(stm.subjects[SUB_MATH].averageScore, 150.0, "缺一科数学平均 150");
}

void verifyNoCompleteButSomeSubject(const ExamList& exams) {
    // 总分无完整学生时，单科结果仍应照常填充（文档与实现行为统一）
    StudentList students;
    addStudent(students, "S1", "甲", "班1");
    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];
    makeBlank(sc, hs);
    sc[SUB_CHINESE] = 120;
    hs[SUB_CHINESE] = true; // 只考语文，总分不完整
    addRecord(students, exams, "S1", "E01", sc, hs);

    ExamStats st;
    stats::calcExamStats(students, exams, "E01", st);
    check(st.validCount == 0, "无完整学生总分 validCount 0");
    checkNear(st.averageTotal, 0.0, "无完整学生平均总分 0");
    checkDist(st.distribution, 0, 0, 0, 0, 0, "无完整学生五档全 0");
    check(st.subjects[SUB_CHINESE].validCount == 1, "无完整学生语文有效人数仍为 1");
    checkNear(st.subjects[SUB_CHINESE].averageScore, 120.0, "无完整学生语文平均 120");
    checkNear(st.subjects[SUB_CHINESE].rate, 0.8, "无完整学生语文得分率 0.8");
    check(st.subjects[SUB_MATH].validCount == 0, "无完整学生数学有效人数 0");
    checkNear(st.subjects[SUB_MATH].fullScore, 150.0, "无完整学生数学保留考试满分 150");

    // 某科全体无数据：保留考试满分，validCount=0
    SubjectRate arr[SUBJECT_COUNT];
    check(stats::calcSubjectStats(students, exams, "E01", arr, SUBJECT_COUNT) == 9,
          "单科无数据仍返回 9 科");
    check(arr[SUB_MATH].validCount == 0, "单科无数据 validCount 0");
    checkNear(arr[SUB_MATH].fullScore, 150.0, "单科无数据 fullScore 保留 150");
    checkNear(arr[SUB_MATH].averageScore, 0.0, "单科无数据 averageScore 0");
    checkNear(arr[SUB_MATH].rate, 0.0, "单科无数据 rate 0");
    checkNear(arr[SUB_MATH].passRate, 0.0, "单科无数据 passRate 0");
}

void verifyArrayCapacityAndInvalidExam(const ExamList& exams, const StudentList& students) {
    SubjectRate arr[16];

    check(stats::calcSubjectStats(students, exams, "E01", nullptr, 9) == 0,
          "空指针返回 0");
    check(stats::calcSubjectStats(students, exams, "E01", arr, 0) == 0,
          "容量 0 返回 0");
    check(stats::calcSubjectStats(students, exams, "E01", arr, -1) == 0,
          "负容量返回 0");
    check(stats::calcSubjectStats(students, exams, "E01", arr, 1) == 1,
          "容量 1 返回 1");
    check(arr[0].subject == SUB_CHINESE, "容量 1 填充语文");
    check(stats::calcSubjectStats(students, exams, "E01", arr, 4) == 4,
          "容量小于 9 返回 4");
    check(arr[3].subject == SUB_PHYSICS, "容量 4 填充到物理");
    check(stats::calcSubjectStats(students, exams, "E01", arr, 16) == 9,
          "容量大于 9 返回 9");

    // 无效考试：先污染 out，再调用，验证重置契约
    ExamStats st;
    st.examId = "DIRTY";
    st.validCount = 99;
    st.averageTotal = 999;
    st.maxTotal = 999;
    st.minTotal = 999;
    st.passRate = 0.5;
    st.distribution[0] = 7;
    st.subjects[0].validCount = 7;
    st.subjects[0].fullScore = 777;
    stats::calcExamStats(students, exams, "E99", st);
    check(st.examId == "E99", "无效考试 examId 原样回填");
    check(st.validCount == 0 && near(st.averageTotal, 0.0) &&
          near(st.maxTotal, 0.0) && near(st.minTotal, 0.0) &&
          near(st.passRate, 0.0) && st.distribution[0] == 0,
          "无效考试总分字段全部重置");
    check(st.subjects[0].validCount == 0 && near(st.subjects[0].fullScore, 0.0),
          "无效考试单科字段全部重置");

    // 连续重复调用：仍应得到同样结果，无残留
    stats::calcExamStats(students, exams, "E01", st);
    check(st.validCount == 4 && near(st.averageTotal, 712.0), "重复调用 E01 结果正确");
    stats::calcExamStats(students, exams, "E02", st);
    check(st.validCount == 3 && near(st.averageTotal, 704.0), "切换考试后 E02 结果正确");
    checkNear(st.subjects[SUB_PHYSICS].fullScore, 0.0, "切换考试后不考科满分清零");

    for (int i = 0; i < SUBJECT_COUNT; ++i) arr[i].validCount = 88;
    check(stats::calcSubjectStats(students, exams, "E99", arr, SUBJECT_COUNT) == 0,
          "无效考试单科返回 0");
}

std::string captureProgress(const StudentList& students, const ExamList& exams,
                            const std::string& a, const std::string& b) {
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
    stats::rankProgress(students, exams, a, b);
    std::cout.rdbuf(old);
    return captured.str();
}

void verifyM3Behavior(const ExamList& exams, const StudentList& students) {
    // 个人总分趋势：仅使用 buildRealData 的 E01/E02/E03 三场考试
    TrendPoint points[4];
    const int pn = stats::calcStudentTrend(students, exams, "20230101", ALL_SUBJECTS, points, 4);
    check(pn == 3, "个人总分趋势返回 3 点");
    if (pn == 3) {
        check(points[0].examId == "E01" && near(points[0].averageScore, 899.0) &&
              points[0].rank == 2, "20230101 E01 总分 899、第 2 名");
        check(points[1].examId == "E02" && near(points[1].averageScore, 752.0) &&
              points[1].rank == 2, "20230101 E02 总分 752、第 2 名");
        check(points[2].examId == "E03" && near(points[2].averageScore, 750.75) &&
              points[2].rank == 2, "20230101 E03 总分 750.75、第 2 名");
    }

    // 班级总分趋势：计科2301 完整人群平均分，有效班级点 rank=0
    TrendPoint classPoints[4];
    const int cn = stats::calcClassTrend(students, exams, "计科2301", ALL_SUBJECTS,
                                         classPoints, 4);
    check(cn == 3, "班级总分趋势返回 3 点");
    if (cn == 3) {
        check(classPoints[0].examId == "E01" &&
              near(classPoints[0].averageScore, 1949.0 / 3.0) && classPoints[0].rank == 0,
              "计科2301 E01 平均 1949/3、rank=0");
        check(classPoints[1].examId == "E02" &&
              near(classPoints[1].averageScore, 704.0) && classPoints[1].rank == 0,
              "计科2301 E02 平均 704、rank=0");
        check(classPoints[2].examId == "E03" &&
              near(classPoints[2].averageScore, 2190.75 / 3.0) && classPoints[2].rank == 0,
              "计科2301 E03 平均 2190.75/3、rank=0");
    }

    // E01 薄弱科：0.60 阈值 0 科，0.65 阈值仅语文
    SubjectRate weak[SUBJECT_COUNT];
    check(stats::findWeakSubjects(students, exams, "E01", 0.60, weak, SUBJECT_COUNT) == 0,
          "E01 阈值 0.60 薄弱科 0 科");
    const int wn = stats::findWeakSubjects(students, exams, "E01", 0.65, weak, SUBJECT_COUNT);
    check(wn == 1, "E01 阈值 0.65 薄弱科 1 科");
    if (wn == 1) {
        check(weak[0].subject == SUB_CHINESE, "E01 阈值 0.65 薄弱科为语文");
    }

    // E01 -> E02 进退步榜：捕获真实输出，核对个人名次与汇总
    const std::string out = captureProgress(students, exams, "E01", "E02");
    check(out.find("20230102 李四 计科2301 4 3 1 前进") != std::string::npos,
          "20230102 名次 4->3 前进 1");
    check(out.find("前进 1 人，后退 0 人，持平 2 人") != std::string::npos,
          "E01->E02 进退步汇总：前进 1、后退 0、持平 2");
}

} // namespace

int main() {
    ExamList exams;
    StudentList students;
    buildRealData(exams, students);
    check(exams.size() == 3, "真实考试数 3");
    check(students.size() == 6, "真实学生数 6");

    verifyE01(exams, students);
    verifyE02(exams, students);
    verifyE03(exams, students);
    verifyEmptyAndAllAbsent(exams);
    verifySingleStudentAndMissingOne(exams);
    verifyNoCompleteButSomeSubject(exams);
    verifyArrayCapacityAndInvalidExam(exams, students);
    verifyM3Behavior(exams, students);

    std::cout << "D M2 checks " << checks << ", failures " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
