// C 模块 M2 真实 C++ 业务验证程序。
// 使用真实 ExamList / StudentList / ScoreList 与真实 src/service_query.cpp，
// 只依赖 include/list.h 与 include/service_query.h，不依赖 B 的文件加载器。
//
// 数据来源：data/exams.txt、data/students.txt、data/scores.txt（E01/E02/E03 原样录入），
// 以及 A《给 C 的 M2 修复与补齐任务说明》第六节“必须补交的测试和文档”表格中的全部类别：
// 学生 / 考试 / 新增成绩 / 修改成绩 / 查询 / 排序排名 / 空链单结点 / 小数同分。
// 菜单与集成分工见 tests/c-menu.cpp、tests/c-integration.cpp。
//
// 编译运行见 tools/test-c-m2.ps1；期望汇总与手算对照见 docs/C-M2测试执行记录.md。

#include <cmath>
#include <iostream>
#include <string>
#include "c-fixture.h"  // 真实链表夹具与输出捕获工具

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

    void checkNear(double actual, double expected, const std::string& label)
    {
        check(near(actual, expected), label);
    }

    // 某学生某场成绩记录的完整快照，用于“失败不修改”对比。
    struct ScoreSnapshot
    {
        bool present = false;
        double score[SUBJECT_COUNT] = {0.0};
        bool hasScore[SUBJECT_COUNT] = {false};
        double total = 0.0;
    };

    ScoreSnapshot snapshot(const StudentList& students, const std::string& studentId,
        const std::string& examId)
    {
        ScoreSnapshot result;
        const StudentNode* student = students.find(studentId);
        if (student == nullptr)
        {
            return result;
        }
        const ScoreNode* node = student->scores.find(examId);
        if (node == nullptr)
        {
            return result;
        }
        result.present = true;
        result.total = node->total;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            result.score[i] = node->score[i];
            result.hasScore[i] = node->hasScore[i];
        }
        return result;
    }

    bool sameSnapshot(const ScoreSnapshot& a, const ScoreSnapshot& b)
    {
        if (a.present != b.present)
        {
            return false;
        }
        if (!near(a.total, b.total))
        {
            return false;
        }
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            if (a.hasScore[i] != b.hasScore[i])
            {
                return false;
            }
            if (!near(a.score[i], b.score[i]))
            {
                return false;
            }
        }
        return true;
    }

    // ============================================================
    // 1. 学生维护
    // ============================================================
    void verifyStudentMaintenance()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);
        check(students.size() == 6, "学生：真实数据 6 人");
        check(exams.size() == 3, "学生：真实数据 3 场考试");

        // 正常新增
        check(query::addStudent(students, "20230107", "周九", "计科2301") == Result::Ok,
            "学生：正常新增返回 Ok");
        check(students.size() == 7, "学生：新增后数量 7");
        const StudentNode* added = students.find("20230107");
        check(added != nullptr && added->name == "周九" && added->className == "计科2301",
            "学生：新增字段写入正确");

        // 重复学号
        check(query::addStudent(students, "20230107", "重名", "计科2302") == Result::DupId,
            "学生：重复学号返回 DupId");
        check(students.size() == 7, "学生：重复学号不改变数量");
        check(students.find("20230107")->name == "周九", "学生：重复学号不覆盖原记录");

        // 非法学号（1~20 位纯数字，前导零保留）
        check(query::addStudent(students, "", "空学号", "计科2301") == Result::Invalid,
            "学生：空学号返回 Invalid");
        check(query::addStudent(students, "2023010a", "含字母", "计科2301") == Result::Invalid,
            "学生：含字母学号返回 Invalid");
        check(query::addStudent(students, "2023 0101", "含空格", "计科2301") == Result::Invalid,
            "学生：含空格学号返回 Invalid");
        check(query::addStudent(students, "123456789012345678901", "超长", "计科2301") == Result::Invalid,
            "学生：21 位学号返回 Invalid");
        check(query::addStudent(students, "7", "一位学号", "计科2301") == Result::Ok,
            "学生：1 位学号合法");
        check(query::addStudent(students, "12345678901234567890", "二十位", "计科2301") == Result::Ok,
            "学生：20 位学号合法");
        check(query::addStudent(students, "00000007", "前导零", "计科2302") == Result::Ok,
            "学生：前导零学号合法");
        check(students.find("00000007") != nullptr, "学生：前导零学号原样保留");
        check(students.size() == 10, "学生：合法新增后数量 10");

        // 非法文本
        check(query::addStudent(students, "20230108", "", "计科2301") == Result::Invalid,
            "学生：空姓名返回 Invalid");
        check(query::addStudent(students, "20230108", "带|分隔", "计科2301") == Result::Invalid,
            "学生：姓名含分隔符返回 Invalid");
        check(query::addStudent(students, "20230108", "张\n三", "计科2301") == Result::Invalid,
            "学生：姓名含控制字符返回 Invalid");
        check(query::addStudent(students, "20230108", " 张三", "计科2301") == Result::Invalid,
            "学生：姓名首空格返回 Invalid");
        check(query::addStudent(students, "20230108", "张三", " ") == Result::Invalid,
            "学生：班级为空格返回 Invalid");
        check(students.find("20230108") == nullptr, "学生：非法文本不产生记录");
        check(students.size() == 10, "学生：非法文本不改变数量");

        // 修改
        check(query::updateStudent(students, "20230107", "周九改", "计科2302") == Result::Ok,
            "学生：修改返回 Ok");
        check(students.find("20230107")->name == "周九改" &&
            students.find("20230107")->className == "计科2302",
            "学生：修改字段生效");
        check(query::updateStudent(students, "99999999", "无此人", "计科2301") == Result::NotFound,
            "学生：修改不存在学号返回 NotFound");
        check(query::updateStudent(students, "20230107", "", "计科2302") == Result::Invalid,
            "学生：修改为空姓名返回 Invalid");
        check(students.find("20230107")->name == "周九改", "学生：非法修改不改变原姓名");
        check(students.find("20230107")->className == "计科2302", "学生：非法修改不改变原班级");

        // 删除
        check(query::removeStudent(students, "20230107") == Result::Ok, "学生：删除返回 Ok");
        check(students.find("20230107") == nullptr, "学生：删除后查不到");
        check(query::removeStudent(students, "20230107") == Result::NotFound,
            "学生：重复删除返回 NotFound");
        check(students.size() == 9, "学生：删除后数量 9");

        // 删除带成绩学生：该生 3 条成绩随结点一起释放，其他学生成绩不受影响
        check(students.find("20230101")->scores.size() == 3, "学生：20230101 原有 3 条成绩");
        check(query::removeStudent(students, "20230101") == Result::Ok,
            "学生：删除带成绩学生返回 Ok");
        check(students.find("20230101") == nullptr, "学生：带成绩学生删除后查不到");
        check(students.size() == 8, "学生：删除带成绩学生后数量 8");
        check(students.find("20230102")->scores.size() == 3, "学生：他人成绩子链完整");
        check(students.find("20230102")->scores.find("E01")->total == 0.0,
            "学生：他人成绩总分不受影响");
        const std::string missing = capture([&]
        {
            query::queryByStudentId(students, exams, "20230101");
        });
        check(has(missing, "未找到"), "学生：删除后再按学号查询提示未找到");
    }

    // ============================================================
    // 2. 考试维护（含“无成绩考试”专用数据场景）
    // ============================================================
    void verifyExamMaintenance()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // 正常新增：E04 没有任何成绩记录（原 data 里 E03 已有成绩，不能用它测“无成绩考试”）
        check(query::addExam(exams, "E04", "无成绩考试", "2026-05-10", kFullE03, kAllIncluded) ==
            Result::Ok,
            "考试：新增无成绩考试 E04 返回 Ok");
        check(exams.size() == 4 && exams.find("E04") != nullptr, "考试：E04 已加入且可查到");
        check(query::addExam(exams, "E04", "重复", "2026-05-10", kFullE03, kAllIncluded) ==
            Result::DupId,
            "考试：重复编号返回 DupId");
        check(exams.size() == 4, "考试：重复编号不改变数量");

        // 编号规则（旧预期纠正：01 这类纯数字编号合法）
        check(query::addExam(exams, "01", "数字编号", "2026-05-11", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：旧预期纠正，01 编号合法");
        check(query::addExam(exams, "e_1", "小写下划线", "2026-05-12", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：小写字母与下划线编号合法");
        check(query::addExam(exams, "12345678901234567890", "二十位编号", "2026-05-13",
            kFull100, kAllIncluded) == Result::Ok,
            "考试：20 位编号合法");
        check(query::addExam(exams, "", "空编号", "2026-05-14", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：空编号返回 Invalid");
        check(query::addExam(exams, "E-01", "含减号", "2026-05-14", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：含减号编号返回 Invalid");
        check(query::addExam(exams, "123456789012345678901", "超长编号", "2026-05-14",
            kFull100, kAllIncluded) == Result::Invalid,
            "考试：21 位编号返回 Invalid");
        check(query::addExam(exams, "E 01", "含空格", "2026-05-14", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：含空格编号返回 Invalid");

        // 日期：真实公历、大小月、闰年
        check(query::addExam(exams, "D01", "闰年二月", "2024-02-29", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：闰年 2024-02-29 合法");
        check(query::addExam(exams, "D02", "非闰年二月", "2025-02-29", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：非闰年 2025-02-29 非法");
        check(query::addExam(exams, "D03", "整百闰年", "2000-02-29", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：整百闰年 2000-02-29 合法");
        check(query::addExam(exams, "D04", "整百非闰年", "1900-02-29", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：1900-02-29 非法");
        check(query::addExam(exams, "D05", "小月三十一", "2026-04-31", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：4 月 31 日非法");
        check(query::addExam(exams, "D06", "大月三十一", "2026-07-31", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：7 月 31 日合法");
        check(query::addExam(exams, "D07", "非补零", "2026-4-20", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：非 YYYY-MM-DD 格式非法");
        check(query::addExam(exams, "D08", "无分隔", "20260420", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：无分隔符日期非法");
        check(query::addExam(exams, "D09", "十三月", "2026-13-01", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：13 月非法");
        check(query::addExam(exams, "D10", "零日", "2026-05-00", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：0 日非法");

        // 名称
        check(query::addExam(exams, "N01", "", "2026-05-01", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：空名称返回 Invalid");
        check(query::addExam(exams, "N02", "含|名称", "2026-05-01", kFull100, kAllIncluded) ==
            Result::Invalid,
            "考试：名称含分隔符返回 Invalid");

        // 九科配置：至少一科计入；计入满分 (0,1000] 且最多两位小数；不考科目满分为 0
        double zeroFull[SUBJECT_COUNT];
        fill(zeroFull, 0.0);
        bool incNone[SUBJECT_COUNT];
        fillBool(incNone, false);
        check(query::addExam(exams, "C01", "计入零满分", "2026-05-01", zeroFull, kAllIncluded) ==
            Result::Invalid,
            "考试：计入科目零满分非法");
        check(query::addExam(exams, "C02", "九科全不考", "2026-05-01", zeroFull, incNone) ==
            Result::Invalid,
            "考试：九科全不考非法");

        double fullThousand[SUBJECT_COUNT];
        fill(fullThousand, 1000.0);
        check(query::addExam(exams, "C03", "满分一千", "2026-05-01", fullThousand, kAllIncluded) ==
            Result::Ok,
            "考试：计入满分 1000 合法");

        double fullOver[SUBJECT_COUNT];
        fill(fullOver, 1000.01);
        check(query::addExam(exams, "C04", "满分超界", "2026-05-01", fullOver, kAllIncluded) ==
            Result::Invalid,
            "考试：计入满分 1000.01 非法");

        double fullThree[SUBJECT_COUNT];
        fill(fullThree, 100.0);
        fullThree[SUB_CHINESE] = 100.125;
        check(query::addExam(exams, "C05", "满分三位小数", "2026-05-01", fullThree, kAllIncluded) ==
            Result::Invalid,
            "考试：计入满分超过两位小数非法");

        double fullNeg[SUBJECT_COUNT];
        fill(fullNeg, 100.0);
        fullNeg[SUB_MATH] = -1.0;
        check(query::addExam(exams, "C06", "负满分", "2026-05-01", fullNeg, kAllIncluded) ==
            Result::Invalid,
            "考试：负满分非法");

        double fullMixed[SUBJECT_COUNT];
        fill(fullMixed, 100.0);
        fullMixed[SUB_PHYSICS] = 50.0;
        bool incNoPhysics[SUBJECT_COUNT];
        fillBool(incNoPhysics, true);
        incNoPhysics[SUB_PHYSICS] = false;
        check(query::addExam(exams, "C07", "不考但有满分", "2026-05-01", fullMixed,
            incNoPhysics) == Result::Invalid,
            "考试：不考科目满分非 0 非法");

        double fullPhysicsOff[SUBJECT_COUNT];
        fill(fullPhysicsOff, 100.0);
        fullPhysicsOff[SUB_PHYSICS] = 0.0;
        check(query::addExam(exams, "C08", "不考科目零满分", "2026-05-01", fullPhysicsOff,
            incNoPhysics) == Result::Ok,
            "考试：不考科目满分为 0 合法");

        // 删除：不存在 / 有成绩（含全缺考记录）/ 无成绩
        check(query::removeExam(exams, students, "E99") == Result::NotFound,
            "考试：删除不存在考试返回 NotFound");
        check(query::removeExam(exams, students, "E01") == Result::Invalid,
            "考试：已有成绩的 E01 拒绝删除");
        check(exams.find("E01") != nullptr, "考试：拒绝删除后 E01 仍在");
        check(query::removeExam(exams, students, "E02") == Result::Invalid,
            "考试：E02 有成绩记录也拒绝删除");

        // 只有“全缺考”记录也必须拒绝删除
        check(query::addExam(exams, "E05", "全缺考考试", "2026-06-01", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：新增 E05 供全缺考场景使用");
        double sc[SUBJECT_COUNT];
        bool hs[SUBJECT_COUNT];
        fill(sc, 0.0);
        fillBool(hs, false);
        check(query::addScore(students, exams, "20230105", "E05", sc, hs) == Result::Ok,
            "考试：写入 E05 全缺考记录");
        check(query::removeExam(exams, students, "E05") == Result::Invalid,
            "考试：仅有全缺考记录的 E05 也拒绝删除");
        check(exams.find("E05") != nullptr, "考试：拒绝删除后 E05 仍在");

        // 无成绩考试可以删除
        check(query::removeExam(exams, students, "E04") == Result::Ok,
            "考试：无成绩考试 E04 删除返回 Ok");
        check(exams.find("E04") == nullptr, "考试：E04 删除后查不到");

        // 修改：不存在
        check(query::updateExam(exams, students, "E99", "新名", "2026-06-01", kFull100,
            kAllIncluded) == Result::NotFound,
            "考试：修改不存在考试返回 NotFound");

        // 修改：非法内容保持原考试
        const std::string e01NameBefore = exams.find("E01")->name;
        const std::string e01DateBefore = exams.find("E01")->date;
        check(query::updateExam(exams, students, "E01", "", "2026-06-01", kFullE01, kAllIncluded) ==
            Result::Invalid,
            "考试：修改为空名称返回 Invalid");
        check(query::updateExam(exams, students, "E01", "新名", "2026-02-30", kFullE01,
            kAllIncluded) == Result::Invalid,
            "考试：修改为非法日期返回 Invalid");
        check(exams.find("E01")->name == e01NameBefore && exams.find("E01")->date == e01DateBefore,
            "考试：非法修改不改变原考试");

        // 修改：已有成绩时允许改名称、日期和增加满分
        double fullE01Bigger[SUBJECT_COUNT] = {200, 150, 150, 100, 100, 100, 100, 100, 100};
        check(query::updateExam(exams, students, "E01", "期中考试（修订）", "2026-04-21",
            fullE01Bigger, kAllIncluded) == Result::Ok,
            "考试：已有成绩时改名、改日期、增加满分返回 Ok");
        check(exams.find("E01")->name == "期中考试（修订）", "考试：名称已更新");
        check(exams.find("E01")->date == "2026-04-21", "考试：日期已更新");
        check(exams.find("E01")->fullScore[SUB_CHINESE] == 200.0, "考试：语文满分已增加");
        check(students.find("20230101")->scores.find("E01")->score[SUB_CHINESE] == 118.0,
            "考试：增加满分不改变已有原始得分");
        check(students.find("20230101")->scores.find("E01")->total == 899.0,
            "考试：增加满分不改变已有总分");

        // 修改：已有成绩时不允许缩小满分
        const double fullE01Shrink[SUBJECT_COUNT] = {150, 150, 150, 100, 100, 100, 100, 100, 100};
        check(query::updateExam(exams, students, "E01", "期中考试（修订）", "2026-04-21",
            fullE01Shrink, kAllIncluded) == Result::Invalid,
            "考试：已有成绩时缩小满分返回 Invalid");
        check(exams.find("E01")->fullScore[SUB_CHINESE] == 200.0,
            "考试：拒绝缩小满分后满分不变");

        // 修改：已有成绩时不允许改变计入状态
        double fullE01NoPhysics[SUBJECT_COUNT] = {200, 150, 150, 0, 100, 100, 100, 100, 100};
        bool incNoPhysicsE01[SUBJECT_COUNT] = {true, true, true, false, true, true, true, true, true};
        check(query::updateExam(exams, students, "E01", "期中考试（修订）", "2026-04-21",
            fullE01NoPhysics, incNoPhysicsE01) == Result::Invalid,
            "考试：已有成绩时改变计入状态返回 Invalid");
        check(exams.find("E01")->included[SUB_PHYSICS] == true,
            "考试：拒绝后计入状态不变");

        // 修改：无成绩考试可以自由改配置
        double fullE06[SUBJECT_COUNT] = {100, 100, 100, 0, 0, 0, 0, 0, 0};
        bool incE06[SUBJECT_COUNT] = {true, true, true, false, false, false, false, false, false};
        check(query::addExam(exams, "E06", "待修改考试", "2026-08-01", kFull100, kAllIncluded) ==
            Result::Ok,
            "考试：新增 E06");
        check(query::updateExam(exams, students, "E06", "无成绩改配置", "2026-08-02", fullE06,
            incE06) == Result::Ok,
            "考试：无成绩考试可改计入状态与满分");
        check(exams.find("E06")->included[SUB_ENGLISH] == true &&
            exams.find("E06")->included[SUB_PHYSICS] == false &&
            exams.find("E06")->fullScore[SUB_PHYSICS] == 0.0,
            "考试：E06 新配置已生效");
    }

    // ============================================================
    // 3. 新增成绩
    // ============================================================
    void verifyAddScore()
    {
        ExamList exams;
        StudentList students;
        buildExams(exams);
        addStudentNode(students, "20230101", "张三", "计科2301");
        addStudentNode(students, "20230102", "李四", "计科2301");
        addStudentNode(students, "20230103", "王五", "计科2301");
        addStudentNode(students, "20230104", "赵六", "计科2302");

        // 正常九科
        const double full9[SUBJECT_COUNT] = {118, 132, 126, 82, 88, 90, 85, 87, 91};
        check(query::addScore(students, exams, "20230101", "E01", full9, kAllIncluded) == Result::Ok,
            "新增成绩：正常九科返回 Ok");
        const ScoreNode* r = students.find("20230101")->scores.find("E01");
        check(r != nullptr, "新增成绩：记录已加入");
        checkNear(r->total, 899.0, "新增成绩：总分 899");
        check(r->hasScore[SUB_CHINESE] && r->hasScore[SUB_BIOLOGY], "新增成绩：九科标记均为有效");

        // 重复新增
        const double other9[SUBJECT_COUNT] = {100, 100, 100, 50, 50, 50, 50, 50, 50};
        check(query::addScore(students, exams, "20230101", "E01", other9, kAllIncluded) ==
            Result::DupId,
            "新增成绩：重复返回 DupId");
        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "新增成绩：重复不覆盖原记录");
        check(students.find("20230101")->scores.size() == 1, "新增成绩：重复不产生第二条记录");

        // 两位小数
        const double dec9[SUBJECT_COUNT] = {80.5, 90, 85.25, 70, 80, 90, 80, 85, 90};
        check(query::addScore(students, exams, "20230102", "E03", dec9, kAllIncluded) == Result::Ok,
            "新增成绩：两位小数返回 Ok");
        checkNear(students.find("20230102")->scores.find("E03")->total, 750.75,
            "新增成绩：小数总分 750.75");
        checkNear(students.find("20230102")->scores.find("E03")->score[SUB_ENGLISH], 85.25,
            "新增成绩：小数字段原样保存");

        // 有效零分：全科 0 且标记有效
        double zero9[SUBJECT_COUNT];
        fill(zero9, 0.0);
        bool allValid[SUBJECT_COUNT];
        fillBool(allValid, true);
        check(query::addScore(students, exams, "20230102", "E01", zero9, allValid) == Result::Ok,
            "新增成绩：全科零分返回 Ok");
        const ScoreNode* zero = students.find("20230102")->scores.find("E01");
        check(zero != nullptr && near(zero->total, 0.0), "新增成绩：有效零分总分 0");
        check(zero->hasScore[SUB_CHINESE] && zero->hasScore[SUB_BIOLOGY],
            "新增成绩：有效零分标记仍有成绩");

        // 满分
        const double fullMarks[SUBJECT_COUNT] = {150, 150, 150, 0, 0, 100, 100, 100, 100};
        check(query::addScore(students, exams, "20230102", "E02", fullMarks, kIncE02) == Result::Ok,
            "新增成绩：满分返回 Ok");
        checkNear(students.find("20230102")->scores.find("E02")->total, 850.0,
            "新增成绩：满分总分 850");
        check(students.find("20230102")->scores.find("E02")->hasScore[SUB_PHYSICS] == false,
            "新增成绩：不考科目标记为无成绩");

        // 缺科：数学缺考，总分只累计有效科目
        const double lackMath[SUBJECT_COUNT] = {100, 0, 110, 70, 80, 60, 75, 85, 90};
        bool hsLackMath[SUBJECT_COUNT] = {true, false, true, true, true, true, true, true, true};
        check(query::addScore(students, exams, "20230103", "E01", lackMath, hsLackMath) == Result::Ok,
            "新增成绩：缺科返回 Ok");
        const ScoreNode* lack = students.find("20230103")->scores.find("E01");
        checkNear(lack->total, 670.0, "新增成绩：缺科总分 670（不含缺考科目）");
        check(lack->hasScore[SUB_MATH] == false && near(lack->score[SUB_MATH], 0.0),
            "新增成绩：缺考科目得分归零");

        // 缺考槽位里的占位分数必须被忽略
        double junk9[SUBJECT_COUNT];
        fill(junk9, 999.0);
        bool allAbsent[SUBJECT_COUNT];
        fillBool(allAbsent, false);
        check(query::addScore(students, exams, "20230103", "E03", junk9, allAbsent) == Result::Ok,
            "新增成绩：全缺考（含占位分数）返回 Ok");
        const ScoreNode* allAbsentNode = students.find("20230103")->scores.find("E03");
        check(allAbsentNode != nullptr, "新增成绩：全缺考记录存在");
        checkNear(allAbsentNode->total, 0.0, "新增成绩：全缺考总分 0（忽略占位分数）");
        bool junkCleared = true;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            if (!near(allAbsentNode->score[i], 0.0) || allAbsentNode->hasScore[i])
            {
                junkCleared = false;
            }
        }
        check(junkCleared, "新增成绩：缺考槽位统一归零并标记 false");

        // 全缺考记录与“没有记录”区分
        check(students.find("20230104")->scores.size() == 0, "新增成绩：20230104 尚无记录");
        check(query::addScore(students, exams, "20230104", "E01", zero9, allAbsent) == Result::Ok,
            "新增成绩：全缺考记录可新增");
        check(students.find("20230104")->scores.find("E01") != nullptr,
            "新增成绩：全缺考记录可查到");

        // 无效引用
        check(query::addScore(students, exams, "99999999", "E01", full9, kAllIncluded) ==
            Result::NotFound,
            "新增成绩：学生不存在返回 NotFound");
        check(query::addScore(students, exams, "20230104", "E99", full9, kAllIncluded) ==
            Result::NotFound,
            "新增成绩：考试不存在返回 NotFound");

        // 不考科目有分
        const double physOn[SUBJECT_COUNT] = {100, 100, 100, 100, 0, 100, 100, 100, 100};
        bool hsPhysOn[SUBJECT_COUNT] = {true, true, true, true, false, true, true, true, true};
        check(query::addScore(students, exams, "20230104", "E02", physOn, hsPhysOn) ==
            Result::Invalid,
            "新增成绩：不考科目有分返回 Invalid");
        check(students.find("20230104")->scores.find("E02") == nullptr,
            "新增成绩：不考科目有分不产生记录");

        // NaN / Inf / 超满分 / 负分 / 三位小数：全部拒绝且不产生记录
        double bad[SUBJECT_COUNT];
        fill(bad, 80.0);
        bad[SUB_CHINESE] = std::sqrt(-1.0);  // NaN
        check(query::addScore(students, exams, "20230101", "E03", bad, allValid) == Result::Invalid,
            "新增成绩：NaN 返回 Invalid");
        fill(bad, 80.0);
        bad[SUB_CHINESE] = 1.0 / 0.0;  // +Inf
        check(query::addScore(students, exams, "20230101", "E03", bad, allValid) == Result::Invalid,
            "新增成绩：Inf 返回 Invalid");
        fill(bad, 80.0);
        bad[SUB_CHINESE] = 150.01;  // E03 语文满分 100，超界
        check(query::addScore(students, exams, "20230101", "E03", bad, allValid) == Result::Invalid,
            "新增成绩：超过满分返回 Invalid");
        fill(bad, 80.0);
        bad[SUB_MATH] = -1.0;
        check(query::addScore(students, exams, "20230101", "E03", bad, allValid) == Result::Invalid,
            "新增成绩：负分返回 Invalid");
        fill(bad, 80.0);
        bad[SUB_ENGLISH] = 80.123;
        check(query::addScore(students, exams, "20230101", "E03", bad, allValid) == Result::Invalid,
            "新增成绩：三位小数返回 Invalid");
        check(students.find("20230101")->scores.find("E03") == nullptr,
            "新增成绩：非法参数不产生记录");
        check(students.find("20230101")->scores.size() == 1,
            "新增成绩：非法参数不改变已有记录数");
    }

    // ============================================================
    // 4. 修改成绩（每次核对总分与失败无修改）
    // ============================================================
    void verifyUpdateScore()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "修改成绩：起始总分 899");

        // 有分改缺考
        check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 0.0, false) ==
            Result::Ok,
            "修改成绩：有分改缺考返回 Ok");
        const ScoreNode* e01 = students.find("20230101")->scores.find("E01");
        check(e01->hasScore[SUB_CHINESE] == false && near(e01->score[SUB_CHINESE], 0.0),
            "修改成绩：改缺考后得分归零并标记 false");
        checkNear(e01->total, 781.0, "修改成绩：改缺考后总分 781");

        // 缺考恢复
        check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 118.0, true) ==
            Result::Ok,
            "修改成绩：缺考恢复返回 Ok");
        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "修改成绩：恢复后总分 899");

        // 有效零分
        check(query::updateScore(students, exams, "20230101", "E01", SUB_ENGLISH, 0.0, true) ==
            Result::Ok,
            "修改成绩：有效零分返回 Ok");
        check(students.find("20230101")->scores.find("E01")->hasScore[SUB_ENGLISH],
            "修改成绩：零分仍标记为有成绩");
        checkNear(students.find("20230101")->scores.find("E01")->total, 773.0,
            "修改成绩：英语改 0 后总分 773");
        check(query::updateScore(students, exams, "20230101", "E01", SUB_ENGLISH, 126.0, true) ==
            Result::Ok,
            "修改成绩：英语改回 126");
        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "修改成绩：英语改回后总分 899");

        // 整数 / 小数 / 满分
        check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 100.25) ==
            Result::Ok,
            "修改成绩：两位小数（默认 hasScore=true）返回 Ok");
        checkNear(students.find("20230101")->scores.find("E01")->total, 881.25,
            "修改成绩：小数总分 881.25");
        check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 150.0) ==
            Result::Ok,
            "修改成绩：满分返回 Ok");
        checkNear(students.find("20230101")->scores.find("E01")->total, 931.0,
            "修改成绩：满分总分 931");
        check(query::updateScore(students, exams, "20230101", "E01", SUB_CHINESE, 118.0) ==
            Result::Ok,
            "修改成绩：整数返回 Ok");
        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "修改成绩：还原后总分 899");

        // hasScore=false 时忽略传入分数
        check(query::updateScore(students, exams, "20230101", "E01", SUB_MATH, 99999.0, false) ==
            Result::Ok,
            "修改成绩：改缺考忽略传入分数返回 Ok");
        check(students.find("20230101")->scores.find("E01")->hasScore[SUB_MATH] == false &&
            near(students.find("20230101")->scores.find("E01")->score[SUB_MATH], 0.0),
            "修改成绩：忽略的分数不会写入");
        checkNear(students.find("20230101")->scores.find("E01")->total, 767.0,
            "修改成绩：数学改缺考后总分 767");
        check(query::updateScore(students, exams, "20230101", "E01", SUB_MATH, 132.0, true) ==
            Result::Ok,
            "修改成绩：数学恢复");
        checkNear(students.find("20230101")->scores.find("E01")->total, 899.0,
            "修改成绩：数学恢复后总分 899");

        // 无记录 / 无效引用
        check(query::updateScore(students, exams, "20230105", "E02", SUB_CHINESE, 90.0, true) ==
            Result::NotFound,
            "修改成绩：无成绩记录返回 NotFound");
        check(query::updateScore(students, exams, "99999999", "E01", SUB_CHINESE, 90.0, true) ==
            Result::NotFound,
            "修改成绩：学生不存在返回 NotFound");
        check(query::updateScore(students, exams, "20230101", "E99", SUB_CHINESE, 90.0, true) ==
            Result::NotFound,
            "修改成绩：考试不存在返回 NotFound");

        // 失败不修改：不考科目 / 越界 / 超满分 / 三位小数 / 负分 / NaN
        const ScoreSnapshot before = snapshot(students, "20230101", "E02");
        check(before.present && near(before.total, 752.0), "修改成绩：E02 起始总分 752");
        check(query::updateScore(students, exams, "20230101", "E02", SUB_PHYSICS, 60.0, true) ==
            Result::Invalid,
            "修改成绩：不考科目返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", -1, 60.0, true) ==
            Result::Invalid,
            "修改成绩：科目下标 -1 返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", SUBJECT_COUNT, 60.0, true) ==
            Result::Invalid,
            "修改成绩：科目下标 9 返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", SUB_CHINESE, 150.01, true) ==
            Result::Invalid,
            "修改成绩：超过满分返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", SUB_CHINESE, 80.123, true) ==
            Result::Invalid,
            "修改成绩：三位小数返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", SUB_CHINESE, -1.0, true) ==
            Result::Invalid,
            "修改成绩：负分返回 Invalid");
        check(query::updateScore(students, exams, "20230101", "E02", SUB_CHINESE,
            std::sqrt(-1.0), true) == Result::Invalid,
            "修改成绩：NaN 返回 Invalid");
        const ScoreSnapshot after = snapshot(students, "20230101", "E02");
        check(sameSnapshot(before, after), "修改成绩：所有失败分支均未修改原记录");

        // 缺科记录修改，其他科目标记保持
        const ScoreSnapshot lackBefore = snapshot(students, "20230104", "E01");
        check(lackBefore.present && near(lackBefore.total, 670.0), "修改成绩：缺科记录起始总分 670");
        check(query::updateScore(students, exams, "20230104", "E01", SUB_CHINESE, 90.0, true) ==
            Result::Ok,
            "修改成绩：缺科记录改语文返回 Ok");
        const ScoreNode* lackNode = students.find("20230104")->scores.find("E01");
        checkNear(lackNode->total, 660.0, "修改成绩：缺科记录改后总分 660");
        check(lackNode->hasScore[SUB_MATH] == false, "修改成绩：数学仍为缺考");

        // 全缺考记录可以恢复单科
        const ScoreSnapshot absentBefore = snapshot(students, "20230105", "E01");
        check(absentBefore.present && near(absentBefore.total, 0.0),
            "修改成绩：全缺考记录起始总分 0");
        check(query::updateScore(students, exams, "20230105", "E01", SUB_CHINESE, 88.0, true) ==
            Result::Ok,
            "修改成绩：全缺考记录恢复语文返回 Ok");
        const ScoreNode* absentNode = students.find("20230105")->scores.find("E01");
        checkNear(absentNode->total, 88.0, "修改成绩：全缺考恢复单科后总分 88");
        check(absentNode->hasScore[SUB_CHINESE] && !absentNode->hasScore[SUB_MATH],
            "修改成绩：只恢复被修改的科目");
        check(query::updateScore(students, exams, "20230105", "E01", SUB_CHINESE, 0.0, false) ==
            Result::Ok,
            "修改成绩：再改回缺考返回 Ok");
        checkNear(students.find("20230105")->scores.find("E01")->total, 0.0,
            "修改成绩：改回缺考后总分 0");

        // 小数同分的两位小数容差：80.50 与 80.5 视为同值
        check(query::updateScore(students, exams, "20230101", "E03", SUB_CHINESE, 80.5, true) ==
            Result::Ok,
            "修改成绩：E03 语文保持 80.5");
        checkNear(students.find("20230101")->scores.find("E03")->total, 750.75,
            "修改成绩：E03 总分仍为 750.75");
    }

    // ============================================================
    // 5. 删除成绩
    // ============================================================
    void verifyDeleteScore()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        check(students.find("20230104")->scores.size() == 2, "删除成绩：20230104 原有 2 条");
        check(query::deleteScore(students, "20230104", "E02") == Result::Ok,
            "删除成绩：正常删除返回 Ok");
        check(students.find("20230104")->scores.find("E02") == nullptr,
            "删除成绩：记录已删除");
        check(students.find("20230104")->scores.size() == 1, "删除成绩：数量减少 1");
        check(query::deleteScore(students, "20230104", "E02") == Result::NotFound,
            "删除成绩：重复删除返回 NotFound");
        check(query::deleteScore(students, "99999999", "E01") == Result::NotFound,
            "删除成绩：学生不存在返回 NotFound");
        check(query::deleteScore(students, "20230101", "E99") == Result::NotFound,
            "删除成绩：考试不存在返回 NotFound");

        // 删除后可以重新新增同一场
        const double redo[SUBJECT_COUNT] = {100, 100, 100, 0, 0, 100, 100, 100, 100};
        check(query::addScore(students, exams, "20230104", "E02", redo, kIncE02) == Result::Ok,
            "删除成绩：删除后可重新录入同场成绩");
        checkNear(students.find("20230104")->scores.find("E02")->total, 700.0,
            "删除成绩：重新录入后总分 700");
    }

    // ============================================================
    // 6. 查询
    // ============================================================
    void verifyQueries()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);
        // 追加一场无任何成绩的考试，用于“考试存在但无人有记录”
        addExamNode(exams, "E04", "无成绩考试", "2026-05-10", kFull100, kAllIncluded);
        // 两个同名学生，用于姓名模糊查询的多结果
        addStudentNode(students, "20230111", "王小明", "计科2301");
        addStudentNode(students, "20230112", "王小明", "计科2302");
        // 一个完全没有任何成绩的学生
        addStudentNode(students, "20230113", "无绩", "计科2302");

        // 按学号查询：展示该生全部考试
        Result r = Result::Invalid;
        std::string out = capture([&]
        {
            r = query::queryByStudentId(students, exams, "20230101");
        });
        check(r == Result::Ok, "查询：按学号返回 Ok");
        check(has(out, "20230101") && has(out, "张三") && has(out, "计科2301"),
            "查询：按学号展示学生信息");
        check(has(out, "期中考试") && has(out, "期末考试") && has(out, "阶段测验"),
            "查询：按学号展示全部三场考试");
        check(has(out, "总分=899") && has(out, "总分=752") && has(out, "总分=750.75"),
            "查询：按学号展示各场总分");

        out = capture([&]
        {
            r = query::queryByStudentId(students, exams, "99999999");
        });
        check(r == Result::NotFound, "查询：按学号查不到返回 NotFound");
        check(has(out, "未找到"), "查询：按学号查不到有提示");

        // 没有任何成绩的学生
        out = capture([&]
        {
            r = query::queryByStudentId(students, exams, "20230113");
        });
        check(r == Result::Ok, "查询：无成绩学生按学号查询返回 Ok");
        check(has(out, "该生该场暂无成绩记录。"), "查询：无成绩学生有明确提示");

        // 按姓名模糊查询
        out = capture([&]
        {
            r = query::queryByName(students, exams, "张");
        });
        check(r == Result::Ok && has(out, "张三"), "查询：按姓名模糊查询命中张三");
        check(!has(out, "李四"), "查询：按姓名模糊查询不返回无关学生");
        check(countOf(out, "学号：") == 1, "查询：按姓名单结果只输出一人");

        // 多个同名
        out = capture([&]
        {
            r = query::queryByName(students, exams, "王小明");
        });
        check(r == Result::Ok, "查询：多个同名返回 Ok");
        check(countOf(out, "学号：") == 2, "查询：多个同名全部输出");
        check(has(out, "20230111") && has(out, "20230112"), "查询：多个同名学号都出现");

        out = capture([&]
        {
            r = query::queryByName(students, exams, "查无此人");
        });
        check(r == Result::NotFound && has(out, "未找到"), "查询：按姓名无匹配返回 NotFound");

        // 按班级查询
        out = capture([&]
        {
            r = query::queryByClass(students, exams, "计科2302");
        });
        check(r == Result::Ok, "查询：按班级返回 Ok");
        check(countOf(out, "学号：") == 5, "查询：计科2302 共 5 人（含追加的两名）");
        check(has(out, "20230104") && has(out, "20230105") && has(out, "00000006"),
            "查询：按班级包含原有三名学生");
        check(!has(out, "20230101"), "查询：按班级不包含其他班级学生");

        out = capture([&]
        {
            r = query::queryByClass(students, exams, "计科9999");
        });
        check(r == Result::NotFound && has(out, "未找到"), "查询：按班级无匹配返回 NotFound");

        // 按考试查询：只显示该场，且每名学生只出现一次
        out = capture([&]
        {
            r = query::queryByExam(students, exams, "E01");
        });
        check(r == Result::Ok, "查询：按考试返回 Ok");
        check(has(out, "期中考试（E01）"), "查询：按考试展示考试编号与名称");
        check(!has(out, "期末考试") && !has(out, "阶段测验"),
            "查询：按考试不显示其他考试");
        check(countOf(out, "学号：") == 6, "查询：按考试每个有记录的学生只出现一次");
        check(countOf(out, "20230102") == 1, "查询：按考试不重复打印同一学生");
        check(has(out, "（缺科，为已录入科目合计）"), "查询：按考试标注缺科总分为合计");
        check(!has(out, "不考"), "查询：全计入考试不出现“不考”标记");

        // 不考科目提示
        out = capture([&]
        {
            r = query::queryByExam(students, exams, "E02");
        });
        check(r == Result::Ok, "查询：按考试 E02 返回 Ok");
        check(has(out, "物理=不考") && has(out, "化学=不考"),
            "查询：按考试标注不考科目");
        check(countOf(out, "学号：") == 4, "查询：E02 只有 4 名学生有记录");

        // 考试不存在 / 考试存在但无人有记录
        out = capture([&]
        {
            r = query::queryByExam(students, exams, "E99");
        });
        check(r == Result::NotFound, "查询：考试不存在返回 NotFound");
        check(has(out, "未找到考试 E99"), "查询：考试不存在提示");
        check(countOf(out, "未找到") == 1, "查询：考试不存在只提示一次");

        out = capture([&]
        {
            r = query::queryByExam(students, exams, "E04");
        });
        check(r == Result::NotFound, "查询：无人有记录的考试返回 NotFound");
        check(has(out, "未找到"), "查询：无人有记录时给出提示");
    }

    // ============================================================
    // 7. 排序
    // ============================================================
    void verifySorting()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // 学号排序：静态数据下 00000006 因前导零排最前
        resetOrder(students);
        check(orderOf(students) == "00000006,20230101,20230102,20230103,20230104,20230105",
            "排序：按学号升序结果正确");
        check(query::sortStudentsById(students, false) == Result::Ok,
            "排序：按学号降序返回 Ok");
        check(orderOf(students) == "20230105,20230104,20230103,20230102,20230101,00000006",
            "排序：按学号降序结果正确");

        // 按姓名排序（UTF-8 字节序：张<李<林<王<赵<陈）
        check(query::sortStudentsByName(students, true) == Result::Ok,
            "排序：按姓名升序返回 Ok");
        check(orderOf(students) == "20230101,20230102,00000006,20230103,20230104,20230105",
            "排序：按姓名升序结果正确");
        check(query::sortStudentsByName(students, false) == Result::Ok,
            "排序：按姓名降序返回 Ok");
        check(orderOf(students) == "20230105,20230104,20230103,00000006,20230102,20230101",
            "排序：按姓名降序结果正确");

        // 按总分排序（E01）：同分保持原相对顺序
        resetOrder(students);
        check(query::sortStudentsByTotal(students, exams, "E01", false) == Result::Ok,
            "排序：E01 总分降序返回 Ok");
        check(orderOf(students) == "20230103,00000006,20230101,20230104,20230102,20230105",
            "排序：E01 总分降序结果正确（1050/899/899/670/0/0）");
        resetOrder(students);
        check(query::sortStudentsByTotal(students, exams, "E01", true) == Result::Ok,
            "排序：E01 总分升序返回 Ok");
        check(orderOf(students) == "20230102,20230105,20230104,00000006,20230101,20230103",
            "排序：E01 总分升序结果正确（0/0/670/899/899/1050）");

        // 无记录学生排最后，且保持原相对顺序
        resetOrder(students);
        check(query::sortStudentsByTotal(students, exams, "E03", false) == Result::Ok,
            "排序：E03 总分降序返回 Ok");
        check(orderOf(students) == "20230103,20230101,20230102,00000006,20230104,20230105",
            "排序：无 E03 记录者排最后并保持原序");
        resetOrder(students);
        check(query::sortStudentsByTotal(students, exams, "E03", true) == Result::Ok,
            "排序：E03 总分升序返回 Ok");
        check(orderOf(students) == "20230102,20230101,20230103,00000006,20230104,20230105",
            "排序：E03 升序仍把无记录者排最后");

        // 考试不存在：不改变顺序
        const std::string kept = orderOf(students);
        check(query::sortStudentsByTotal(students, exams, "E99", true) == Result::NotFound,
            "排序：考试不存在返回 NotFound");
        check(orderOf(students) == kept, "排序：考试不存在不改变顺序");

        // 按单科排序（E01 数学）：缺考者排最后
        resetOrder(students);
        check(query::sortStudentsBySubject(students, exams, "E01", SUB_MATH, false) == Result::Ok,
            "排序：E01 数学降序返回 Ok");
        check(orderOf(students) == "20230103,00000006,20230101,20230102,20230104,20230105",
            "排序：单科降序结果正确（150/132/132/0，缺考排最后）");
        resetOrder(students);
        check(query::sortStudentsBySubject(students, exams, "E01", SUB_MATH, true) == Result::Ok,
            "排序：E01 数学升序返回 Ok");
        check(orderOf(students) == "20230102,00000006,20230101,20230103,20230104,20230105",
            "排序：单科升序结果正确（0/132/132/150，缺考排最后）");

        // 不考科目 / 越界科目 / 考试不存在
        const std::string beforeInvalid = orderOf(students);
        check(query::sortStudentsBySubject(students, exams, "E02", SUB_PHYSICS, true) ==
            Result::Invalid,
            "排序：不考科目返回 Invalid");
        check(query::sortStudentsBySubject(students, exams, "E01", static_cast<SubjectIndex>(-1),
            true) == Result::Invalid,
            "排序：科目下标 -1 返回 Invalid");
        check(query::sortStudentsBySubject(students, exams, "E01",
            static_cast<SubjectIndex>(SUBJECT_COUNT), true) ==
            Result::Invalid,
            "排序：科目下标 9 返回 Invalid");
        check(query::sortStudentsBySubject(students, exams, "E99", SUB_MATH, true) ==
            Result::NotFound,
            "排序：单科排序考试不存在返回 NotFound");
        check(orderOf(students) == beforeInvalid, "排序：非法参数不改变顺序");

        // 排序后继续新增、删除头尾结点
        check(query::sortStudentsByTotal(students, exams, "E01", false) == Result::Ok,
            "排序：为后续增删再做一次排序");
        check(query::addStudent(students, "20230120", "新同学", "计科2303") == Result::Ok,
            "排序：排序后仍可新增学生");
        check(students.size() == 7, "排序：新增后数量 7");
        const StudentNode* head = students.head();
        const std::string headId = head->id;
        check(query::removeStudent(students, headId) == Result::Ok,
            "排序：排序后可删除头结点");
        check(students.size() == 6, "排序：删除头结点后数量 6");
        const std::string target = students.head()->id;
        (void)target;
        check(query::removeStudent(students, "20230120") == Result::Ok,
            "排序：可删除尾结点");
        check(students.size() == 5, "排序：删除尾结点后数量 5");
        students.clear();
        check(students.size() == 0, "排序：清空后数量 0");
    }

    // ============================================================
    // 8. 排名（总分 / 单科 / 同分跳号 / 缺科与无记录 / 原顺序保留）
    // ============================================================
    void verifyRanking()
    {
        ExamList exams;
        StudentList students;
        buildRealData(exams, students);

        // 总分排名：只有“该场全部计入科目都有有效成绩”者参与
        const std::string orderBefore = orderOf(students);
        std::string out = capture([&]
        {
            query::rankExam(students, exams, "E01");
        });
        check(has(out, "第 1 名  20230103  王五  总分=1050"), "排名：总分第 1 名 1050");
        check(has(out, "第 2 名  20230101  张三  总分=899"), "排名：总分第 2 名 899");
        check(has(out, "第 2 名  00000006  林八  总分=899（并列）"), "排名：同分并列并标注并列");
        check(has(out, "第 4 名  20230102  李四  总分=0"), "排名：完整零分参与并跳号到第 4 名");
        check(!has(out, "第 3 名"), "排名：同分并列后跳号，不出现第 3 名");
        check(countOf(out, "（并列）") == 1, "排名：并列标记只出现在后一名");
        check(has(out, "成绩不完整，不参与总排名："), "排名：缺科学生有单独说明段");
        check(has(out, "  20230104  赵六") && has(out, "  20230105  陈七"),
            "排名：缺科与全缺考学生列入不参与名单");
        check(orderOf(students) == orderBefore, "排名：总分排名不改变链表顺序");

        // E02：物理化学不考，因此 20230104 只有英语缺考 → 不完整
        out = capture([&]
        {
            query::rankExam(students, exams, "E02");
        });
        check(has(out, "第 1 名  20230103  王五  总分=850"), "排名：E02 第 1 名 850");
        check(has(out, "第 2 名  20230101  张三  总分=752"), "排名：E02 第 2 名 752");
        check(has(out, "第 3 名  20230102  李四  总分=510"), "排名：E02 第 3 名 510");
        check(!has(out, "20230104  赵六  总分"), "排名：E02 英语缺考者不参与总排名");
        check(orderOf(students) == orderBefore, "排名：E02 排名不改变链表顺序");

        // 单科排名
        out = capture([&]
        {
            query::rankExamBySubject(students, exams, "E01", SUB_MATH);
        });
        check(has(out, "第 1 名  20230103  王五  数学=150"), "排名：单科第 1 名 150");
        check(has(out, "第 2 名  20230101  张三  数学=132"), "排名：单科第 2 名 132");
        check(has(out, "第 2 名  00000006  林八  数学=132（并列）"), "排名：单科同分并列");
        check(has(out, "第 4 名  20230102  李四  数学=0"), "排名：单科完整零分参与并跳号");
        check(!has(out, "第 3 名"), "排名：单科并列后跳号");
        check(has(out, "数学 缺考/无成绩，不参与单科排名："), "排名：单科有缺考说明段");
        check(has(out, "  20230104  赵六") && has(out, "  20230105  陈七"),
            "排名：数学缺考者列入不参与名单");
        check(orderOf(students) == orderBefore, "排名：单科排名不改变链表顺序");

        // 不考科目 / 越界 / 不存在考试 / 空链
        out = capture([&]
        {
            query::rankExamBySubject(students, exams, "E02", SUB_PHYSICS);
        });
        check(has(out, "该场考试不考 物理"), "排名：不考科目有明确提示");
        out = capture([&]
        {
            query::rankExamBySubject(students, exams, "E01", static_cast<SubjectIndex>(SUBJECT_COUNT));
        });
        check(has(out, "输入无效"), "排名：越界科目提示输入无效");
        out = capture([&]
        {
            query::rankExam(students, exams, "E99");
        });
        check(has(out, "未找到考试 E99"), "排名：总分排名考试不存在提示");
        out = capture([&]
        {
            query::rankExamBySubject(students, exams, "E99", SUB_MATH);
        });
        check(has(out, "未找到考试 E99"), "排名：单科排名考试不存在提示");

        StudentList empty;
        out = capture([&]
        {
            query::rankExam(empty, exams, "E01");
        });
        check(has(out, "暂无有效成绩"), "排名：空链总分排名提示暂无有效成绩");
        out = capture([&]
        {
            query::rankExamBySubject(empty, exams, "E01", SUB_MATH);
        });
        check(has(out, "暂无有效成绩"), "排名：空链单科排名提示暂无有效成绩");

        // 考试存在但没有任何成绩记录（专用数据 E04 同类场景，不能指望 E03：E03 已有成绩）
        ExamList noScoreExams;
        StudentList noScoreStudents;
        buildExams(noScoreExams);
        addExamNode(noScoreExams, "E04", "无成绩考试", "2026-05-10", kFull100, kAllIncluded);
        addStudentNode(noScoreStudents, "20230101", "张三", "计科2301");
        out = capture([&]
        {
            query::rankExam(noScoreStudents, noScoreExams, "E04");
        });
        check(has(out, "暂无有效成绩"), "排名：考试存在但无人有记录时总分排名提示暂无有效成绩");
        check(has(out, "成绩不完整，不参与总排名："), "排名：无人有记录时所有学生都列为不参与");
        out = capture([&]
        {
            query::rankExamBySubject(noScoreStudents, noScoreExams, "E04", SUB_MATH);
        });
        check(has(out, "暂无有效成绩"), "排名：考试存在但无人有记录时单科排名提示暂无有效成绩");
    }

    // ============================================================
    // 9. 小数同分与并列跳号
    // ============================================================
    void verifyDecimalTie()
    {
        ExamList exams;
        StudentList students;
        addExamNode(exams, "E03", "阶段测验", "2026-09-20", kFullE03, kAllIncluded);
        addStudentNode(students, "20230101", "张三", "计科2301");
        addStudentNode(students, "20230102", "李四", "计科2301");
        addStudentNode(students, "20230103", "王五", "计科2301");
        addStudentNode(students, "20230104", "赵六", "计科2302");

        // 三人总分都是 750.75（含两位小数），一人 540
        const double tie9[SUBJECT_COUNT] = {80.5, 90, 85.25, 70, 80, 90, 80, 85, 90};
        const double low9[SUBJECT_COUNT] = {60, 60, 60, 60, 60, 60, 60, 60, 60};
        addRecordNode(students, "20230101", "E03", tie9, kAllIncluded);
        addRecordNode(students, "20230102", "E03", tie9, kAllIncluded);
        addRecordNode(students, "20230103", "E03", low9, kAllIncluded);
        addRecordNode(students, "20230104", "E03", tie9, kAllIncluded);

        std::string out = capture([&]
        {
            query::rankExam(students, exams, "E03");
        });
        check(countOf(out, "总分=750.75") == 3, "小数同分：三人总分一致为 750.75");
        check(countOf(out, "（并列）") == 2, "小数同分：后两人标注并列");
        check(has(out, "第 1 名  20230101  张三  总分=750.75"), "小数同分：先出现者为第 1 名");
        check(has(out, "第 1 名  20230102  李四  总分=750.75（并列）"), "小数同分：第二人并列第 1");
        check(has(out, "第 1 名  20230104  赵六  总分=750.75（并列）"), "小数同分：第三人并列第 1");
        check(has(out, "第 4 名  20230103  王五  总分=540"), "小数同分：三人并列后跳号到第 4");
        check(!has(out, "第 2 名") && !has(out, "第 3 名"), "小数同分：不出现第 2、第 3 名");

        // 单科小数同分：语文 80.5 三人并列
        out = capture([&]
        {
            query::rankExamBySubject(students, exams, "E03", SUB_CHINESE);
        });
        check(countOf(out, "语文=80.5") == 3, "小数同分：单科三人同为 80.5");
        check(has(out, "第 4 名  20230103  王五  语文=60"), "小数同分：单科并列后跳号到第 4");
        check(!has(out, "第 2 名") && !has(out, "第 3 名"), "小数同分：单科不出现第 2、第 3 名");

        // 排序在小数同分时保持原相对顺序
        check(query::sortStudentsByTotal(students, exams, "E03", false) == Result::Ok,
            "小数同分：总分降序返回 Ok");
        check(orderOf(students) == "20230101,20230102,20230104,20230103",
            "小数同分：同分排序保持原相对顺序");
    }

    // ============================================================
    // 10. 空链与单结点
    // ============================================================
    void verifyEmptyAndSingle()
    {
        ExamList exams;
        buildExams(exams);

        // 空链
        StudentList empty;
        check(query::sortStudentsByTotal(empty, exams, "E01", true) == Result::Ok,
            "空链：按总分排序返回 Ok");
        check(query::sortStudentsBySubject(empty, exams, "E01", SUB_CHINESE, false) == Result::Ok,
            "空链：按单科排序返回 Ok");
        check(query::sortStudentsById(empty, true) == Result::Ok, "空链：按学号排序返回 Ok");
        check(query::sortStudentsByName(empty, false) == Result::Ok, "空链：按姓名排序返回 Ok");
        check(empty.size() == 0 && empty.head() == nullptr, "空链：排序后仍为空");

        // 单结点
        StudentList single;
        addStudentNode(single, "20230101", "张三", "计科2301");
        const double one9[SUBJECT_COUNT] = {118, 132, 126, 82, 88, 90, 85, 87, 91};
        addRecordNode(single, "20230101", "E01", one9, kAllIncluded);
        check(query::sortStudentsByTotal(single, exams, "E01", false) == Result::Ok,
            "单结点：按总分排序返回 Ok");
        check(orderOf(single) == "20230101", "单结点：排序后顺序不变");
        check(query::sortStudentsBySubject(single, exams, "E01", SUB_MATH, true) == Result::Ok,
            "单结点：按单科排序返回 Ok");
        check(query::sortStudentsById(single, false) == Result::Ok, "单结点：按学号排序返回 Ok");
        check(query::sortStudentsByName(single, true) == Result::Ok, "单结点：按姓名排序返回 Ok");
        check(orderOf(single) == "20230101", "单结点：四种排序后顺序不变");

        std::string out = capture([&]
        {
            query::rankExam(single, exams, "E01");
        });
        check(has(out, "第 1 名  20230101  张三  总分=899"), "单结点：总分排名第 1 名");
        check(!has(out, "成绩不完整"), "单结点：无成绩不完整段");
        out = capture([&]
        {
            query::rankExamBySubject(single, exams, "E01", SUB_MATH);
        });
        check(has(out, "第 1 名  20230101  张三  数学=132"), "单结点：单科排名第 1 名");
        check(!has(out, "不参与单科排名"), "单结点：无不参与段");
    }

} // namespace

int main()
{
    verifyStudentMaintenance();
    verifyExamMaintenance();
    verifyAddScore();
    verifyUpdateScore();
    verifyDeleteScore();
    verifyQueries();
    verifySorting();
    verifyRanking();
    verifyDecimalTie();
    verifyEmptyAndSingle();

    std::cout << "C M2 checks " << checks << ", failures " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
