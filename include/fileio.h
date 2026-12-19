#pragma once

#include <string>
#include "list.h"

struct LoadReport {
    int examCount = 0;
    int studentCount = 0;
    int scoreCount = 0;
    int skippedCount = 0;
};

namespace fileio {

Result loadExams(const std::string& path,
                ExamList& exams,
                LoadReport& report);

Result loadStudents(const std::string& path,
                    StudentList& students,
                    LoadReport& report);

Result loadScores(const std::string& path,
                  const ExamList& exams,
                  StudentList& students,
                  LoadReport& report);

Result loadAll(const std::string& dataDir,
               ExamList& exams,
               StudentList& students,
               LoadReport& report);

Result saveAll(const std::string& dataDir,
               const ExamList& exams,
               const StudentList& students);

} // namespace fileio
