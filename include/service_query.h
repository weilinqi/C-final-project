#pragma once
#include <string>
#include "list.h"

namespace query {

Result addStudent(StudentList& students,
                  const std::string& id,
                  const std::string& name,
                  const std::string& className);

Result removeStudent(StudentList& students, const std::string& id);

Result updateStudent(StudentList& students,
                     const std::string& id,
                     const std::string& newName,
                     const std::string& newClassName);

Result addScore(StudentList& students,
                const ExamList& exams,
                const std::string& studentId,
                const std::string& examId,
                const double scores[SUBJECT_COUNT],
                const bool hasScore[SUBJECT_COUNT]);

Result updateScore(StudentList& students,
                   const ExamList& exams,
                   const std::string& studentId,
                   const std::string& examId,
                   int subject,
                   double score);

Result deleteScore(StudentList& students,
                   const std::string& studentId,
                   const std::string& examId);

Result queryByStudentId(const StudentList& students,
                        const ExamList& exams,
                        const std::string& id);

Result queryByName(const StudentList& students,
                   const ExamList& exams,
                   const std::string& name);

Result queryByClass(const StudentList& students,
                    const ExamList& exams,
                    const std::string& className);

Result queryByExam(const StudentList& students,
                   const ExamList& exams,
                   const std::string& examId);

Result sortStudentsByTotal(StudentList& students,
                           const ExamList& exams,
                           const std::string& examId,
                           bool ascending);

Result sortStudentsBySubject(StudentList& students,
                             const ExamList& exams,
                             const std::string& examId,
                             SubjectIndex subject,
                             bool ascending);

void rankExam(const StudentList& students,
              const ExamList& exams,
              const std::string& examId);

}
