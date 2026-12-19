#pragma once

#include <string>

// 九科顺序固定，所有成绩数组和满分数组都使用该下标顺序。
constexpr int SUBJECT_COUNT = 9;
constexpr int ALL_SUBJECTS = -1;

enum SubjectIndex {
    SUB_CHINESE = 0,
    SUB_MATH,
    SUB_ENGLISH,
    SUB_PHYSICS,
    SUB_CHEMISTRY,
    SUB_POLITICS,
    SUB_HISTORY,
    SUB_GEOGRAPHY,
    SUB_BIOLOGY
};

inline const char* const SUBJECT_NAMES[SUBJECT_COUNT] = {
    "语文", "数学", "英语", "物理", "化学",
    "政治", "历史", "地理", "生物"
};

enum class Result {
    Ok,
    NotFound,
    DupId,
    Invalid,
    FileError
};