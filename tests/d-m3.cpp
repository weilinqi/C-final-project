// D 模块 M3 真实 C++ 统计、趋势、强弱科、进退步榜与图表验证程序。
// 使用真实 ExamList / StudentList / ScoreList 与真实 src/service_stat.cpp、src/chart.cpp。
// 运行命令见 tools/test-d-m3.ps1；预期对照见 tests/d-m3-expected.txt。

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include "chart.h"
#include "service_stat.h"
#ifdef _WIN32
#include <windows.h>
#endif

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
    check(near(actual, expected), label + " (实际=" + std::to_string(actual) +
          ", 期望=" + std::to_string(expected) + ")");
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

void makeBlank(double scores[SUBJECT_COUNT], bool has[SUBJECT_COUNT]) {
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        scores[i] = 0.0;
        has[i] = false;
    }
}

void makeFull(bool has[SUBJECT_COUNT]) {
    for (int i = 0; i < SUBJECT_COUNT; ++i) has[i] = true;
}

const double kFullE01[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
const bool kAllIncluded[SUBJECT_COUNT] = {true, true, true, true, true, true, true, true, true};
const double kFullE02[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
const bool kIncE02[SUBJECT_COUNT] = {true, true, true, false, false, true, true, true, true};
const double kFullE03[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};

double sumIncluded(const ExamNode* exam, const double scores[SUBJECT_COUNT],
                   const bool has[SUBJECT_COUNT]) {
    double sum = 0.0;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (exam->included[i] && has[i]) sum += scores[i];
    }
    return sum;
}

void addExam(ExamList& exams, const std::string& id, const std::string& date,
             const double full[SUBJECT_COUNT], const bool included[SUBJECT_COUNT]) {
    if (!exams.add(id, "考试" + id, date, full, included)) {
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

// 故意以乱序加入考试（E03 -> E01 -> E02），并加入同日 E01B / E01A 验证排序；
// 学生与成绩与原 data/*.txt 的 E01/E02/E03 一致。
void buildData(ExamList& exams, StudentList& students) {
    addExam(exams, "E03", "2026-09-20", kFullE03, kAllIncluded);
    addExam(exams, "E01", "2026-04-20", kFullE01, kAllIncluded);
    addExam(exams, "E02", "2026-06-25", kFullE02, kIncE02);
    addExam(exams, "E00B", "2026-04-20", kFullE01, kAllIncluded);
    addExam(exams, "E00A", "2026-04-20", kFullE01, kAllIncluded);

    addStudent(students, "20230101", "张三", "计科2301");
    addStudent(students, "20230102", "李四", "计科2301");
    addStudent(students, "20230103", "王五", "计科2301");
    addStudent(students, "20230104", "赵六", "计科2302");
    addStudent(students, "20230105", "陈七", "计科2302");
    addStudent(students, "00000006", "林八", "计科2302");

    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];

    const double e01_1[SUBJECT_COUNT] = {118, 132, 126, 82, 88, 90, 85, 87, 91};
    addRecord(students, exams, "20230101", "E01", e01_1, kAllIncluded);
    makeBlank(sc, hs); makeFull(hs);
    addRecord(students, exams, "20230102", "E01", sc, hs);
    const double e01_3[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
    addRecord(students, exams, "20230103", "E01", e01_3, kAllIncluded);
    const double e01_4[SUBJECT_COUNT] = {100, 0, 110, 70, 80, 60, 75, 85, 90};
    bool hs4[SUBJECT_COUNT] = {true, false, true, true, true, true, true, true, true};
    addRecord(students, exams, "20230104", "E01", e01_4, hs4);
    makeBlank(sc, hs);
    addRecord(students, exams, "20230105", "E01", sc, hs);
    addRecord(students, exams, "00000006", "E01", e01_1, kAllIncluded);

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

    const double e03_1[SUBJECT_COUNT] = {80.50, 90, 85.25, 70, 80, 90, 80, 85, 90};
    const double e03_2[SUBJECT_COUNT] = {60, 60, 60, 60, 60, 60, 60, 60, 60};
    const double e03_3[SUBJECT_COUNT] = {100, 100, 100, 100, 100, 100, 100, 100, 100};
    addRecord(students, exams, "20230101", "E03", e03_1, kAllIncluded);
    addRecord(students, exams, "20230102", "E03", e03_2, kAllIncluded);
    addRecord(students, exams, "20230103", "E03", e03_3, kAllIncluded);
}

// 1. 单科扩展字段与两种入口一致性
void verifySubjectExt(const ExamList& exams, const StudentList& students) {
    ExamStats st;
    stats::calcExamStats(students, exams, "E01", st);
    SubjectRate arr[SUBJECT_COUNT];
    check(stats::calcSubjectStats(students, exams, "E01", arr, SUBJECT_COUNT) == 9,
          "E01 calcSubjectStats 返回 9");
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        const SubjectRate& a = arr[i];
        const SubjectRate& b = st.subjects[i];
        check(a.subject == b.subject && a.validCount == b.validCount &&
              near(a.averageScore, b.averageScore) && near(a.fullScore, b.fullScore) &&
              near(a.rate, b.rate) && near(a.passRate, b.passRate) &&
              near(a.maxScore, b.maxScore) && near(a.minScore, b.minScore) &&
              a.distribution[0] == b.distribution[0] &&
              a.distribution[1] == b.distribution[1] &&
              a.distribution[2] == b.distribution[2] &&
              a.distribution[3] == b.distribution[3] &&
              a.distribution[4] == b.distribution[4],
              "E01 两种入口第 " + std::to_string(i) + " 科一致");
    }

    // E01 数学：有效 4、均分 103.5、最高 150、最低 0、五档 1/0/0/2/1
    check(arr[SUB_MATH].validCount == 4, "E01 数学有效 4");
    checkNear(arr[SUB_MATH].averageScore, 103.5, "E01 数学平均 103.5");
    checkNear(arr[SUB_MATH].maxScore, 150.0, "E01 数学最高 150");
    checkNear(arr[SUB_MATH].minScore, 0.0, "E01 数学最低 0（完整零分计入）");
    checkNear(arr[SUB_MATH].rate, 0.69, "E01 数学得分率 0.69");
    checkNear(arr[SUB_MATH].passRate, 0.75, "E01 数学及格率 0.75");
    checkDist(arr[SUB_MATH].distribution, 1, 0, 0, 2, 1, "E01 数学五档 1/0/0/2/1");

    // E01 语文：有效 5、均分 97.2、最高 150、最低 0、五档 1/1/2/0/1
    check(arr[SUB_CHINESE].validCount == 5, "E01 语文有效 5");
    checkNear(arr[SUB_CHINESE].averageScore, 97.2, "E01 语文平均 97.2");
    checkNear(arr[SUB_CHINESE].maxScore, 150.0, "E01 语文最高 150");
    checkNear(arr[SUB_CHINESE].minScore, 0.0, "E01 语文最低 0");
    checkDist(arr[SUB_CHINESE].distribution, 1, 1, 2, 0, 1, "E01 语文五档 1/1/2/0/1");

    // E02 物理/化学不考：先重新按 E02 填充 arr，再断言两科元信息与新字段
    check(stats::calcSubjectStats(students, exams, "E02", arr, SUBJECT_COUNT) == 9,
          "E02 calcSubjectStats 返回 9");
    check(arr[SUB_PHYSICS].subject == SUB_PHYSICS &&
          arr[SUB_PHYSICS].validCount == 0 &&
          near(arr[SUB_PHYSICS].fullScore, 0.0) &&
          near(arr[SUB_PHYSICS].maxScore, 0.0) &&
          near(arr[SUB_PHYSICS].minScore, 0.0) &&
          arr[SUB_PHYSICS].distribution[0] == 0 &&
          arr[SUB_PHYSICS].distribution[1] == 0 &&
          arr[SUB_PHYSICS].distribution[2] == 0 &&
          arr[SUB_PHYSICS].distribution[3] == 0 &&
          arr[SUB_PHYSICS].distribution[4] == 0,
          "E02 物理不考：下标正确、新字段全 0 且占位");
    check(arr[SUB_CHEMISTRY].subject == SUB_CHEMISTRY &&
          arr[SUB_CHEMISTRY].validCount == 0 &&
          near(arr[SUB_CHEMISTRY].fullScore, 0.0) &&
          near(arr[SUB_CHEMISTRY].maxScore, 0.0) &&
          near(arr[SUB_CHEMISTRY].minScore, 0.0) &&
          arr[SUB_CHEMISTRY].distribution[0] == 0 &&
          arr[SUB_CHEMISTRY].distribution[1] == 0 &&
          arr[SUB_CHEMISTRY].distribution[2] == 0 &&
          arr[SUB_CHEMISTRY].distribution[3] == 0 &&
          arr[SUB_CHEMISTRY].distribution[4] == 0,
          "E02 化学不考：下标正确、新字段全 0 且占位");

    // 输出重用：先污染为有效考试，再无效考试、再空学生
    ExamStats reused;
    stats::calcExamStats(students, exams, "E01", reused);
    check(reused.subjects[SUB_MATH].maxScore == 150.0, "重用前数学最高 150");
    stats::calcExamStats(students, exams, "E99", reused);
    check(reused.validCount == 0 && reused.examId == "E99" &&
          near(reused.subjects[SUB_MATH].maxScore, 0.0) &&
          near(reused.subjects[SUB_MATH].minScore, 0.0) &&
          reused.subjects[SUB_MATH].distribution[0] == 0,
          "无效考试新字段完全清零");
    StudentList empty;
    stats::calcExamStats(empty, exams, "E01", reused);
    check(reused.subjects[SUB_MATH].validCount == 0 &&
          near(reused.subjects[SUB_MATH].fullScore, 150.0) &&
          near(reused.subjects[SUB_MATH].maxScore, 0.0) &&
          reused.subjects[SUB_MATH].distribution[4] == 0,
          "空学生保留满分且新字段清零");
}

// 2. 边界分界、两位小数、小数满分、唯一最低分（非 0）
void verifyBoundaries() {
    // 小数满分 100.50，按两位小数设置 0%、60%、70%、80%、90%、100% 与分界上下
    double full[SUBJECT_COUNT];
    bool inc[SUBJECT_COUNT];
    makeBlank(full, inc);
    makeFull(inc);
    for (int i = 0; i < SUBJECT_COUNT; ++i) full[i] = 100.0;
    full[0] = 100.50;
    ExamList custom;
    addExam(custom, "T1", "2026-01-01", full, inc);
    StudentList students;
    // 100.50 的 60%/70%/80%/90% 分界为 60.30/70.35/80.40/90.45，覆盖分界上下两位小数
    const double values[12] = {0.0, 0.50, 59.70, 60.30, 69.30, 70.35,
                               79.35, 80.40, 89.45, 90.45, 99.95, 100.50};
    for (int i = 0; i < 12; ++i) {
        const std::string id = "S" + std::to_string(i);
        addStudent(students, id, "学生" + std::to_string(i), "班A");
        double sc[SUBJECT_COUNT];
        bool hs[SUBJECT_COUNT];
        makeBlank(sc, hs);
        hs[0] = true;
        sc[0] = values[i];
        addRecord(students, custom, id, "T1", sc, hs);
    }
    SubjectRate sr[SUBJECT_COUNT];
    check(stats::calcSubjectStats(students, custom, "T1", sr, SUBJECT_COUNT) == 9,
          "小数满分返回 9 科");
    check(sr[0].validCount == 12, "小数满分有效 12 人");
    checkNear(sr[0].maxScore, 100.50, "小数满分最高 100.50");
    checkNear(sr[0].minScore, 0.0, "小数满分最低 0");
    checkDist(sr[0].distribution, 3, 2, 2, 2, 3, "小数满分五档 3/2/2/2/3");
    checkNear(sr[0].passRate, 0.75, "小数满分及格 9/12");
    for (int i = 1; i < SUBJECT_COUNT; ++i) {
        check(sr[i].validCount == 0 && near(sr[i].fullScore, full[i]) &&
              near(sr[i].maxScore, 0.0) && sr[i].distribution[0] == 0,
              "计入但无人有成绩保留满分且新字段 0");
    }

    // 唯一非零最低分：验证 max/min 不用固定 0 初始化
    StudentList one;
    addStudent(one, "S1", "甲", "班A");
    double sc[SUBJECT_COUNT];
    bool hs[SUBJECT_COUNT];
    makeBlank(sc, hs); makeFull(hs);
    sc[0] = 72.50;
    addRecord(one, custom, "S1", "T1", sc, hs);
    SubjectRate oneRate[SUBJECT_COUNT];
    stats::calcSubjectStats(one, custom, "T1", oneRate, SUBJECT_COUNT);
    check(oneRate[0].validCount == 1, "单人有效 1");
    checkNear(oneRate[0].maxScore, 72.50, "单人最高 72.50");
    checkNear(oneRate[0].minScore, 72.50, "单人最低 72.50（非固定 0）");
    checkDist(oneRate[0].distribution, 0, 0, 1, 0, 0, "单人五档 0/0/1/0/0");
}

// 3. 个人趋势与班级趋势
void verifyTrends(const ExamList& exams, const StudentList& students) {
    TrendPoint tp[8];
    // 考试顺序应为 E01A, E01B, E01, E02, E03（同日编号字典序）
    const int n = stats::calcStudentTrend(students, exams, "20230101", ALL_SUBJECTS, tp, 8);
    check(n == 5, "个人趋势返回 5 场");
    check(tp[0].examId == "E00A" && tp[1].examId == "E00B" && tp[2].examId == "E01" &&
          tp[3].examId == "E02" && tp[4].examId == "E03",
          "趋势按日期升序、同日按编号字典序");
    check(tp[0].rank == -1 && tp[1].rank == -1, "同日辅助场无记录标 rank=-1");
    checkNear(tp[2].averageScore, 899.0, "20230101 E01 总分 899");
    checkNear(tp[2].rate, 899.0 / 1050.0, "20230101 E01 得分率");
    check(tp[2].rank == 2, "20230101 E01 总分名次 2（1050 第一、899 并列第二）");
    checkNear(tp[3].averageScore, 752.0, "20230101 E02 总分 752");
    checkNear(tp[3].rate, 752.0 / 850.0, "20230101 E02 得分率按当场满分");
    check(tp[3].rank == 2, "20230101 E02 名次 2");
    checkNear(tp[4].averageScore, 750.75, "20230101 E03 总分 750.75");
    checkNear(tp[4].rate, 750.75 / 900.0, "20230101 E03 得分率");
    check(tp[4].rank == 2, "20230101 E03 名次 2（900 第一、750.75 第二）");

    // 完整零分是有效点，且同分跳号（1050、899、899、0 -> 1、2、2、4）
    const int n0 = stats::calcStudentTrend(students, exams, "20230102", ALL_SUBJECTS, tp, 8);
    check(n0 == 5, "20230102 趋势返回 5 场");
    check(tp[2].rank == 4 && near(tp[2].averageScore, 0.0), "20230102 E01 零分有效点第 4 名");
    check(tp[3].rank == 3 && near(tp[3].averageScore, 510.0), "20230102 E02 第 3 名");
    check(tp[4].rank == 3 && near(tp[4].averageScore, 540.0), "20230102 E03 第 3 名");

    // 个人单科趋势：有效点 rank=0，缺考 rank=-1
    const int nm = stats::calcStudentTrend(students, exams, "20230104", SUB_MATH, tp, 8);
    check(nm == 5, "20230104 数学趋势返回 5 场");
    check(tp[2].rank == -1, "20230104 E01 数学缺考 rank=-1");
    check(tp[3].rank == 0 && near(tp[3].averageScore, 110.0), "20230104 E02 数学有效 rank=0");
    check(tp[4].rank == -1, "20230104 E03 无记录 rank=-1");

    // 非法参数与容量
    check(stats::calcStudentTrend(students, exams, "不存在的学生", ALL_SUBJECTS, tp, 8) == 0,
          "无效学生返回 0");
    check(stats::calcStudentTrend(students, exams, "20230101", 9, tp, 8) == 0,
          "非法科目 9 返回 0");
    check(stats::calcStudentTrend(students, exams, "20230101", -2, tp, 8) == 0,
          "非法科目 -2 返回 0");
    check(stats::calcStudentTrend(students, exams, "20230101", ALL_SUBJECTS, nullptr, 8) == 0,
          "空输出返回 0");
    check(stats::calcStudentTrend(students, exams, "20230101", ALL_SUBJECTS, tp, 0) == 0,
          "非正容量返回 0");
    check(stats::calcStudentTrend(students, exams, "20230101", ALL_SUBJECTS, tp, 2) == 2,
          "容量 2 只填 2 个点");

    // 班级趋势
    TrendPoint ct[8];
    const int nc = stats::calcClassTrend(students, exams, "计科2301", ALL_SUBJECTS, ct, 8);
    check(nc == 5, "班级趋势返回 5 场");
    checkNear(ct[2].averageScore, (899.0 + 0.0 + 1050.0) / 3.0, "计科2301 E01 平均总分");
    checkNear(ct[2].rate, ((899.0 + 0.0 + 1050.0) / 3.0) / 1050.0, "计科2301 E01 得分率");
    check(ct[2].rank == 0, "班级有效点 rank=0");
    check(ct[0].rank == -1, "班级无记录场 rank=-1");
    const int nc2 = stats::calcClassTrend(students, exams, "计科2302", ALL_SUBJECTS, ct, 8);
    check(nc2 == 5, "计科2302 返回 5 场");
    check(ct[2].rank == 0 && near(ct[2].averageScore, 899.0), "计科2302 E01 仅 1 人完整");
    check(ct[3].rank == -1, "计科2302 E02 无完整总分标无数据");
    check(ct[4].rank == -1, "计科2302 E03 无记录标无数据");
    const int ncm = stats::calcClassTrend(students, exams, "计科2301", SUB_MATH, ct, 8);
    check(ncm == 5, "计科2301 数学趋势返回 5 场");
    checkNear(ct[2].averageScore, (132.0 + 0.0 + 150.0) / 3.0, "计科2301 E01 数学平均");
    checkNear(ct[2].rate, ((132.0 + 0.0 + 150.0) / 3.0) / 150.0, "计科2301 E01 数学得分率");
    check(stats::calcClassTrend(students, exams, "不存在的班", ALL_SUBJECTS, ct, 8) == 0,
          "班级不存在返回 0");
    check(stats::calcClassTrend(students, exams, "计科2301", 10, ct, 8) == 0,
          "班级趋势非法科目返回 0");
    check(stats::calcClassTrend(students, exams, "计科2301", ALL_SUBJECTS, ct, -1) == 0,
          "班级趋势非正容量返回 0");
}

// 4. 强弱科
void verifyWeakSubjects(const ExamList& exams, const StudentList& students) {
    SubjectRate weak[SUBJECT_COUNT];
    check(stats::findWeakSubjects(students, exams, "E01", 0.6, weak, SUBJECT_COUNT) == 0,
          "E01 阈值 0.6 无薄弱科");
    check(stats::findWeakSubjects(students, exams, "E01", 0.65, weak, SUBJECT_COUNT) == 1,
          "E01 阈值 0.65 仅语文 1 科");
    check(weak[0].subject == SUB_CHINESE, "薄弱科为语文");
    const int n = stats::findWeakSubjects(students, exams, "E01", 0.7, weak, SUBJECT_COUNT);
    check(n == 6, "E01 阈值 0.7 共 6 科薄弱");
    if (n == 6) {
        check(weak[0].subject == SUB_CHINESE && weak[1].subject == SUB_MATH &&
              weak[2].subject == SUB_ENGLISH && weak[3].subject == SUB_PHYSICS &&
              weak[4].subject == SUB_POLITICS && weak[5].subject == SUB_HISTORY,
              "薄弱科按九科顺序输出");
    }
    check(stats::findWeakSubjects(students, exams, "E01", 0.7, weak, 2) == 2,
          "薄弱科受 maxOut 限制");
    check(stats::findWeakSubjects(students, exams, "E01", -0.1, weak, 9) == 0,
          "负阈值返回 0");
    check(stats::findWeakSubjects(students, exams, "E01", 1.1, weak, 9) == 0,
          "超 1 阈值返回 0");
    check(stats::findWeakSubjects(students, exams, "E01",
                                  std::numeric_limits<double>::quiet_NaN(), weak, 9) == 0,
          "NaN 阈值返回 0");
    check(stats::findWeakSubjects(students, exams, "E99", 0.6, weak, 9) == 0,
          "考试不存在返回 0");
    check(stats::findWeakSubjects(students, exams, "E01", 0.7, nullptr, 9) == 0,
          "空输出返回 0");
}

// 5. 进退步榜（捕获 stdout 校验输出）
std::string captureProgress(const StudentList& students, const ExamList& exams,
                            const std::string& a, const std::string& b) {
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
    stats::rankProgress(students, exams, a, b);
    std::cout.rdbuf(old);
    return captured.str();
}

void verifyRankProgress(const ExamList& exams, const StudentList& students) {
    const std::string out = captureProgress(students, exams, "E01", "E02");
    check(out.find("20230102") != std::string::npos &&
          out.find("前进 1 人，后退 0 人，持平 2 人") != std::string::npos,
          "E01->E02 进退步汇总正确（前进 1、后退 0、持平 2）");
    check(out.find("20230101 张三 计科2301 2 2 0 持平") != std::string::npos,
          "20230101 同分并列第 2、持平");
    check(out.find("20230103 王五 计科2301 1 1 0 持平") != std::string::npos,
          "20230103 名次 1->1 持平");
    check(out.find("20230102 李四 计科2301 4 3 1 前进") != std::string::npos,
          "20230102 名次 4->3 前进 1（同分跳号）");
    check(out.find("00000006") == std::string::npos,
          "只参加一场的学生不进入进退步榜");
    check(captureProgress(students, exams, "E01", "E01").find("两场考试相同") != std::string::npos,
          "同一场提示正确");
    check(captureProgress(students, exams, "E01", "E99").find("考试不存在") != std::string::npos,
          "不存在考试提示正确");
}

// 6. 图表导出
std::string readFile(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in.good()) return "";
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

void verifyCharts(const std::string& outDir, const ExamList& exams,
                  const StudentList& students) {
    std::filesystem::create_directories(outDir);
    const std::string trendPath = outDir + "/trend.html";
    const std::string radarPath = outDir + "/radar.html";

    TrendPoint points[4];
    check(!chart::exportTrendHtml(trendPath, "空数组", points, 0), "趋势图 count=0 返回 false");
    check(!chart::exportTrendHtml(trendPath, "空指针", nullptr, 3), "趋势图空指针返回 false");
    for (int i = 0; i < 4; ++i) {
        points[i].examId = "E0" + std::to_string(i + 1);
        points[i].averageScore = 0.0;
        points[i].rate = 0.0;
        points[i].rank = -1;
    }
    check(!chart::exportTrendHtml(trendPath, "全无数据", points, 4),
          "趋势图全无数据返回 false");

    points[0].rank = 2; points[0].averageScore = 899.0; points[0].rate = 0.855;
    points[1].rank = -1;
    points[2].rank = 0; points[2].averageScore = 0.0; points[2].rate = 0.0;
    points[3].rank = 1; points[3].averageScore = 1050.0; points[3].rate = 1.0;
    check(chart::exportTrendHtml(trendPath, "A&B <趋势> \"测试\" '图'", points, 4),
          "趋势图成功导出（含特殊字符与断线）");
    const std::string trend = readFile(trendPath);
    check(trend.find("A&amp;B &lt;趋势&gt; &quot;测试&quot; &#39;图&#39;") != std::string::npos,
          "趋势图标题与外来文本完整转义");
    check(trend.find("缺考/无数据") != std::string::npos, "趋势图标注无数据点");
    check(trend.find("第2名") != std::string::npos && trend.find("无排名") != std::string::npos,
          "趋势图标注名次与无排名");
    int polylines = 0;
    std::size_t pos = 0;
    while ((pos = trend.find("<polyline", pos)) != std::string::npos) {
        ++polylines;
        pos += 9;
    }
    check(polylines == 1, "无数据点断开后仅连续有效点 2->3 画 1 条折线");
    check(!chart::exportTrendHtml(outDir + "/不存在目录/trend.html", "失败路径", points, 4),
          "趋势图不可写路径返回 false");
    check(chart::exportTrendHtml(trendPath, "覆盖已有文件", points, 4) &&
          readFile(trendPath).find("覆盖已有文件") != std::string::npos,
          "趋势图可安全覆盖已有有效文件");

    // 单点与全零有效点
    TrendPoint single[1] = {{"E01", 0.0, 0.0, 4}};
    check(chart::exportTrendHtml(trendPath, "单点零分", single, 1) &&
          readFile(trendPath).find("<circle") != std::string::npos,
          "单点有效零分可显示");

    SubjectRate rates[SUBJECT_COUNT];
    check(stats::calcSubjectStats(students, exams, "E01", rates, SUBJECT_COUNT) == 9,
          "雷达图前置单科统计成功");
    check(!chart::exportRadarHtml(radarPath, "空指针", "张三", nullptr, 9),
          "雷达图空指针返回 false");
    check(!chart::exportRadarHtml(radarPath, "空数组", "张三", rates, 0),
          "雷达图 count=0 返回 false");
    SubjectRate allEmpty[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        allEmpty[i] = rates[i];
        allEmpty[i].validCount = 0;
    }
    check(!chart::exportRadarHtml(radarPath, "全无数据", "张三", allEmpty, 9),
          "雷达图全无有效数据返回 false");
    SubjectRate badIndex[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) badIndex[i] = rates[i];
    badIndex[3].subject = static_cast<SubjectIndex>(99);
    check(!chart::exportRadarHtml(radarPath, "非法科目", "张三", badIndex, 9),
          "雷达图非法科目下标返回 false");

    check(chart::exportRadarHtml(radarPath, "雷达 <图>", "张&三 \"A\" 'B'", rates, 9),
          "雷达图成功导出（含特殊字符）");
    const std::string radar = readFile(radarPath);
    check(radar.find("张&amp;三 &quot;A&quot; &#39;B&#39;") != std::string::npos,
          "雷达图对象文本完整转义");
    check(radar.find("语文") != std::string::npos && radar.find("生物") != std::string::npos,
          "雷达图复用 SUBJECT_NAMES 九科标签");
    check(radar.find("缺考或不考") != std::string::npos, "雷达图含缺考图例");
    check(radar.find("（无数据）") == std::string::npos, "E01 九科均有成绩时无科目标注无数据");
    check(!chart::exportRadarHtml(outDir + "/不存在目录/radar.html", "失败路径", "张三", rates, 9),
          "雷达图不可写路径返回 false");

    // 稀疏缺科与有效零分并存
    SubjectRate sparse[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        sparse[i] = rates[i];
        sparse[i].validCount = (i == 0 || i == 1) ? 1 : 0;
        sparse[i].rate = (i == 0) ? 0.0 : 0.8;
        sparse[i].distribution[0] = (i == 0) ? 1 : 0;
    }
    check(chart::exportRadarHtml(radarPath, "稀疏缺科", "李四", sparse, 9),
          "雷达图稀疏缺科导出成功");
    const std::string sparseHtml = readFile(radarPath);
    check(sparseHtml.find("语文（无数据）") == std::string::npos &&
          sparseHtml.find("数学（无数据）") == std::string::npos &&
          sparseHtml.find("物理（无数据）") != std::string::npos,
          "雷达图仅对无有效成绩科目标注无数据");
    check(sparseHtml.find("0.0%") != std::string::npos,
          "有效零分显示为 0.0% 而非无数据");
}

// 12. 个人与班级九科结果、双组雷达重载（docs/M3-公共接口与口径.md 第 3、5 节）
void verifyStudentClassAndDualRadar(const ExamList& exams,
                                    const StudentList& students,
                                    const std::string& outDir) {
    SubjectRate indiv[SUBJECT_COUNT];
    SubjectRate clazz[SUBJECT_COUNT];
    SubjectRate all[SUBJECT_COUNT];

    check(stats::calcStudentSubjectRates(students, exams, "20230101", "E01", indiv,
                                         SUBJECT_COUNT) == 9,
          "个人 E01 返回 9 科");
    check(stats::calcClassSubjectRates(students, exams, "计科2301", "E01", clazz,
                                       SUBJECT_COUNT) == 9,
          "班级 E01 返回 9 科");
    check(stats::calcSubjectStats(students, exams, "E01", all, SUBJECT_COUNT) == 9,
          "全体 E01 返回 9 科");
    check(all[SUB_CHINESE].validCount == 5 && clazz[SUB_CHINESE].validCount == 3 &&
          indiv[SUB_CHINESE].validCount == 1,
          "全体 5 / 班级 3 / 个人 1 语文有效人数严格隔离");

    // 个人 20230101：每科 validCount=1，平均=最高=最低=本人分，五档恰有 1 人
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        check(indiv[i].subject == static_cast<SubjectIndex>(i) &&
              indiv[i].validCount == 1 &&
              near(indiv[i].averageScore, indiv[i].maxScore) &&
              near(indiv[i].averageScore, indiv[i].minScore) &&
              near(indiv[i].rate, indiv[i].averageScore / indiv[i].fullScore) &&
              near(indiv[i].passRate, 1.0) &&
              indiv[i].distribution[0] + indiv[i].distribution[1] +
                  indiv[i].distribution[2] + indiv[i].distribution[3] +
                  indiv[i].distribution[4] == 1,
              "个人 20230101 第 " + std::to_string(i) + " 科单人与五档一致");
    }
    checkNear(indiv[SUB_CHINESE].averageScore, 118.0, "个人语文 118");
    checkNear(indiv[SUB_CHINESE].rate, 118.0 / 150.0, "个人语文得分率 118/150");
    checkDist(indiv[SUB_CHINESE].distribution, 0, 0, 1, 0, 0, "个人语文 78.67% 落第三档");
    checkDist(indiv[SUB_MATH].distribution, 0, 0, 0, 1, 0, "个人数学 88% 落第四档");
    checkDist(indiv[SUB_POLITICS].distribution, 0, 0, 0, 0, 1, "个人政治 90% 落第五档");

    // 个人 20230104：数学缺考，仍输出科目元信息与满分，人数为 0
    SubjectRate partial[SUBJECT_COUNT];
    check(stats::calcStudentSubjectRates(students, exams, "20230104", "E01", partial,
                                         SUBJECT_COUNT) == 9,
          "个人 20230104 返回 9 科");
    check(partial[SUB_MATH].validCount == 0 && near(partial[SUB_MATH].fullScore, 150.0) &&
          near(partial[SUB_MATH].maxScore, 0.0) &&
          near(partial[SUB_MATH].minScore, 0.0) &&
          partial[SUB_MATH].distribution[0] == 0 &&
          partial[SUB_MATH].distribution[4] == 0,
          "个人缺考数学保留满分且新字段为 0");
    check(partial[SUB_CHINESE].validCount == 1 &&
          near(partial[SUB_CHINESE].maxScore, 100.0) &&
          near(partial[SUB_CHINESE].minScore, 100.0) &&
          partial[SUB_CHINESE].distribution[0] == 0 &&
          partial[SUB_CHINESE].distribution[1] == 1 &&
          partial[SUB_CHINESE].distribution[2] == 0 &&
          partial[SUB_CHINESE].distribution[3] == 0 &&
          partial[SUB_CHINESE].distribution[4] == 0,
          "个人语文 100/150 落第二档且最高最低为 100");

    // 个人 20230105 全缺考：九科人数与新数值均清零，计入满分保留
    check(stats::calcStudentSubjectRates(students, exams, "20230105", "E01", partial,
                                         SUBJECT_COUNT) == 9,
          "全缺考个人仍返回 9 科");
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        check(partial[i].validCount == 0 &&
              near(partial[i].fullScore, indiv[i].fullScore) &&
              near(partial[i].maxScore, 0.0) &&
              near(partial[i].minScore, 0.0) &&
              partial[i].distribution[0] == 0 &&
              partial[i].distribution[4] == 0,
              "全缺考个人第 " + std::to_string(i) + " 科清零且保留满分");
    }

    // 班级计科2301：语文 118/0/150，数学 132/0/150
    checkNear(clazz[SUB_CHINESE].averageScore, 268.0 / 3.0, "计科2301 语文平均 268/3");
    checkNear(clazz[SUB_CHINESE].rate, 268.0 / 450.0, "计科2301 语文得分率");
    checkNear(clazz[SUB_CHINESE].passRate, 2.0 / 3.0, "计科2301 语文及格率 2/3");
    checkNear(clazz[SUB_CHINESE].maxScore, 150.0, "计科2301 语文最高 150");
    checkNear(clazz[SUB_CHINESE].minScore, 0.0, "计科2301 语文最低 0（有效零分）");
    checkDist(clazz[SUB_CHINESE].distribution, 1, 0, 1, 0, 1, "计科2301 语文五档 1/0/1/0/1");
    checkNear(clazz[SUB_MATH].averageScore, 94.0, "计科2301 数学平均 94");
    checkDist(clazz[SUB_MATH].distribution, 1, 0, 0, 1, 1, "计科2301 数学五档 1/0/0/1/1");

    // 班级计科2302：语文 100/118，数学仅林八 132（赵六缺考、陈七全缺考）
    SubjectRate class2[SUBJECT_COUNT];
    check(stats::calcClassSubjectRates(students, exams, "计科2302", "E01", class2,
                                       SUBJECT_COUNT) == 9,
          "计科2302 返回 9 科");
    check(class2[SUB_CHINESE].validCount == 2 &&
          near(class2[SUB_CHINESE].averageScore, 109.0) &&
          near(class2[SUB_CHINESE].maxScore, 118.0) &&
          near(class2[SUB_CHINESE].minScore, 100.0) &&
          near(class2[SUB_CHINESE].passRate, 1.0),
          "计科2302 语文 2 人 109 分全员及格");
    checkDist(class2[SUB_CHINESE].distribution, 0, 1, 1, 0, 0, "计科2302 语文五档 0/1/1/0/0");
    check(class2[SUB_MATH].validCount == 1 && near(class2[SUB_MATH].averageScore, 132.0) &&
          near(class2[SUB_MATH].maxScore, 132.0) &&
          near(class2[SUB_MATH].minScore, 132.0),
          "计科2302 数学仅林八 132 有效");
    checkDist(class2[SUB_MATH].distribution, 0, 0, 0, 1, 0, "计科2302 数学五档 0/0/0/1/0");

    // 参数边界与容量
    check(!stats::calcStudentSubjectRates(students, exams, "不存在", "E01", indiv, 9) &&
          !stats::calcStudentSubjectRates(students, exams, "20230101", "不存在", indiv, 9) &&
          !stats::calcStudentSubjectRates(students, exams, "20230101", "E01", nullptr, 9) &&
          !stats::calcStudentSubjectRates(students, exams, "20230101", "E01", indiv, 0),
          "个人结果无效对象/考试/空数组/非正容量返回 0");
    check(!stats::calcClassSubjectRates(students, exams, "不存在班", "E01", clazz, 9) &&
          !stats::calcClassSubjectRates(students, exams, "", "E01", clazz, 9) &&
          !stats::calcClassSubjectRates(students, exams, "计科2301", "不存在", clazz, 9) &&
          !stats::calcClassSubjectRates(students, exams, "计科2301", "E01", nullptr, 9) &&
          !stats::calcClassSubjectRates(students, exams, "计科2301", "E01", clazz, -1),
          "班级结果无效班级/考试/空数组/非正容量返回 0");
    SubjectRate capped[4];
    check(stats::calcStudentSubjectRates(students, exams, "20230101", "E01", capped, 4) == 4 &&
          capped[0].subject == SUB_CHINESE && capped[3].subject == SUB_PHYSICS,
          "个人结果容量 4 返回 4 且科目下标连续");
    check(stats::calcClassSubjectRates(students, exams, "计科2301", "E01", capped, 4) == 4 &&
          capped[0].subject == SUB_CHINESE && capped[3].subject == SUB_PHYSICS,
          "班级结果容量 4 返回 4 且科目下标连续");

    // 双组雷达：非法参数与成功导出
    const std::string dualPath = outDir + "/dual-radar.html";
    SubjectRate allEmpty[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        allEmpty[i] = indiv[i];
        allEmpty[i].validCount = 0;
    }
    SubjectRate badIndex[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) badIndex[i] = indiv[i];
    badIndex[2].subject = static_cast<SubjectIndex>(99);
    SubjectRate dupIndex[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) dupIndex[i] = indiv[i];
    dupIndex[2].subject = SUB_CHINESE;

    check(!chart::exportRadarHtml(dualPath, "双组空指针", "张三", nullptr, "计科2301",
                                  clazz, 9) &&
          !chart::exportRadarHtml(dualPath, "双组空指针", "张三", indiv, "计科2301",
                                  nullptr, 9) &&
          !chart::exportRadarHtml(dualPath, "双组空数组", "张三", indiv, "计科2301",
                                  clazz, 0) &&
          !chart::exportRadarHtml(dualPath, "双组全无数据", "张三", allEmpty, "计科2301",
                                  allEmpty, 9) &&
          !chart::exportRadarHtml(dualPath, "双组非法科目", "张三", badIndex, "计科2301",
                                  clazz, 9) &&
          !chart::exportRadarHtml(dualPath, "双组重复科目", "张三", dupIndex, "计科2301",
                                  clazz, 9),
          "双组雷达空/全无数据/非法与重复科目均返回 false");
    check(!chart::exportRadarHtml(outDir + "/不存在目录/dual.html", "失败路径", "张三",
                                  indiv, "计科2301", clazz, 9),
          "双组雷达不可写路径返回 false");

    check(chart::exportRadarHtml(dualPath, "双组 <对比>", "张&三 \"A\" 'B'", indiv,
                                 "计科<2301> &一班", clazz, 9),
          "双组雷达成功导出（含特殊字符）");
    const std::string dual = readFile(dualPath);
    check(dual.find("张&amp;三 &quot;A&quot; &#39;B&#39;") != std::string::npos &&
          dual.find("计科&lt;2301&gt; &amp;一班") != std::string::npos &&
          dual.find("双组 &lt;对比&gt;") != std::string::npos,
          "双组雷达标题/姓名/班级完整转义");
    check(dual.find("个人：") != std::string::npos &&
          dual.find("班级：") != std::string::npos &&
          dual.find("<polygon") != std::string::npos &&
          dual.find("语文") != std::string::npos &&
          dual.find("生物") != std::string::npos,
          "双组雷达含两系列图例、双多边形与九科标签");
    SubjectRate zeroIndiv[SUBJECT_COUNT];
    check(stats::calcStudentSubjectRates(students, exams, "20230102", "E01", zeroIndiv,
                                         SUBJECT_COUNT) == 9,
          "全零分个人 E01 返回 9 科");
    const std::string zeroPath = outDir + "/dual-zero.html";
    check(chart::exportRadarHtml(zeroPath, "双组有效零分", "李四", zeroIndiv, "计科2301",
                                 clazz, 9) &&
          readFile(zeroPath).find("0.0%") != std::string::npos &&
          readFile(zeroPath).find("（无数据）") == std::string::npos,
          "双组雷达有效零分显示 0.0% 而非无数据");
    check(chart::exportRadarHtml(dualPath, "双组覆盖已有文件", "张三", partial, "计科2302",
                                 class2, 9) &&
          readFile(dualPath).find("双组覆盖已有文件") != std::string::npos,
          "双组雷达可安全覆盖已有有效文件");
    const std::string dualSparse = readFile(dualPath);
    check(dualSparse.find("（无数据）") == std::string::npos &&
          dualSparse.find("stroke=\"#2b7fff\" stroke-width=\"2\"") != std::string::npos,
          "双组雷达仅对无有效成绩系列画空心点，九轴不误标");
}

// 13. 图表文件保护、中文路径导出与非法输入契约
bool fileExistsUtf8(const std::string& utf8) {
#ifdef _WIN32
    const int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                                        static_cast<int>(utf8.size()), nullptr, 0);
    if (len <= 0) return false;
    std::wstring wide(static_cast<std::size_t>(len), L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(),
                            static_cast<int>(utf8.size()), &wide[0], len) <= 0) {
        return false;
    }
    return GetFileAttributesW(wide.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    return std::filesystem::exists(utf8);
#endif
}

void writeTextFile(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str(), std::ios::binary);
    out << content;
}

void verifyChartProtectionAndBoundaries(const std::string& outDir) {
    const std::string protDir = outDir + "/protect";
    std::filesystem::create_directories(protDir);
    const std::string target = protDir + "/test.html";
    const std::string tmp = protDir + "/test.html.tmp";
    const std::string bak = protDir + "/test.html.bak";
    writeTextFile(target, "ORIGINAL_TARGET");
    writeTextFile(tmp, "UNRELATED_TMP");
    writeTextFile(bak, "UNRELATED_BAK");

    TrendPoint points[2];
    points[0].examId = "E01";
    points[0].averageScore = 800.0;
    points[0].rate = 0.8;
    points[0].rank = 1;
    points[1].examId = "E02";
    points[1].averageScore = 850.0;
    points[1].rate = 0.85;
    points[1].rank = 1;

    check(chart::exportTrendHtml(target, "文件保护", points, 2),
          "趋势图导出可覆盖已有目标文件");
    check(readFile(target).find("文件保护") != std::string::npos,
          "目标文件内容已更新");
    check(readFile(tmp) == "UNRELATED_TMP", "相邻 .tmp 占位文件内容未变");
    check(readFile(bak) == "UNRELATED_BAK", "相邻 .bak 占位文件内容未变");
    int leftover = 0;
    for (const auto& entry : std::filesystem::directory_iterator(protDir)) {
        if (entry.path().filename().string().find(".dchart-") != std::string::npos) {
            ++leftover;
        }
    }
    check(leftover == 0, "成功导出后无本轮独占临时/备份残留");

    // 有效趋势点 rate 为 NaN：必须返回 false 且不破坏已有文件
    const std::string targetBefore = readFile(target);
    points[1].rate = std::numeric_limits<double>::quiet_NaN();
    check(!chart::exportTrendHtml(target, "非法得分率", points, 2),
          "趋势图有效点 rate 为 NaN 返回 false");
    check(readFile(target) == targetBefore, "趋势图非法数值失败后旧文件不变");
    points[1].rate = 0.85;

    SubjectRate rates[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        rates[i] = SubjectRate{};
        rates[i].subject = static_cast<SubjectIndex>(i);
        rates[i].fullScore = 100.0;
        rates[i].validCount = 1;
        rates[i].averageScore = 80.0;
        rates[i].rate = 0.8;
        rates[i].maxScore = 80.0;
        rates[i].minScore = 80.0;
    }
    const std::string radarPath = protDir + "/radar.html";
    check(chart::exportRadarHtml(radarPath, "单组基线", "张三", rates, 9),
          "单组雷达基线导出成功");
    const std::string radarBefore = readFile(radarPath);

    SubjectRate dup[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) dup[i] = rates[i];
    dup[4].subject = SUB_PHYSICS;
    check(!chart::exportRadarHtml(radarPath, "重复科目", "张三", dup, 9),
          "单组雷达重复科目返回 false");
    check(readFile(radarPath) == radarBefore, "单组雷达重复科目失败后旧文件不变");

    SubjectRate badNum[SUBJECT_COUNT];
    for (int i = 0; i < SUBJECT_COUNT; ++i) badNum[i] = rates[i];
    badNum[2].rate = std::numeric_limits<double>::quiet_NaN();
    check(!chart::exportRadarHtml(radarPath, "非法数值", "张三", badNum, 9),
          "单组雷达非法数值返回 false");
    check(readFile(radarPath) == radarBefore, "单组雷达非法数值失败后旧文件不变");

    // UTF-8 中文路径与含空格路径
    const std::string cnPath = protDir + "/中文.html";
    check(chart::exportTrendHtml(cnPath, "中文路径", points, 2),
          "中文路径趋势图导出成功");
    check(fileExistsUtf8(cnPath), "中文文件名按预期名称落盘");
    check(chart::exportTrendHtml(cnPath, "中文覆盖", points, 2),
          "中文路径已存在文件可安全覆盖");
    check(fileExistsUtf8(cnPath), "中文路径覆盖后按预期名称存在");
    const std::string spaceDir = protDir + "/dir with space";
    std::filesystem::create_directories(spaceDir);
    const std::string spacePath = spaceDir + "/图表 测试.html";
    check(chart::exportRadarHtml(spacePath, "空格与中文", "张三", rates, 9),
          "含空格与中文路径导出成功");
    check(fileExistsUtf8(spacePath), "含空格与中文路径按预期名称落盘");
    check(!chart::exportRadarHtml(protDir + "/不存在目录/radar.html", "失败路径",
                                  "张三", rates, 9),
          "不可写路径返回 false");
    check(readFile(radarPath) == radarBefore, "导出失败不影响已有有效文件");
}

} // namespace

int main(int argc, char** argv) {
    const std::string outDir = (argc > 1) ? argv[1] : "build/d-m3-tests/out";
    ExamList exams;
    StudentList students;
    buildData(exams, students);
    check(exams.size() == 5, "真实考试数 5（含同日两场）");
    check(students.size() == 6, "真实学生数 6");

    verifySubjectExt(exams, students);
    verifyBoundaries();
    verifyTrends(exams, students);
    verifyWeakSubjects(exams, students);
    verifyRankProgress(exams, students);
    verifyCharts(outDir, exams, students);
    verifyStudentClassAndDualRadar(exams, students, outDir);
    verifyChartProtectionAndBoundaries(outDir);

    std::cout << "D M3 checks " << checks << ", failures " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
