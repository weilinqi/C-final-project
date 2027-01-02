#include "service_stat.h"

#include <cmath>
#include <iostream>

// M2/M3 统计实现：
// - calcExamStats / calcSubjectStats：总分与单科基础统计（含 M3 单科最高/最低/五档）。
// - calcStudentSubjectRates / calcClassSubjectRates：个人与班级九科得分率结果。
// - calcStudentTrend / calcClassTrend / findWeakSubjects / rankProgress：M3 特色统计。
// 口径依据：docs/M3-公共接口与口径.md、docs/D-统计口径说明.md、docs/D-M2-统计验证与调试记录.md。
// 分数按两位小数存储，同分与五档分界使用 scoreKey（分×100 取整）做整数比较，避免浮点误判。

namespace {

// 将两位小数分数映射到整数百分分（150.25 -> 15025）。
long long scoreKey(double value) {
    return std::llround(value * 100.0);
}

// 该场考试的总满分：只累加计入且满分大于 0 的科目。
double totalFullScore(const ExamNode* exam) {
    double sum = 0.0;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (exam->included[i] && exam->fullScore[i] > 0.0) {
            sum += exam->fullScore[i];
        }
    }
    return sum;
}

// 成绩完整：该场所有计入科目都有有效成绩。完整零分是合法记录。
bool isCompleteForExam(const ScoreNode* node, const ExamNode* exam) {
    if (node == nullptr || exam == nullptr) {
        return false;
    }
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        if (exam->included[i] && !node->hasScore[i]) {
            return false;
        }
    }
    return true;
}

// 得分率五档：0:<60%，1:60%~<70%，2:70%~<80%，3:80%~<90%，4:>=90%。
// 用整数百分分交叉相乘，保证 60%/70%/80%/90% 分界精确，且与及格线一致。
int rateBucketByKey(long long valueKey, long long fullKey) {
    if (fullKey <= 0) return 0;
    if (valueKey * 100 < fullKey * 60) return 0;
    if (valueKey * 100 < fullKey * 70) return 1;
    if (valueKey * 100 < fullKey * 80) return 2;
    if (valueKey * 100 < fullKey * 90) return 3;
    return 4;
}

bool passedByKey(long long valueKey, long long fullKey) {
    return fullKey > 0 && valueKey * 100 >= fullKey * 60;
}

void resetSubjectRate(SubjectRate& out, int subject) {
    out.subject = static_cast<SubjectIndex>(subject);
    out.validCount = 0;
    out.averageScore = 0.0;
    out.fullScore = 0.0;
    out.rate = 0.0;
    out.passRate = 0.0;
    out.maxScore = 0.0;
    out.minScore = 0.0;
    for (int i = 0; i < 5; ++i) {
        out.distribution[i] = 0;
    }
}

// 填充单科统计结果（全体、个人与班级入口共用同一口径）。
// accept 限定统计人群；全体传恒真谓词，个人传指定学生，班级传同班学生。
template <typename AcceptStudent>
void fillSubjectRateFor(const StudentList& students,
                        const ExamNode* exam,
                        int subject,
                        AcceptStudent accept,
                        SubjectRate& out) {
    resetSubjectRate(out, subject);
    if (exam == nullptr) {
        return;
    }
    if (!exam->included[subject] || exam->fullScore[subject] <= 0.0) {
        return; // 该场不考该科：只保留 subject，其余为 0。
    }

    out.fullScore = exam->fullScore[subject];
    const long long fullKey = scoreKey(out.fullScore);
    double sum = 0.0;
    int passCount = 0;
    bool hasFirst = false;

    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        if (!accept(s)) continue;
        const ScoreNode* sn = s->scores.find(exam->id);
        if (sn == nullptr || !sn->hasScore[subject]) {
            continue; // 缺考 / 无记录 / 不考：不进入单科分母。
        }
        const double value = sn->score[subject];
        const long long key = scoreKey(value);
        if (!hasFirst) {
            out.maxScore = value;
            out.minScore = value;
            hasFirst = true;
        } else {
            if (value > out.maxScore) out.maxScore = value;
            if (value < out.minScore) out.minScore = value;
        }
        ++out.validCount;
        sum += value; // 有效零分照常计入人数、最高最低与分布。
        if (passedByKey(key, fullKey)) ++passCount;
        const int bucket = rateBucketByKey(key, fullKey);
        if (bucket >= 0 && bucket < 5) ++out.distribution[bucket];
    }

    if (out.validCount > 0) {
        out.averageScore = sum / out.validCount;
        out.rate = out.averageScore / out.fullScore;
        out.passRate = static_cast<double>(passCount) / out.validCount;
    }
}

// 全体学生口径的单科填充。
void fillSubjectRate(const StudentList& students,
                     const ExamNode* exam,
                     int subject,
                     SubjectRate& out) {
    fillSubjectRateFor(students, exam, subject,
                       [](const StudentNode*) { return true; }, out);
}

void resetExamStats(ExamStats& out) {
    out.examId.clear();
    out.validCount = 0;
    out.averageTotal = 0.0;
    out.maxTotal = 0.0;
    out.minTotal = 0.0;
    out.passRate = 0.0;
    for (int i = 0; i < 5; ++i) {
        out.distribution[i] = 0;
    }
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        resetSubjectRate(out.subjects[i], i);
    }
}

using ExamPtr = const ExamNode*;

// 按考试日期升序、同日按编号字典序排列考试指针到调用者提供的原生数组，
// 使用手写稳定插入排序，不改动考试主链，不使用 STL 容器或排序算法。
int orderedExams(const ExamList& exams, const ExamNode* out[]) {
    int n = 0;
    for (const ExamNode* e = exams.head(); e != nullptr; e = e->next) {
        out[n++] = e;
    }
    for (int i = 1; i < n; ++i) {
        const ExamNode* key = out[i];
        int j = i - 1;
        while (j >= 0 && (out[j]->date > key->date ||
                          (out[j]->date == key->date && out[j]->id > key->id))) {
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = key;
    }
    return n;
}

// 个人总分在某场完整人群中的名次：同分并列并跳号（1 + 严格高于自己的人数）。
int personalTotalRank(const StudentList& students, const ExamNode* exam, long long totalKey) {
    int rank = 1;
    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        const ScoreNode* sn = s->scores.find(exam->id);
        if (!isCompleteForExam(sn, exam)) continue;
        if (scoreKey(sn->total) > totalKey) ++rank;
    }
    return rank;
}

struct RankEntry {
    const StudentNode* student = nullptr;
    long long totalKey = 0;
    int rank = 0;
};

// 计算某场考试完整人群的总分名次（同分并列并跳号，两位小数精度）。
// 使用调用者提供的原生数组与手写稳定插入排序，同分保持原链表相对顺序。
int examTotalRanks(const StudentList& students, const ExamNode* exam, RankEntry out[]) {
    int n = 0;
    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        const ScoreNode* sn = s->scores.find(exam->id);
        if (!isCompleteForExam(sn, exam)) continue;
        out[n].student = s;
        out[n].totalKey = scoreKey(sn->total);
        out[n].rank = 0;
        ++n;
    }
    for (int i = 1; i < n; ++i) {
        const RankEntry key = out[i];
        int j = i - 1;
        while (j >= 0 && out[j].totalKey < key.totalKey) {
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = key;
    }
    for (int i = 0; i < n; ++i) {
        out[i].rank = (i == 0) ? 1
                               : (out[i].totalKey < out[i - 1].totalKey
                                      ? i + 1
                                      : out[i - 1].rank);
    }
    return n;
}

int findRank(const RankEntry rows[], int n, const std::string& studentId) {
    for (int i = 0; i < n; ++i) {
        if (rows[i].student != nullptr && rows[i].student->id == studentId) {
            return rows[i].rank;
        }
    }
    return 0;
}

} // namespace

void stats::calcExamStats(const StudentList& students,
                          const ExamList& exams,
                          const std::string& examId,
                          ExamStats& out) {
    resetExamStats(out);
    out.examId = examId;

    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr) {
        return; // 考试不存在：全部字段保持 0，examId 原样回填。
    }

    // 九科结果即使无人参加也要填好科目下标与满分，方便 C 按固定顺序显示。
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        fillSubjectRate(students, exam, i, out.subjects[i]);
    }

    const double full = totalFullScore(exam);
    const long long fullKey = scoreKey(full);
    double sumTotal = 0.0;
    int passCount = 0;
    bool hasValue = false;

    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        const ScoreNode* sn = s->scores.find(examId);
        if (!isCompleteForExam(sn, exam)) {
            continue; // 缺科学生不参与任何总分统计字段。
        }

        const double total = sn->total; // B 在加载时已按计入科目重算。
        const long long key = scoreKey(total);
        ++out.validCount;
        sumTotal += total;
        if (!hasValue) {
            out.maxTotal = total;
            out.minTotal = total;
            hasValue = true;
        } else {
            if (total > out.maxTotal) out.maxTotal = total;
            if (total < out.minTotal) out.minTotal = total;
        }
        if (fullKey > 0) {
            if (passedByKey(key, fullKey)) ++passCount;
            const int bucket = rateBucketByKey(key, fullKey);
            if (bucket >= 0 && bucket < 5) ++out.distribution[bucket];
        }
    }

    if (out.validCount > 0) {
        out.averageTotal = sumTotal / out.validCount;
        if (fullKey > 0) {
            out.passRate = static_cast<double>(passCount) / out.validCount;
        }
    }
    // 无人参加：validCount=0，max/min/average/pass 与分布均为 0，不产生除零。
}

int stats::calcSubjectStats(const StudentList& students,
                            const ExamList& exams,
                            const std::string& examId,
                            SubjectRate out[],
                            int maxOut) {
    if (out == nullptr || maxOut <= 0) {
        return 0;
    }
    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr) {
        return 0; // 考试不存在：不填充，返回 0。
    }

    int count = maxOut < SUBJECT_COUNT ? maxOut : SUBJECT_COUNT;
    for (int i = 0; i < count; ++i) {
        fillSubjectRate(students, exam, i, out[i]);
    }
    // 不考科目也占一个 SubjectRate（validCount=0、fullScore=0），便于按九科顺序显示。
    return count;
}

int stats::calcStudentSubjectRates(const StudentList& students,
                                   const ExamList& exams,
                                   const std::string& studentId,
                                   const std::string& examId,
                                   SubjectRate out[], int maxOut) {
    if (out == nullptr || maxOut <= 0) return 0;
    const StudentNode* student = students.find(studentId);
    const ExamNode* exam = exams.find(examId);
    if (student == nullptr || exam == nullptr) return 0;

    const int count = maxOut < SUBJECT_COUNT ? maxOut : SUBJECT_COUNT;
    for (int i = 0; i < count; ++i) {
        fillSubjectRateFor(students, exam, i,
                           [student](const StudentNode* s) { return s == student; },
                           out[i]);
    }
    return count;
}

int stats::calcClassSubjectRates(const StudentList& students,
                                 const ExamList& exams,
                                 const std::string& className,
                                 const std::string& examId,
                                 SubjectRate out[], int maxOut) {
    if (out == nullptr || maxOut <= 0 || className.empty()) return 0;
    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr) return 0;

    bool hasClass = false;
    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        if (s->className == className) {
            hasClass = true;
            break;
        }
    }
    if (!hasClass) return 0;

    const int count = maxOut < SUBJECT_COUNT ? maxOut : SUBJECT_COUNT;
    for (int i = 0; i < count; ++i) {
        fillSubjectRateFor(students, exam, i,
                           [&className](const StudentNode* s) {
                               return s->className == className;
                           },
                           out[i]);
    }
    return count;
}

int stats::calcStudentTrend(const StudentList& students,
                            const ExamList& exams,
                            const std::string& studentId,
                            int subject,
                            TrendPoint out[],
                            int maxOut) {
    if (out == nullptr || maxOut <= 0) return 0;
    if (subject != ALL_SUBJECTS && (subject < 0 || subject >= SUBJECT_COUNT)) return 0;
    const StudentNode* student = students.find(studentId);
    if (student == nullptr) return 0;

    const int examCap = exams.size();
    ExamPtr* ordered = examCap > 0 ? new ExamPtr[examCap] : nullptr;
    const int totalExams = orderedExams(exams, ordered);
    const int count = totalExams < maxOut ? totalExams : maxOut;

    for (int i = 0; i < count; ++i) {
        const ExamNode* exam = ordered[i];
        TrendPoint& point = out[i];
        point.examId = exam->id;
        point.averageScore = 0.0;
        point.rate = 0.0;
        point.rank = -1; // 默认无数据哨兵

        const ScoreNode* sn = student->scores.find(exam->id);
        if (subject == ALL_SUBJECTS) {
            if (isCompleteForExam(sn, exam)) {
                const double full = totalFullScore(exam);
                point.averageScore = sn->total;
                point.rate = full > 0.0 ? sn->total / full : 0.0;
                point.rank = personalTotalRank(students, exam, scoreKey(sn->total));
            }
        } else if (exam->included[subject] && exam->fullScore[subject] > 0.0 &&
                   sn != nullptr && sn->hasScore[subject]) {
            point.averageScore = sn->score[subject];
            point.rate = point.averageScore / exam->fullScore[subject];
            point.rank = 0; // 单科有效点无排名
        }
    }
    delete[] ordered;
    return count;
}

int stats::calcClassTrend(const StudentList& students,
                          const ExamList& exams,
                          const std::string& className,
                          int subject,
                          TrendPoint out[],
                          int maxOut) {
    if (out == nullptr || maxOut <= 0 || className.empty()) return 0;
    if (subject != ALL_SUBJECTS && (subject < 0 || subject >= SUBJECT_COUNT)) return 0;

    bool hasClass = false;
    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        if (s->className == className) {
            hasClass = true;
            break;
        }
    }
    if (!hasClass) return 0;

    const int examCap = exams.size();
    ExamPtr* ordered = examCap > 0 ? new ExamPtr[examCap] : nullptr;
    const int totalExams = orderedExams(exams, ordered);
    const int count = totalExams < maxOut ? totalExams : maxOut;

    for (int i = 0; i < count; ++i) {
        const ExamNode* exam = ordered[i];
        TrendPoint& point = out[i];
        point.examId = exam->id;
        point.averageScore = 0.0;
        point.rate = 0.0;
        point.rank = -1;

        int validCount = 0;
        double sum = 0.0;
        double full = 0.0;
        if (subject == ALL_SUBJECTS) {
            full = totalFullScore(exam);
            for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
                if (s->className != className) continue;
                const ScoreNode* sn = s->scores.find(exam->id);
                if (!isCompleteForExam(sn, exam)) continue;
                ++validCount;
                sum += sn->total;
            }
        } else if (exam->included[subject] && exam->fullScore[subject] > 0.0) {
            full = exam->fullScore[subject];
            for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
                if (s->className != className) continue;
                const ScoreNode* sn = s->scores.find(exam->id);
                if (sn == nullptr || !sn->hasScore[subject]) continue;
                ++validCount;
                sum += sn->score[subject];
            }
        }

        if (validCount > 0) {
            point.averageScore = sum / validCount;
            point.rate = full > 0.0 ? point.averageScore / full : 0.0;
            point.rank = 0; // 班级有效点无排名
        }
    }
    delete[] ordered;
    return count;
}

int stats::findWeakSubjects(const StudentList& students,
                            const ExamList& exams,
                            const std::string& examId,
                            double threshold,
                            SubjectRate out[],
                            int maxOut) {
    if (out == nullptr || maxOut <= 0) return 0;
    if (!(threshold >= 0.0 && threshold <= 1.0)) return 0; // 非法阈值（含 NaN）返回 0

    SubjectRate rates[SUBJECT_COUNT];
    if (calcSubjectStats(students, exams, examId, rates, SUBJECT_COUNT) == 0) return 0;

    const double eps = 1e-12; // 避免 60% 等精确分界因浮点误差误判
    int count = 0;
    for (int i = 0; i < SUBJECT_COUNT && count < maxOut; ++i) {
        if (rates[i].validCount > 0 && rates[i].fullScore > 0.0 &&
            rates[i].rate < threshold - eps) {
            out[count++] = rates[i];
        }
    }
    return count;
}

void stats::rankProgress(const StudentList& students,
                         const ExamList& exams,
                         const std::string& firstExamId,
                         const std::string& secondExamId) {
    const ExamNode* first = exams.find(firstExamId);
    const ExamNode* second = exams.find(secondExamId);
    if (first == nullptr || second == nullptr) {
        std::cout << "进步榜：考试不存在，无法比较。\n";
        return;
    }
    if (firstExamId == secondExamId) {
        std::cout << "进步榜：两场考试相同，无法比较。\n";
        return;
    }

    const int cap = students.size();
    RankEntry* firstRanks = cap > 0 ? new RankEntry[cap] : nullptr;
    RankEntry* secondRanks = cap > 0 ? new RankEntry[cap] : nullptr;
    const int firstCount = examTotalRanks(students, first, firstRanks);
    const int secondCount = examTotalRanks(students, second, secondRanks);

    struct ProgressRow {
        const StudentNode* student = nullptr;
        int firstRank = 0;
        int secondRank = 0;
        int delta = 0;
    };
    ProgressRow* rows = firstCount > 0 ? new ProgressRow[firstCount] : nullptr;
    int rowCount = 0;
    for (int i = 0; i < firstCount; ++i) {
        const int r2 = findRank(secondRanks, secondCount, firstRanks[i].student->id);
        if (r2 <= 0) continue; // 只比较两场均可排名的学生
        rows[rowCount].student = firstRanks[i].student;
        rows[rowCount].firstRank = firstRanks[i].rank;
        rows[rowCount].secondRank = r2;
        rows[rowCount].delta = firstRanks[i].rank - r2; // 正数表示名次前进
        ++rowCount;
    }
    delete[] firstRanks;
    delete[] secondRanks;

    if (rowCount == 0) {
        delete[] rows;
        std::cout << "进步榜：两场考试没有可比的成绩完整学生。\n";
        return;
    }

    // 手写稳定插入排序：进步值降序，同值按学号字典序
    for (int i = 1; i < rowCount; ++i) {
        const ProgressRow key = rows[i];
        int j = i - 1;
        while (j >= 0 && (rows[j].delta < key.delta ||
                          (rows[j].delta == key.delta &&
                           rows[j].student->id > key.student->id))) {
            rows[j + 1] = rows[j];
            --j;
        }
        rows[j + 1] = key;
    }

    int advanced = 0, declined = 0, same = 0;
    std::cout << "进步榜：" << firstExamId << " -> " << secondExamId << "\n";
    std::cout << "学号 姓名 班级 前场名次 后场名次 进步值 状态\n";
    for (int i = 0; i < rowCount; ++i) {
        const ProgressRow& r = rows[i];
        const char* status = r.delta > 0 ? "前进" : (r.delta < 0 ? "后退" : "持平");
        if (r.delta > 0) ++advanced;
        else if (r.delta < 0) ++declined;
        else ++same;
        std::cout << r.student->id << " " << r.student->name << " " << r.student->className
                  << " " << r.firstRank << " " << r.secondRank << " " << r.delta << " "
                  << status << "\n";
    }
    std::cout << "汇总：前进 " << advanced << " 人，后退 " << declined << " 人，持平 "
              << same << " 人。\n";
    delete[] rows;
}
