#include <iostream>

#include "fileio.h"
#include "ui.h"

namespace {

enum class SaveOutcome { Saved, Cancelled, Failed };

// 手动保存和退出保存共用加载状态、用户目录和跳过记录确认。
SaveOutcome saveData(const std::string& dataDir,
                     const ExamList& exams,
                     const StudentList& students,
                     bool canSave,
                     bool& confirmationNeeded) {
    if (!canSave) {
        std::cout << "初始数据加载失败，保存已禁用，请修复数据后重新运行。\n";
        return SaveOutcome::Failed;
    }

    if (confirmationNeeded) {
        std::cout << "加载时跳过了非法记录，保存会覆盖原数据文件。\n";
        try {
            if (ui::readLine("确认保存？输入 YES 继续：", true) != "YES") {
                std::cout << "已取消保存。\n";
                return SaveOutcome::Cancelled;
            }
        } catch (const ui::InputEnded&) {
            std::cout << "输入已结束，本次保存已取消。\n";
            return SaveOutcome::Cancelled;
        }
    }

    if (fileio::saveAll(dataDir, exams, students) != Result::Ok) {
        std::cout << "数据保存失败，请检查目录、文件权限及备份状态。\n";
        return SaveOutcome::Failed;
    }

    confirmationNeeded = false;
    std::cout << "数据保存成功，目录为 " << dataDir << "。\n";
    return SaveOutcome::Saved;
}

} // namespace

int main() {
    std::string dataDir;
    try {
        dataDir = ui::readLine("请输入数据目录（直接回车使用 data）：", true);
    } catch (const ui::InputEnded&) {
        std::cout << "输入已结束，程序退出。\n";
        return 0;
    }
    if (dataDir.empty()) {
        dataDir = "data";
    }

    ExamList exams;
    StudentList students;
    LoadReport report;

    const Result loadResult = fileio::loadAll(dataDir, exams, students, report);
    const bool canSave = (loadResult == Result::Ok);
    bool confirmationNeeded = (report.skippedCount > 0);
    if (canSave) {
        std::cout << "加载完成：考试 " << report.examCount
                  << " 场，学生 " << report.studentCount
                  << " 人，成绩 " << report.scoreCount
                  << " 条，跳过 " << report.skippedCount << " 条。\n";
    } else {
        std::cout << "数据加载失败，当前内存可能只有部分数据，保存已禁用。\n";
    }

    try {
        bool running = true;
        while (running) {
            ui::showMainMenu();
            const int choice = ui::readInt("请选择功能：", 0, 9);
            if (choice == 0) {
                break;
            }
            if (choice == 9) {
                saveData(dataDir, exams, students, canSave, confirmationNeeded);
            } else {
                running = ui::handleMenuChoice(choice, exams, students);
            }
        }
    } catch (const ui::InputEnded&) {
        std::cout << "输入已结束，进入退出保存流程。\n";
    }

    const SaveOutcome outcome = saveData(dataDir, exams, students, canSave, confirmationNeeded);
    return outcome == SaveOutcome::Failed ? 1 : 0;
}
