#pragma once
#include <string>
#include "list.h"

// 统计结果类型与函数声明，接口来自 AI开发说明第 3.6 节，名称/参数/返回类型均为冻结合同。
// 本文件只声明，不实现；不重定义 SubjectIndex、SUBJECT_COUNT、链表类或 Result。

struct SubjectRate {
    SubjectIndex subject;
    int validCount = 0;
    double averageScore = 0.0;
    double fullScore = 0.0;
    double rate = 0.0;
    double passRate = 0.0;
};

struct ExamStats {
    std::string examId;
    int validCount = 0;
    double averageTotal = 0.0;
    double maxTotal = 0.0;
    double minTotal = 0.0;
    double passRate = 0.0;
    int distribution[5] = {0};
    SubjectRate subjects[SUBJECT_COUNT];
};

struct TrendPoint {
    std::string examId;
    double averageScore = 0.0;
    double rate = 0.0;
    int rank = 0;
};

namespace stats {

void calcExamStats(const StudentList& students,
                   const ExamList& exams,
                   const std::string& examId,
                   ExamStats& out);

int calcSubjectStats(const StudentList& students,
                     const ExamList& exams,
                     const std::string& examId,
                     SubjectRate out[],
                     int maxOut);

int calcStudentTrend(const StudentList& students,
                     const ExamList& exams,
                     const std::string& studentId,
                     int subject,
                     TrendPoint out[],
                     int maxOut);

int calcClassTrend(const StudentList& students,
                   const ExamList& exams,
                   const std::string& className,
                   int subject,
                   TrendPoint out[],
                   int maxOut);

int findWeakSubjects(const StudentList& students,
                     const ExamList& exams,
                     const std::string& examId,
                     double threshold,
                     SubjectRate out[],
                     int maxOut);

void rankProgress(const StudentList& students,
                  const ExamList& exams,
                  const std::string& firstExamId,
                  const std::string& secondExamId);

}
