#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "fileio.h"

namespace fs = std::filesystem;

namespace {

int checks = 0;
int failures = 0;
const char* const fileNames[] = {"exams.txt", "students.txt", "scores.txt"};
const char* const headers[] = {
    "考试编号|考试名称|日期|九科满分",
    "学号|姓名|班级",
    "学号|考试编号|语文|数学|英语|物理|化学|政治|历史|地理|生物"
};
fs::path project;
fs::path working;
int directoryNumber = 0;

void expect(bool condition, const std::string& description) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL " << description << '\n';
    }
}

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read test file");
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void writeFile(const fs::path& path, const std::string& text) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << text;
    output.close();
    if (output.fail()) throw std::runtime_error("Cannot write test file");
}

fs::path copyData(const fs::path& source) {
    const fs::path destination = working / ("case-" + std::to_string(++directoryNumber));
    fs::create_directory(destination);
    for (const char* name : fileNames) fs::copy_file(source / name, destination / name);
    return destination;
}

bool nearlyEqual(double left, double right) { return std::fabs(left - right) < 0.000001; }

bool sameData(const ExamList& leftExams, const StudentList& leftStudents,
              const ExamList& rightExams, const StudentList& rightStudents) {
    if (leftExams.size() != rightExams.size() || leftStudents.size() != rightStudents.size()) return false;
    for (const ExamNode* left = leftExams.head(); left; left = left->next) {
        const ExamNode* right = rightExams.find(left->id);
        if (!right || left->name != right->name || left->date != right->date) return false;
        for (int i = 0; i < SUBJECT_COUNT; ++i) {
            if (left->included[i] != right->included[i] || !nearlyEqual(left->fullScore[i], right->fullScore[i])) return false;
        }
    }
    for (const StudentNode* left = leftStudents.head(); left; left = left->next) {
        const StudentNode* right = rightStudents.find(left->id);
        if (!right || left->name != right->name || left->className != right->className
            || left->scores.size() != right->scores.size()) return false;
        for (const ScoreNode* score = left->scores.head(); score; score = score->next) {
            const ScoreNode* other = right->scores.find(score->examId);
            if (!other || !nearlyEqual(score->total, other->total)) return false;
            for (int i = 0; i < SUBJECT_COUNT; ++i) {
                if (score->hasScore[i] != other->hasScore[i] || !nearlyEqual(score->score[i], other->score[i])) return false;
            }
        }
    }
    return true;
}

void expectSnapshot(const fs::path& data, const std::string before[3], const std::string& description) {
    bool unchanged = true;
    for (int i = 0; i < 3; ++i) unchanged = unchanged && readFile(data / fileNames[i]) == before[i];
    expect(unchanged, description);
}

void snapshot(const fs::path& data, std::string out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = readFile(data / fileNames[i]);
}

void testNormalAndRoundTrip() {
    const fs::path data = copyData(project / "data");
    ExamList exams;
    StudentList students;
    LoadReport report;
    expect(fileio::loadAll(data.string(), exams, students, report) == Result::Ok, "normal load");
    expect(report.examCount == 3 && report.studentCount == 6 && report.scoreCount == 13
           && report.skippedCount == 0, "normal counts 3/6/13/0");
    expect(students.find("00000006") != nullptr, "leading zero identifier");
    const ScoreNode* zero = students.find("20230102")->scores.find("E01");
    const ScoreNode* absent = students.find("20230105")->scores.find("E01");
    expect(zero->hasScore[0] && zero->score[0] == 0, "valid zero is present");
    expect(!absent->hasScore[0] && absent->total == 0, "all absent record retained");
    expect(!exams.find("E02")->included[SUB_PHYSICS], "excluded subject configuration");
    expect(nearlyEqual(students.find("20230101")->scores.find("E03")->total, 750.75), "decimal total");
    const double totals[] = {899, 0, 1050, 670, 0, 899};
    const char* const ids[] = {"20230101", "20230102", "20230103", "20230104", "20230105", "00000006"};
    for (int i = 0; i < 6; ++i) expect(nearlyEqual(students.find(ids[i])->scores.find("E01")->total, totals[i]), "E01 fixture total");

    students.find("20230101")->name = "修改后的姓名";
    students.find("20230101")->className = "新班级";
    exams.find("E03")->name = "修改后的考试";
    exams.find("E03")->date = "2026-12-25";
    exams.find("E03")->fullScore[0] = 120.25;
    ScoreNode* changed = students.find("20230101")->scores.find("E03");
    changed->score[0] = 90.25;
    changed->total += 9.75;
    changed->total -= changed->score[SUB_MATH];
    changed->score[SUB_MATH] = 0;
    changed->hasScore[SUB_MATH] = false;
    std::string before[3];
    snapshot(data, before);
    expect(fileio::saveAll(data.string(), exams, students) == Result::Ok, "save changed real lists");
    for (int i = 0; i < 3; ++i) {
        expect(readFile(data / ".fileio-backup-1" / fileNames[i]) == before[i], "backup original bytes");
    }
    expect(!fs::exists(data / ".fileio-pending"), "successful save clears pending");
    ExamList loadedExams;
    StudentList loadedStudents;
    LoadReport loadedReport;
    expect(fileio::loadAll(data.string(), loadedExams, loadedStudents, loadedReport) == Result::Ok,
           "reload changed files");
    expect(sameData(exams, students, loadedExams, loadedStudents), "round trip all fields and totals");
    expect(fileio::saveAll(data.string(), exams, students) == Result::Ok, "second save");
    expect(fs::is_directory(data / ".fileio-backup-2"), "second independent backup batch");
    for (int i = 0; i < 3; ++i) {
        expect(readFile(data / ".fileio-backup-1" / fileNames[i]) == before[i], "first backup retained");
    }
    const int oldCount = loadedStudents.size();
    expect(fileio::loadAll(data.string(), loadedExams, loadedStudents, loadedReport) == Result::FileError,
           "loadAll refuses existing lists");
    expect(loadedStudents.size() == oldCount && loadedReport.studentCount == 0, "existing lists retained report reset");
}

void testInvalidFixtures() {
    ExamList exams;
    StudentList students;
    LoadReport report;
    expect(fileio::loadAll((project / "tests" / "invalid").string(), exams, students, report) == Result::Ok,
           "invalid fixture loads valid rows");
    expect(report.examCount == 2 && report.studentCount == 2 && report.scoreCount == 4
           && report.skippedCount == 28, "invalid counts 2/2/4/28");
    expect(nearlyEqual(students.find("20230101")->scores.find("E01")->total, 899), "duplicate keeps first valid score");
    expect(students.find("20230101")->name == "张三", "duplicate keeps first valid student");
    expect(students.find("00000006")->scores.find("E01")->hasScore[0], "invalid rows do not reserve key");
}

void testFileBoundaries() {
    for (int kind = 0; kind < 3; ++kind) {
        for (int mode = 0; mode < 5; ++mode) {
            const fs::path data = copyData(project / "data");
            const fs::path target = data / fileNames[kind];
            if (mode == 0) fs::remove(target);
            if (mode == 1) writeFile(target, "");
            if (mode == 2) writeFile(target, "wrong header\n");
            if (mode == 3) writeFile(target, std::string(headers[kind]) + "\n");
            if (mode == 4) {
                std::string text = readFile(target);
                std::string transformed = "\xEF\xBB\xBF\r\n \t\r\n";
                for (char value : text) if (value != '\r') transformed += value == '\n' ? "\r\n\r\n" : std::string(1, value);
                while (!transformed.empty() && (transformed.back() == '\r' || transformed.back() == '\n')) transformed.pop_back();
                writeFile(target, transformed);
            }
            ExamList exams;
            StudentList students;
            LoadReport report;
            const Result result = fileio::loadAll(data.string(), exams, students, report);
            const std::string label = "file kind " + std::to_string(kind) + " mode " + std::to_string(mode);
            expect(result == (mode < 3 ? Result::FileError : Result::Ok), label);
            if (mode < 3) expect(report.scoreCount == 0, "file failure stops score loading");
            if (mode == 4) expect(report.examCount == 3 && report.studentCount == 6
                                  && report.scoreCount == 13 && report.skippedCount == 0, "BOM CRLF blank EOF counts");
            if (mode == 3) {
                expect((kind != 0 || report.examCount == 0) && (kind != 1 || report.studentCount == 0)
                       && (kind != 2 || report.scoreCount == 0), "header-only zero count");
            }
        }
    }
    const fs::path data = copyData(project / "data");
    ExamList exams;
    StudentList students;
    LoadReport report;
    expect(fileio::loadExams((data / "exams.txt").string(), exams, report) == Result::Ok, "single loadExams");
    expect(fileio::loadStudents((data / "students.txt").string(), students, report) == Result::Ok, "single loadStudents");
    expect(fileio::loadScores((data / "scores.txt").string(), exams, students, report) == Result::Ok, "single loadScores");
    expect(report.examCount == 3 && report.studentCount == 6 && report.scoreCount == 13, "single loads accumulate report");
    expect(fileio::loadStudents((data / "students.txt").string(), students, report) == Result::Ok
           && report.skippedCount == 6 && students.size() == 6, "single reload rejects duplicate rows");
}

void testDates() {
    const fs::path data = copyData(project / "data");
    std::string rows = std::string(headers[0]) + "\n";
    const char* const dates[] = {"2024-02-29", "2000-02-29", "1900-02-29", "2026-04-31", "0000-01-01", "2026-12-31"};
    for (int i = 0; i < 6; ++i) {
        rows += "E" + std::to_string(i) + "|测试|" + dates[i] + "|";
        for (int subject = 0; subject < SUBJECT_COUNT; ++subject) {
            if (subject) rows += ';';
            rows += std::string(SUBJECT_NAMES[subject]) + ":100";
        }
        rows += '\n';
    }
    writeFile(data / "exams.txt", rows);
    ExamList exams;
    LoadReport report;
    expect(fileio::loadExams((data / "exams.txt").string(), exams, report) == Result::Ok, "date fixture loaded");
    expect(report.examCount == 3 && report.skippedCount == 3, "leap century and real month dates");
}

void testSaveFailures() {
    const fs::path data = copyData(project / "data");
    ExamList exams;
    StudentList students;
    LoadReport report;
    expect(fileio::loadAll(data.string(), exams, students, report) == Result::Ok, "failure fixture loads");
    std::string before[3];
    snapshot(data, before);
    ScoreNode* score = students.find("20230101")->scores.find("E01");
    const double original = score->score[0];
    const double invalidValues[] = {-1, 151, 80.555, std::numeric_limits<double>::infinity(),
                                     std::numeric_limits<double>::quiet_NaN()};
    for (double value : invalidValues) {
        score->score[0] = value;
        expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "invalid memory score refused");
        expectSnapshot(data, before, "invalid score original files preserved");
    }
    score->score[0] = original;
    students.find("20230101")->name = "分隔|符";
    expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "invalid text refused");
    students.find("20230101")->name = "张三";
    const std::string originalExam = score->examId;
    score->examId = "UNKNOWN";
    expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "invalid reference refused");
    score->examId = originalExam;
    expectSnapshot(data, before, "invalid memory original files preserved");
    expect(!fs::exists(data / ".fileio-pending"), "invalid memory creates no pending marker");
    expect(fileio::saveAll((data / "missing").string(), exams, students) == Result::FileError, "missing target directory refused");
    fs::create_directory(data / ".fileio-pending");
    expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "pending blocks save");
    ExamList blockedExams;
    StudentList blockedStudents;
    LoadReport blockedReport;
    expect(fileio::loadAll(data.string(), blockedExams, blockedStudents, blockedReport) == Result::FileError
           && blockedStudents.size() == 0, "pending blocks load before changes");
    fs::remove(data / ".fileio-pending");
    fs::remove(data / "scores.txt");
    fs::create_directory(data / "scores.txt");
    expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "directory replacing score file refused");
    expect(readFile(data / "exams.txt") == before[0] && readFile(data / "students.txt") == before[1], "preparation failure preserves earlier files");
    expect(!fs::exists(data / ".fileio-pending"), "preparation failure releases marker");
}

void testLockedThirdFile() {
#ifdef _WIN32
    const fs::path data = copyData(project / "data");
    ExamList exams;
    StudentList students;
    LoadReport report;
    expect(fileio::loadAll(data.string(), exams, students, report) == Result::Ok, "locked fixture loads");
    std::string before[3];
    snapshot(data, before);
    students.find("20230101")->name = "内存新值";
    HANDLE handle = CreateFileW((data / "scores.txt").c_str(), GENERIC_READ, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot create test lock");
    const Result result = fileio::saveAll(data.string(), exams, students);
    CloseHandle(handle);
    expect(result == Result::FileError, "locked third replacement fails");
    expectSnapshot(data, before, "rollback restores all original bytes");
    expect(fs::exists(data / ".fileio-pending" / "batch.txt"), "uncertain rollback retains marker");
    for (int i = 0; i < 3; ++i) {
        expect(readFile(data / ".fileio-backup-1" / fileNames[i]) == before[i], "locked save backup has original bytes");
    }
    expect(fileio::saveAll(data.string(), exams, students) == Result::FileError, "pending blocks blind retry");
    // Test files have just been compared against all original bytes.
    fs::remove(data / ".fileio-pending" / "batch.txt");
    fs::remove(data / ".fileio-pending");
    expect(fileio::saveAll(data.string(), exams, students) == Result::Ok, "verified recovery then retry succeeds");
    expect(fs::is_directory(data / ".fileio-backup-2"), "recovery retry retains earlier backup");
#else
    std::cout << "SKIP Windows file sharing lock check\n";
#endif
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: b-m2-tests project-directory empty-test-directory\n";
        return 2;
    }
    try {
        project = fs::absolute(argv[1]);
        working = fs::absolute(argv[2]);
        fs::create_directories(working);
        if (!fs::is_empty(working)) throw std::runtime_error("Test directory must be empty");
        testNormalAndRoundTrip();
        testInvalidFixtures();
        testFileBoundaries();
        testDates();
        testSaveFailures();
        testLockedThirdFile();
    } catch (const std::exception& error) {
        std::cerr << "ERROR " << error.what() << '\n';
        return 2;
    }
    std::cout << "B M2 checks " << checks << ", failures " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
