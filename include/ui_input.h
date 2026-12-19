#pragma once

#include <string>

namespace ui {

// 读取指定范围内的整数；非法输入时重新提示。
int readInt(const std::string& prompt, int minValue, int maxValue);

// 读取一行文本；allowEmpty 为 false 时拒绝空输入。
std::string readLine(const std::string& prompt, bool allowEmpty);

// 暂停并等待用户继续。
void pauseScreen();

}
