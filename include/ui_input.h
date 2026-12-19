#pragma once

#include <exception>
#include <string>

namespace ui {

// 输入流结束或读取失败时向入口报告，供菜单中的逐项输入统一退出。
class InputEnded final : public std::exception {
public:
    const char* what() const noexcept override { return "Console input ended"; }
};

// 读取指定范围内的整数；非法输入时重新提示。
// 范围无效时抛出 std::invalid_argument，输入结束时抛出 InputEnded。
int readInt(const std::string& prompt, int minValue, int maxValue);

// 读取一行文本；allowEmpty 为 false 时拒绝空输入。
// 输入结束时抛出 InputEnded，空字符串仍只表示用户主动输入空行。
std::string readLine(const std::string& prompt, bool allowEmpty);

// 读取 0 到 fullScore 的成绩，最多两位小数。有效零分返回 true。
// 输入 - 时将 score 置为 0 并返回 false，表示缺考。
// fullScore 必须是 (0,1000] 内的有限数，输入结束时抛出 InputEnded。
bool readScore(const std::string& prompt, double fullScore, double& score);

// 暂停并等待用户继续。
void pauseScreen();

}
