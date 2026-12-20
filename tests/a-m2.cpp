#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

#include "fileio.h"
#include "list.h"
#include "ui.h"

// tools/test-a-m2.ps1 将真实入口改名后链接，B/C 依赖由下方测试替身提供。
int scoreMain();

namespace {

int checks = 0;
int failures = 0;

void expect(bool condition, const char* name) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL " << name << '\n';
    }
}

bool byId(const StudentNode& left, const StudentNode& right) {
    return left.id < right.id;
}

bool validChain(const StudentList& students) {
    const StudentNode* slow = students.head();
    const StudentNode* fast = students.head();
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) {
            return false;
        }
    }
    int count = 0;
    for (const StudentNode* node = students.head(); node != nullptr; node = node->next) {
        ++count;
    }
    return count == students.size();
}

std::string studentOrder(const StudentList& students) {
    std::string result;
    for (const StudentNode* node = students.head(); node != nullptr; node = node->next) {
        result += node->id + " ";
    }
    return result;
}

void testScoreList() {
    ScoreList scores;
    double values[SUBJECT_COUNT] = {0.0, 85.25};
    bool present[SUBJECT_COUNT] = {true, true};
    expect(scores.size() == 0 && scores.head() == nullptr, "score empty");
    expect(!scores.remove("missing"), "score remove missing");
    expect(scores.add("E1", values, present, 85.25), "score add first");
    expect(!scores.add("E1", values, present, 85.25), "score duplicate");
    expect(scores.find("E1")->hasScore[0] && scores.find("E1")->score[0] == 0,
           "score valid zero");
    expect(!scores.find("E1")->hasScore[2] && scores.find("E1")->score[2] == 0,
           "score absence distinct");
    expect(scores.remove("E1") && scores.size() == 0, "score delete only");
    expect(scores.add("E2", values, present, 85.25), "score add after delete only");
    scores.add("E3", values, present, 85.25);
    scores.add("E4", values, present, 85.25);
    expect(scores.remove("E3"), "score delete middle");
    expect(scores.remove("E4"), "score delete tail");
    expect(scores.add("E5", values, present, 85.25) && scores.find("E5") != nullptr,
           "score add after delete tail");
    scores.clear();
    scores.clear();
    expect(scores.size() == 0 && scores.head() == nullptr, "score clear twice");
    expect(scores.add("E6", values, present, 85.25), "score add after clear");
}

void testExamList() {
    ExamList exams;
    double full[SUBJECT_COUNT] = {150};
    bool included[SUBJECT_COUNT] = {true};
    expect(exams.size() == 0 && exams.head() == nullptr, "exam empty");
    expect(!exams.remove("missing"), "exam remove missing");
    expect(exams.add("E1", "期中", "2026-12-01", full, included), "exam add");
    expect(!exams.add("E1", "重复", "2026-12-01", full, included), "exam duplicate");
    expect(exams.find("E1")->fullScore[0] == 150, "exam configuration");
    exams.add("E2", "期末", "2026-12-02", full, included);
    exams.add("E3", "模拟", "2026-12-03", full, included);
    expect(exams.remove("E2"), "exam delete middle");
    expect(exams.remove("E3"), "exam delete tail");
    expect(exams.add("E4", "补考", "2026-12-04", full, included), "exam append after tail");
    expect(exams.head()->next->id == "E4", "exam tail reachable");
    expect(exams.remove("E1"), "exam delete first");
    expect(exams.remove("E4") && exams.head() == nullptr, "exam delete last");
    exams.clear();
    expect(exams.add("E5", "测试", "2026-12-05", full, included), "exam add after clear");
}

void testStudentList() {
    StudentList students;
    students.sort(byId);
    expect(validChain(students) && students.head() == nullptr, "sort empty");
    expect(students.add("3", "同名", "A"), "student add");
    expect(!students.add("3", "重复", "A"), "student duplicate");
    students.sort(byId);
    expect(studentOrder(students) == "3 ", "sort single");
    students.add("2", "同名", "B");
    students.add("1", "甲", "A");
    StudentNode* original = students.find("3");
    double values[SUBJECT_COUNT] = {80.5};
    bool present[SUBJECT_COUNT] = {true};
    original->scores.add("E1", values, present, 80.5);
    ScoreNode* originalScore = original->scores.find("E1");
    students.sort(byId);
    expect(studentOrder(students) == "1 2 3 ", "sort ascending");
    expect(students.find("3") == original && original->scores.find("E1") == originalScore,
           "sort preserves student and scores identity");
    expect(students.add("4", "乙", "B") && studentOrder(students) == "1 2 3 4 ",
           "append after ascending sort");
    students.sort([](const StudentNode& left, const StudentNode& right) {
        return left.id > right.id;
    });
    expect(studentOrder(students) == "4 3 2 1 ", "sort descending");
    expect(students.add("5", "丙", "A") && studentOrder(students) == "4 3 2 1 5 ",
           "append after moving old tail");
    expect(students.remove("5") && students.remove("1"), "delete tail after sorting");
    students.sort([](const StudentNode&, const StudentNode&) { return false; });
    expect(studentOrder(students) == "4 3 2 ", "stable equivalent keys");
    expect(students.remove("4") && students.remove("3"), "delete first with scores");
    expect(students.size() == 1 && students.head()->id == "2", "other student retained");
    expect(students.remove("2") && students.head() == nullptr, "delete only student");
    expect(students.add("6", "丁", "A") && validChain(students), "append after deleting only");
    students.clear();
    students.clear();
    expect(students.size() == 0 && students.head() == nullptr, "student clear twice");
    students.add("3", "同名", "A");
    students.add("1", "甲", "A");
    students.add("2", "同名", "A");
    students.sort([](const StudentNode& left, const StudentNode& right) {
        return left.name < right.name;
    });
    const std::string order = studentOrder(students);
    expect(order.find("3 ") < order.find("2 "), "equal names keep original order");
    bool emptyComparatorRejected = false;
    try {
        students.sort({});
    } catch (const std::invalid_argument&) {
        emptyComparatorRejected = true;
    }
    expect(emptyComparatorRejected && validChain(students), "empty comparator rejected");
    int comparisons = 0;
    try {
        students.sort([&comparisons](const StudentNode& left, const StudentNode& right) {
            if (++comparisons == 2) {
                throw std::runtime_error("test comparator");
            }
            return left.id > right.id;
        });
    } catch (const std::runtime_error&) {
        // 部分前缀允许重排，所有结点与尾指针仍须有效。
    }
    expect(validChain(students) && students.size() == 3, "throwing comparator retains nodes");
    students.add("9", "尾", "A");
    expect(validChain(students) && students.find("9") != nullptr, "append after comparator failure");
    students.sort(byId);
    students.sort(byId);
    expect(studentOrder(students) == "1 2 3 9 " && validChain(students), "repeat sort");
}

class ConsoleSession {
public:
    explicit ConsoleSession(const std::string& input)
        : input_(input), oldInput_(std::cin.rdbuf()), oldOutput_(std::cout.rdbuf()),
          oldState_(std::cin.rdstate()) {
        std::cin.clear();
        std::cin.rdbuf(input_.rdbuf());
        std::cout.rdbuf(output_.rdbuf());
    }
    ~ConsoleSession() {
        std::cin.rdbuf(oldInput_);
        std::cin.clear(oldState_);
        std::cout.rdbuf(oldOutput_);
    }
    std::string output() const { return output_.str(); }

private:
    std::istringstream input_;
    std::ostringstream output_;
    std::streambuf* oldInput_;
    std::streambuf* oldOutput_;
    std::ios::iostate oldState_;
};

void testInput() {
    {
        ConsoleSession session("abc\n999999999999999999999999\n5x\n-1\n10\n\n 3 \r\n0\n9\n");
        expect(ui::readInt("", 0, 9) == 3, "integer retries invalid inputs");
        expect(ui::readInt("", 0, 9) == 0, "integer minimum");
        expect(ui::readInt("", 0, 9) == 9, "integer maximum");
    }
    {
        ConsoleSession session(" \t\r\n  张 三  \r\n\n85.25\n-\n");
        expect(ui::readLine("", false) == "张 三", "text trim and nonempty retry");
        expect(ui::readLine("", true).empty(), "explicit empty text");
        expect(ui::readLine("", false) == "85.25", "decimal text retained for C");
        expect(ui::readLine("", false) == "-", "absence text retained for C");
    }
    {
        ConsoleSession session("");
        bool threw = false;
        try { ui::readLine("", true); } catch (const ui::InputEnded&) { threw = true; }
        expect(threw && std::cin.eof(), "text EOF is explicit and stream retained");
        threw = false;
        try { ui::readInt("", 0, 9); } catch (const ui::InputEnded&) { threw = true; }
        expect(threw, "integer EOF propagates");
        threw = false;
        try { ui::pauseScreen(); } catch (const ui::InputEnded&) { threw = true; }
        expect(threw, "pause EOF propagates");
    }
    {
        ConsoleSession session("5\n");
        bool threw = false;
        try { ui::readInt("", 9, 0); } catch (const std::invalid_argument&) { threw = true; }
        expect(threw, "invalid integer bounds");
        expect(ui::readInt("", 0, 9) == 5, "invalid bounds consume no input");
    }
    {
        ConsoleSession session("NaN\ninf\n1e2\n+1\n-1\n.5\n1.\n85.251\n151\n85.25\n0\n-\n150\n80.5\n");
        double score = -1;
        expect(ui::readScore("", 150, score) && score == 85.25, "score rejects invalid and reads decimals");
        expect(ui::readScore("", 150, score) && score == 0, "score zero is present");
        expect(!ui::readScore("", 150, score) && score == 0, "score absence is explicit");
        expect(ui::readScore("", 150, score) && score == 150, "score full mark");
        expect(ui::readScore("", 150, score) && score == 80.5, "score one decimal");
        bool threw = false;
        score = 42;
        try { ui::readScore("", 150, score); } catch (const ui::InputEnded&) { threw = true; }
        expect(threw && score == 42, "score EOF retains caller value");
    }
    {
        ConsoleSession session("1000.01\n1000\n");
        double score = 0;
        expect(ui::readScore("", 1000, score) && score == 1000, "score upper bound");
    }
    {
        ConsoleSession session("1.00\n1.01\n");
        double score = 0;
        expect(ui::readScore("", 1.01, score) && score == 1, "score below fractional maximum");
        expect(ui::readScore("", 1.01, score) && score == 1.01, "score fractional maximum");
    }
    {
        ConsoleSession session("5\n");
        const double invalidFull[] = {0, -1, 1001, std::numeric_limits<double>::infinity(),
                                      std::numeric_limits<double>::quiet_NaN()};
        int rejected = 0;
        double score = 42;
        for (double full : invalidFull) {
            try { ui::readScore("", full, score); } catch (const std::invalid_argument&) { ++rejected; }
        }
        expect(rejected == 5 && score == 42, "score invalid full marks rejected");
        expect(ui::readScore("", 10, score) && score == 5, "invalid full mark consumes no input");
    }
}

enum class LoadMode { Normal, Skipped, Failed };
LoadMode loadMode = LoadMode::Normal;
Result savedResult = Result::Ok;
int saveCalls = 0;
int menuCalls = 0;
int savedStudents = 0;
std::string loadedDirectory;
std::string savedDirectory;

int runApplication(const std::string& input, LoadMode mode = LoadMode::Normal,
                   Result saveResult = Result::Ok) {
    loadMode = mode;
    savedResult = saveResult;
    saveCalls = 0;
    menuCalls = 0;
    savedStudents = 0;
    loadedDirectory.clear();
    savedDirectory.clear();
    ConsoleSession session(input);
    return scoreMain();
}

void testMain() {
    expect(runApplication("") == 0 && loadedDirectory.empty(), "EOF before directory exits");
    expect(runApplication("\n0\n") == 0 && loadedDirectory == "data" && saveCalls == 1,
           "default data directory and normal exit");
    expect(runApplication("自选目录\n9\n0\n") == 0 && saveCalls == 2 && menuCalls == 0,
           "manual save handled by main");
    expect(savedDirectory == "自选目录" && loadedDirectory == savedDirectory,
           "manual and exit save use chosen directory");
    expect(runApplication("data\nabc\n99\n9\n0\n") == 0 && saveCalls == 2,
           "main menu retries text and out of range");
    expect(runApplication("data\n8\n") == 0 && menuCalls == 1 && saveCalls == 1,
           "menu false return exits");
    expect(runApplication("data\n") == 0 && saveCalls == 1, "menu EOF exits once");
    expect(runApplication("data\n1\n新学生\n") == 0 && savedStudents == 1,
           "submenu EOF unwinds before partial mutation");
    expect(runApplication("data\n9\n0\n", LoadMode::Failed) == 1 && saveCalls == 0,
           "failed load disables both saves");
    expect(runApplication("data\n0\nNO\n", LoadMode::Skipped) == 0 && saveCalls == 0,
           "skipped load declined save");
    expect(runApplication("data\n0\n", LoadMode::Skipped) == 0 && saveCalls == 0,
           "skipped load confirmation EOF cancels");
    expect(runApplication("data\n0\nYES\n", LoadMode::Skipped) == 0 && saveCalls == 1,
           "skipped load explicit confirmation saves");
    expect(runApplication("data\n9\nYES\n0\n", LoadMode::Skipped) == 0 && saveCalls == 2,
           "confirmed successful save needs one confirmation");
    expect(runApplication("data\n9\nNO\n0\nYES\n", LoadMode::Skipped) == 0 && saveCalls == 1,
           "cancel manual save can confirm on exit");
    expect(runApplication("data\n0\n", LoadMode::Normal, Result::FileError) == 1,
           "save failure produces failure exit");
    expect(runApplication("data\n9\nYES\n0\n", LoadMode::Skipped, Result::FileError) == 0
               && saveCalls == 1,
           "failed save retains confirmation requirement");
}

} // namespace

// 仅用于 A 入口测试的依赖替身，真实 B/C 实现到位后另做全项目集成。
namespace fileio {
Result loadAll(const std::string& path, ExamList&, StudentList& students, LoadReport& report) {
    loadedDirectory = path;
    students.add("100", "原学生", "A");
    report.studentCount = 1;
    report.skippedCount = loadMode == LoadMode::Skipped ? 1 : 0;
    return loadMode == LoadMode::Failed ? Result::FileError : Result::Ok;
}
Result saveAll(const std::string& path, const ExamList&, const StudentList& students) {
    ++saveCalls;
    savedDirectory = path;
    savedStudents = students.size();
    return savedResult;
}
} // namespace fileio

namespace ui {
void showMainMenu() { std::cout << "[test menu]\n"; }
bool handleMenuChoice(int choice, ExamList&, StudentList& students) {
    ++menuCalls;
    if (choice == 1) {
        const std::string name = readLine("name", false);
        const std::string className = readLine("class", false);
        students.add("200", name, className);
    }
    return choice != 8;
}
} // namespace ui

int main() {
    testScoreList();
    testExamList();
    testStudentList();
    testInput();
    testMain();
    std::cout << "A M2 checks " << checks << ", failures " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
