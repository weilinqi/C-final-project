#include "service_stat.h"

// M2 统计实现：只实现 calcExamStats 与 calcSubjectStats。
// 趋势 / 强弱科 / 进步榜 属 M3，本文件对其给出可链接的安全占位，避免 M2 完整构建出现 undefined reference。
// 口径依据：docs/D-统计口径说明.md（M2 待确认项已在该文档标注，本实现采用其中建议口径）。

namespace {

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
int rateBucket(double rate) {
    if (rate < 0.6) return 0;
    if (rate < 0.7) return 1;
    if (rate < 0.8) return 2;
    if (rate < 0.9) return 3;
    return 4;
}

// 填充单科统计结果（calcExamStats 与 calcSubjectStats 共用同一口径）。
void fillSubjectRate(const StudentList& students,
                     const ExamNode* exam,
                     int subject,
                     SubjectRate& out) {
    out.subject = static_cast<SubjectIndex>(subject);
    out.validCount = 0;
    out.averageScore = 0.0;
    out.fullScore = 0.0;
    out.rate = 0.0;
    out.passRate = 0.0;

    if (exam == nullptr) {
        return;
    }
    if (!exam->included[subject] || exam->fullScore[subject] <= 0.0) {
        return; // 该场不考该科：只保留 subject，其余为 0。
    }

    out.fullScore = exam->fullScore[subject];
    const double passLine = out.fullScore * 0.6;
    double sum = 0.0;
    int passCount = 0;

    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        const ScoreNode* sn = s->scores.find(exam->id);
        if (sn == nullptr || !sn->hasScore[subject]) {
            continue; // 缺考 / 无记录 / 不考：不进入单科分母。
        }
        ++out.validCount;
        sum += sn->score[subject]; // 有效零分照常计入。
        if (sn->score[subject] >= passLine) {
            ++passCount;
        }
    }

    if (out.validCount > 0) {
        out.averageScore = sum / out.validCount;
        out.rate = out.averageScore / out.fullScore;
        out.passRate = static_cast<double>(passCount) / out.validCount;
    }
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
        out.subjects[i].subject = static_cast<SubjectIndex>(i);
        out.subjects[i].validCount = 0;
        out.subjects[i].averageScore = 0.0;
        out.subjects[i].fullScore = 0.0;
        out.subjects[i].rate = 0.0;
        out.subjects[i].passRate = 0.0;
    }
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
    const double passLine = full * 0.6;
    double sumTotal = 0.0;
    int passCount = 0;
    bool hasValue = false;

    for (const StudentNode* s = students.head(); s != nullptr; s = s->next) {
        const ScoreNode* sn = s->scores.find(examId);
        if (!isCompleteForExam(sn, exam)) {
            continue; // 缺科学生不参与任何总分统计字段。
        }

        const double total = sn->total; // B 在加载时已按计入科目重算。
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
        if (full > 0.0) {
            if (total >= passLine) ++passCount;
            const int bucket = rateBucket(total / full);
            if (bucket >= 0 && bucket < 5) ++out.distribution[bucket];
        }
    }

    if (out.validCount > 0) {
        out.averageTotal = sumTotal / out.validCount;
        if (full > 0.0) {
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

int stats::calcStudentTrend(const StudentList& students,
                            const ExamList& exams,
                            const std::string& studentId,
                            int subject,
                            TrendPoint out[],
                            int maxOut) {
    // M3 实现：个人趋势。M2 仅提供可链接占位，不产生数据。
    (void)students; (void)exams; (void)studentId; (void)subject; (void)out; (void)maxOut;
    return 0;
}

int stats::calcClassTrend(const StudentList& students,
                          const ExamList& exams,
                          const std::string& className,
                          int subject,
                          TrendPoint out[],
                          int maxOut) {
    // M3 实现：班级趋势。M2 仅提供可链接占位，不产生数据。
    (void)students; (void)exams; (void)className; (void)subject; (void)out; (void)maxOut;
    return 0;
}

int stats::findWeakSubjects(const StudentList& students,
                            const ExamList& exams,
                            const std::string& examId,
                            double threshold,
                            SubjectRate out[],
                            int maxOut) {
    // M3 实现：强弱科筛选。M2 仅提供可链接占位，不产生数据。
    (void)students; (void)exams; (void)examId; (void)threshold; (void)out; (void)maxOut;
    return 0;
}

void stats::rankProgress(const StudentList& students,
                         const ExamList& exams,
                         const std::string& firstExamId,
                         const std::string& secondExamId) {
    // M3 实现：进步榜。M2 仅提供可链接占位，不产生数据。
    (void)students; (void)exams; (void)firstExamId; (void)secondExamId;
}
