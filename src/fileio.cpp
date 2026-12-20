#include "fileio.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <system_error>

namespace {
namespace fs = std::filesystem;
const char* const headers[] = {
    "考试编号|考试名称|日期|九科满分",
    "学号|姓名|班级",
    "学号|考试编号|语文|数学|英语|物理|化学|政治|历史|地理|生物"
};
const char* const names[] = {"exams.txt", "students.txt", "scores.txt"};
std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t") - a + 1);
}
int splitTo(const std::string& line, char delimiter, std::string out[], int maxOut) {
    int n = 0;
    std::size_t start = 0;
    for (;;) {
        if (n == maxOut) return -1;
        const auto end = line.find(delimiter, start);
        out[n++] = trim(line.substr(start, end == std::string::npos ? end : end - start));
        if (end == std::string::npos) return n;
        start = end + 1;
    }
}
bool digit(char c) { return c >= '0' && c <= '9'; }
bool idValid(const std::string& s, bool exam) {
    if (s.empty() || s.size() > 20) return false;
    for (char c : s) {
        if (digit(c)) continue;
        if (exam && ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')) continue;
        return false;
    }
    return true;
}
bool textValid(const std::string& s) {
    if (s.empty() || trim(s) != s) return false;
    for (unsigned char c : s) if (c < 32 || c == 127 || c == '|') return false;
    return true;
}
bool number(const std::string& s, double& value) {
    if (s.empty() || !digit(s[0])) return false;
    value = 0;
    std::size_t i = 0;
    while (i < s.size() && digit(s[i])) {
        value = value * 10 + (s[i++] - '0');
        if (value > 1000) return false;
    }
    if (i == s.size()) return true;
    if (s[i++] != '.' || i == s.size() || s.size() - i > 2) return false;
    double place = 0.1;
    while (i < s.size()) {
        if (!digit(s[i])) return false;
        value += (s[i++] - '0') * place;
        place *= 0.1;
    }
    return value <= 1000;
}
bool dateValid(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; ++i) if (i != 4 && i != 7 && !digit(s[i])) return false;
    const int y = (s[0]-'0')*1000 + (s[1]-'0')*100 + (s[2]-'0')*10 + s[3]-'0';
    const int m = (s[5]-'0')*10 + s[6]-'0', d = (s[8]-'0')*10 + s[9]-'0';
    if (y == 0 || m < 1 || m > 12) return false;
    int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)) days[1] = 29;
    return d >= 1 && d <= days[m-1];
}
// Strip BOM only at the start of the file; preserve exact nonblank header text.
bool readHeader(std::ifstream& in, int kind) {
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        first = false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        return line == headers[kind];
    }
    return false;
}
bool examRecord(const std::string f[], double full[], bool included[]) {
    if (!idValid(f[0], true) || !textValid(f[1]) || !dateValid(f[2])) return false;
    std::string parts[SUBJECT_COUNT];
    if (splitTo(f[3], ';', parts, SUBJECT_COUNT) != SUBJECT_COUNT) return false;
    bool any = false;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        std::string p[2];
        if (splitTo(parts[i], ':', p, 2) != 2 || p[0] != SUBJECT_NAMES[i]) return false;
        included[i] = p[1] != "-";
        full[i] = 0;
        if (included[i] && (!number(p[1], full[i]) || full[i] <= 0)) return false;
        any = any || included[i];
    }
    return any;
}
bool scoreRecord(const std::string f[], const ExamNode& exam, double scores[], bool has[], double& total) {
    total = 0;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        scores[i] = 0;
        has[i] = f[i+2] != "-";
        if (!exam.included[i] && has[i]) return false;
        if (has[i]) {
            if (!number(f[i+2], scores[i]) || scores[i] > exam.fullScore[i]) return false;
            total += scores[i];
        }
    }
    return true;
}
// Values must round-trip through the agreed two-decimal format without loss.
bool storedNumber(double x) {
    return std::isfinite(x) && x >= 0 && x <= 1000 &&
           std::fabs(x * 100 - std::round(x * 100)) < 0.000001;
}
bool memoryValid(const ExamList& exams, const StudentList& students) {
    for (const ExamNode* e = exams.head(); e; e = e->next) {
        if (!idValid(e->id, true) || !textValid(e->name) || !dateValid(e->date)) return false;
        bool any = false;
        for (int i=0; i<SUBJECT_COUNT; ++i) {
            if (!storedNumber(e->fullScore[i])) return false;
            if (e->included[i] ? e->fullScore[i] <= 0 : e->fullScore[i] != 0) return false;
            any = any || e->included[i];
        }
        if (!any) return false;
        for (const ExamNode* other=e->next; other; other=other->next) if (other->id == e->id) return false;
    }
    for (const StudentNode* s = students.head(); s; s = s->next) {
        if (!idValid(s->id, false) || !textValid(s->name) || !textValid(s->className)) return false;
        for (const StudentNode* other=s->next; other; other=other->next) if (other->id == s->id) return false;
        for (const ScoreNode* r=s->scores.head(); r; r=r->next) {
            const ExamNode* e=exams.find(r->examId);
            if (!e) return false;
            for (const ScoreNode* other=r->next; other; other=other->next) if (other->examId == r->examId) return false;
            for (int i=0; i<SUBJECT_COUNT; ++i) {
                if (!storedNumber(r->score[i])) return false;
                if (!r->hasScore[i] && r->score[i] != 0) return false;
                if (r->hasScore[i] && (!e->included[i] || r->score[i] > e->fullScore[i])) return false;
            }
        }
    }
    return true;
}
bool writeFile(const fs::path& path, int kind, const ExamList& exams, const StudentList& students) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(2) << headers[kind] << '\n';
    if (kind == 0) {
        for (const ExamNode* e=exams.head(); e; e=e->next) {
            out << e->id << '|' << e->name << '|' << e->date << '|';
            for (int i=0; i<SUBJECT_COUNT; ++i) {
                if (i) out << ';';
                out << SUBJECT_NAMES[i] << ':';
                if (e->included[i]) out << e->fullScore[i]; else out << '-';
            }
            out << '\n';
        }
    } else {
        for (const StudentNode* s=students.head(); s; s=s->next) {
            if (kind == 1) out << s->id << '|' << s->name << '|' << s->className << '\n';
            else for (const ScoreNode* r=s->scores.head(); r; r=r->next) {
                out << s->id << '|' << r->examId;
                for (int i=0; i<SUBJECT_COUNT; ++i) {
                    out << '|';
                    if (r->hasScore[i]) out << r->score[i]; else out << '-';
                }
                out << '\n';
            }
        }
    }
    out.close();
    return !out.fail();
}
} // namespace

namespace fileio {
Result loadExams(const std::string& path, ExamList& exams, LoadReport& report) {
    std::ifstream in(path, std::ios::binary);
    if (!in || !readHeader(in, 0)) return Result::FileError;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        std::string f[4]; double full[SUBJECT_COUNT] = {}; bool included[SUBJECT_COUNT] = {};
        if (splitTo(line, '|', f, 4) != 4 || !examRecord(f, full, included) || exams.find(f[0])) {
            ++report.skippedCount; continue;
        }
        if (exams.add(f[0], f[1], f[2], full, included)) ++report.examCount;
        else ++report.skippedCount;
    }
    return in.bad() || !in.eof() ? Result::FileError : Result::Ok;
}
Result loadStudents(const std::string& path, StudentList& students, LoadReport& report) {
    std::ifstream in(path, std::ios::binary);
    if (!in || !readHeader(in, 1)) return Result::FileError;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        std::string f[3];
        if (splitTo(line, '|', f, 3) != 3 || !idValid(f[0], false) || !textValid(f[1]) ||
            !textValid(f[2]) || students.find(f[0])) { ++report.skippedCount; continue; }
        if (students.add(f[0], f[1], f[2])) ++report.studentCount;
        else ++report.skippedCount;
    }
    return in.bad() || !in.eof() ? Result::FileError : Result::Ok;
}
Result loadScores(const std::string& path, const ExamList& exams, StudentList& students, LoadReport& report) {
    std::ifstream in(path, std::ios::binary);
    if (!in || !readHeader(in, 2)) return Result::FileError;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        std::string f[SUBJECT_COUNT+2];
        if (splitTo(line, '|', f, SUBJECT_COUNT+2) != SUBJECT_COUNT+2 ||
            !idValid(f[0], false) || !idValid(f[1], true)) { ++report.skippedCount; continue; }
        const ExamNode* e = exams.find(f[1]); StudentNode* s = students.find(f[0]);
        double scores[SUBJECT_COUNT] = {}, total = 0; bool has[SUBJECT_COUNT] = {};
        if (!e || !s || !scoreRecord(f, *e, scores, has, total) || s->scores.find(f[1])) {
            ++report.skippedCount; continue;
        }
        if (s->scores.add(f[1], scores, has, total)) ++report.scoreCount;
        else ++report.skippedCount;
    }
    return in.bad() || !in.eof() ? Result::FileError : Result::Ok;
}
Result loadAll(const std::string& dataDir, ExamList& exams, StudentList& students, LoadReport& report) {
    report = LoadReport{};
    const fs::path dir(dataDir);
    // Never silently mix a new dataset into existing lists.
    if (exams.size() != 0 || students.size() != 0) return Result::FileError;
    std::error_code ec;
    if (fs::exists(dir / ".fileio-pending", ec) || ec) return Result::FileError;
    if (loadExams((dir/names[0]).string(), exams, report) != Result::Ok) return Result::FileError;
    if (loadStudents((dir/names[1]).string(), students, report) != Result::Ok) return Result::FileError;
    return loadScores((dir/names[2]).string(), exams, students, report);
}
Result saveAll(const std::string& dataDir, const ExamList& exams, const StudentList& students) {
    if (!memoryValid(exams, students)) return Result::FileError;
    const fs::path dir(dataDir), pending = dir / ".fileio-pending";
    std::error_code ec;
    if (!fs::is_directory(dir, ec) || ec || !fs::create_directory(pending, ec) || ec) return Result::FileError;
    // Unique backup batches; never overwrite a previous backup.
    fs::path backup;
    bool made = false;
    for (int i=1; i<=100000; ++i) {
        backup = dir / (".fileio-backup-" + std::to_string(i));
        if (fs::create_directory(backup, ec)) { made = true; break; }
        if (ec) break;
    }
    if (!made) { fs::remove(pending, ec); return Result::FileError; }
    {
        std::ofstream marker(pending / "batch.txt");
        marker << backup.filename().string() << '\n'; marker.close();
        if (marker.fail()) {
            std::error_code cleanup;
            fs::remove(pending / "batch.txt", cleanup);
            cleanup.clear(); fs::remove(pending, cleanup);
            cleanup.clear(); fs::remove(backup, cleanup);
            return Result::FileError;
        }
    }
    bool existed[3] = {}, touched[3] = {};
    bool ready = true;
    for (int i=0; i<3 && ready; ++i) {
        const fs::path original = dir/names[i];
        const auto status = fs::symlink_status(original, ec);
        if (ec == std::errc::no_such_file_or_directory) ec.clear();
        if (ec) { ready = false; break; }
        existed[i] = fs::exists(status);
        // Do not replace directories, links or device files.
        if (existed[i] && !fs::is_regular_file(status)) { ready = false; break; }
        if (!writeFile(backup/(std::string(names[i])+".tmp"), i, exams, students)) { ready = false; break; }
        if (existed[i] && !fs::copy_file(original, backup/names[i], fs::copy_options::none, ec)) ready = false;
        if (ec) ready = false;
    }
    bool success = ready;
    if (ready) for (int i=0; i<3; ++i) {
        touched[i] = true;
        if (existed[i]) { fs::remove(dir/names[i], ec); if (ec) { success = false; break; } }
        fs::rename(backup/(std::string(names[i])+".tmp"), dir/names[i], ec);
        if (ec) { success = false; break; }
    }
    bool recovered = true;
    if (!success) for (int i=0; i<3; ++i) if (touched[i]) {
        ec.clear();
        if (existed[i]) fs::copy_file(backup/names[i], dir/names[i], fs::copy_options::overwrite_existing, ec);
        else fs::remove(dir/names[i], ec);
        if (ec) recovered = false;
    }
    if (recovered) {
        fs::remove(pending/"batch.txt", ec);
        if (ec) return Result::FileError;
        fs::remove(pending, ec);
        if (ec) return Result::FileError;
    }
    return success ? Result::Ok : Result::FileError;
}
} // namespace fileio
