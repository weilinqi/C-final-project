#include "ui_input.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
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

bool parseScore(const std::string& text, double& value) {
    std::size_t index = 0;
    int whole = 0;
    while (index < text.size() && text[index] >= '0' && text[index] <= '9') {
        whole = whole * 10 + (text[index] - '0');
        if (whole > 1000) {
            return false;
        }
        ++index;
    }
    if (index == 0) {
        return false;
    }
    int cents = 0;
    if (index < text.size()) {
        if (text[index] != '.' || text.size() - index < 2 || text.size() - index > 3) {
            return false;
        }
        ++index;
        int place = 10;
        while (index < text.size()) {
            if (text[index] < '0' || text[index] > '9') {
                return false;
            }
            cents += (text[index] - '0') * place;
            place /= 10;
            ++index;
        }
    }
    value = whole + cents / 100.0;
    return value <= 1000;
}

}

namespace ui {

int readInt(const std::string& prompt, int minValue, int maxValue) {
    if (minValue > maxValue) {
        throw std::invalid_argument("readInt minimum exceeds maximum");
    }
    while (true) {
        const std::string line = readLine(prompt, false);
        try {
            std::size_t consumed = 0;
            int value = std::stoi(line, &consumed);
            if (consumed == line.size() && value >= minValue && value <= maxValue) {
                return value;
            }
        } catch (const std::invalid_argument&) {
            // 非法整数继续提示。
        } catch (const std::out_of_range&) {
            // 超出 int 范围的整数继续提示。
        }
        std::cout << "输入无效，请输入 " << minValue << " 到 " << maxValue << " 之间的整数。\n";
    }
}

std::string readLine(const std::string& prompt, bool allowEmpty) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            throw InputEnded();
        }

        line = trim(line);
        if (allowEmpty || !line.empty()) {
            return line;
        }
        std::cout << "输入不能为空，请重新输入。\n";
    }
}

bool readScore(const std::string& prompt, double fullScore, double& score) {
    if (!std::isfinite(fullScore) || fullScore <= 0 || fullScore > 1000) {
        throw std::invalid_argument("readScore requires a full score in (0,1000]");
    }
    while (true) {
        const std::string text = readLine(prompt, false);
        if (text == "-") {
            score = 0.0;
            return false;
        }
        double value = 0.0;
        if (parseScore(text, value) && value <= fullScore) {
            score = value;
            return true;
        }
        std::cout << "输入无效，请输入 0 到 " << fullScore
                  << " 的成绩（最多两位小数），或输入 - 表示缺考。\n";
    }
}

void pauseScreen() {
    readLine("按回车键继续...", true);
}

}
