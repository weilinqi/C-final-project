#include "ui_input.h"

#include <iostream>
#include <string>

namespace {

std::string trim(const std::string& text) {
    std::string result = text;
    while (!result.empty() &&
           (result.front() == ' ' || result.front() == '\t' || result.front() == '\r')) {
        result.erase(result.begin());
    }
    while (!result.empty() &&
           (result.back() == ' ' || result.back() == '\t' || result.back() == '\r')) {
        result.pop_back();
    }
    return result;
}

}

namespace ui {

int readInt(const std::string& prompt, int minValue, int maxValue) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return minValue;
        }

        line = trim(line);
        try {
            std::size_t consumed = 0;
            int value = std::stoi(line, &consumed);
            if (consumed == line.size() && value >= minValue && value <= maxValue) {
                return value;
            }
        } catch (...) {
            // 非法整数继续提示。
        }
        std::cout << "输入无效，请输入 " << minValue << " 到 " << maxValue << " 之间的整数。\n";
    }
}

std::string readLine(const std::string& prompt, bool allowEmpty) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return std::string();
        }

        line = trim(line);
        if (allowEmpty || !line.empty()) {
            return line;
        }
        std::cout << "输入不能为空，请重新输入。\n";
    }
}

void pauseScreen() {
    std::cout << "按回车键继续...";
    std::string ignored;
    std::getline(std::cin, ignored);
}

}
