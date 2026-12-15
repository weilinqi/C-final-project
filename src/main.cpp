#include <iostream>

#include "fileio.h"
#include "ui.h"

int main() {
    std::string dataDir = ui::readLine("请输入数据目录（直接回车使用 data）：", true);
    if (dataDir.empty()) {
        dataDir = "data";
    }

    ExamList exams;
    StudentList students;
    LoadReport report;

    Result loadResult = fileio::loadAll(dataDir, exams, students, report);
    const bool canSave = (loadResult == Result::Ok);
    if (!canSave) {
        std::cout << "数据加载失败，程序将使用当前内存数据继续，退出时不会自动保存。\n";
    } else {
        std::cout << "加载完成：考试 " << report.examCount
                  << " 场，学生 " << report.studentCount
                  << " 人，成绩 " << report.scoreCount
                  << " 条，跳过 " << report.skippedCount << " 条。\n";
    }

    bool running = true;
    while (running) {
        ui::showMainMenu();
        int choice = ui::readInt("请选择功能：", 0, 99);
        running = ui::handleMenuChoice(choice, exams, students);
    }

    if (!canSave) {
        std::cout << "本次运行未自动保存，避免覆盖加载失败的数据文件。\n";
        return 1;
    }

    if (report.skippedCount > 0) {
        std::cout << "加载时跳过了 " << report.skippedCount
                  << " 条记录。保存会覆盖原数据文件。\n";
        const std::string answer = ui::readLine("确认保存？输入 YES 继续：", true);
        if (answer != "YES") {
            std::cout << "已取消保存。\n";
            return 0;
        }
    }

    Result saveResult = fileio::saveAll(dataDir, exams, students);
    if (saveResult == Result::Ok) {
        std::cout << "数据保存成功。\n";
        return 0;
    }

    std::cout << "数据保存失败。\n";
    return 1;
}
