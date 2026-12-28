#include "service_query.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>


// ============================================================
// 学生成绩管理系统 —— 查询、增删改、排序、排名业务实现（C 张梓玥）
//
// 说明：
//  1. 所有数据通过参数传入，不直接读写文件
//  2. 内部辅助函数放在匿名命名空间，不对外暴露。
//  3. 排序调用 A 提供的 StudentList::sort(比较器)，不重排指针。
// ============================================================

namespace
{

    // ---------- 内部辅助函数 ----------

    // 打印某个学生的基本信息和全部成绩
    void printStudent(const StudentNode& student,
        const ExamList& exams)
    {
        std::cout << "  学号：" << student.id
            << "  姓名：" << student.name
            << "  班级：" << student.className << "\n";

        if (student.scores.size() == 0)
        {
            std::cout << "该生该场暂无成绩记录。\n";
            return;
        }
        for (const ScoreNode* s = student.scores.head(); s != nullptr; s = s->next)
        {
            const ExamNode* exam = exams.find(s->examId);
            std::cout << (exam == nullptr ? s->examId : exam->name) << "：";
            for (int i = 0; i < SUBJECT_COUNT; ++i)
            {
                std::cout << SUBJECT_NAMES[i] << "=";
                if (s->hasScore[i])
                {
                    std::cout << s->score[i];
                }
                else
                {
                    std::cout << "-";   // 缺考/不考
                }
                std::cout << " ";
            }
            std::cout << "总分=" << s->total << "\n";
        }
    }

    // 只打印某学生在某一场考试的成绩（按考试查询用）
    void printStudentExam(const StudentNode& student,
        const ExamNode& exam,
        const ScoreNode& s)
    {
        std::cout << "  学号：" << student.id
            << "  姓名：" << student.name
            << "  班级：" << student.className << "\n";
        std::cout << exam.name << "（" << exam.id << "）：";
        bool incomplete = false;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            std::cout << SUBJECT_NAMES[i] << "=";
            if (!exam.included[i])
            {
                std::cout << "不考";
            }
            else if (s.hasScore[i])
            {
                std::cout << s.score[i];
            }
            else
            {
                std::cout << "-";
                incomplete = true;
            }
            std::cout << " ";
        }
        std::cout << "总分=" << s.total;
        if (incomplete)
        {
            std::cout << "（缺科，为已录入科目合计）";
        }
        std::cout << "\n";
    }

    // 累加某成绩结点中"有成绩科目"的得分。
    double computeTotal(const ScoreNode* node)
    {
        if (node == nullptr)
        {
            return 0.0;
        }
        double total = 0.0;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            if (node->hasScore[i])
            {
                total += node->score[i];
            }
        }
        return total;
    }

    // 学号：1~20 位纯数字，允许前导零
    bool isValidStudentId(const std::string& id)
    {
        if (id.empty() || id.size() > 20)
        {
            return false;
        }
        for (char c : id)
        {
            if (c < '0' || c > '9')
            {
                return false;
            }
        }
        return true;
    }

    // 文本：非空、无首尾空白、不含 | 和控制字符
    bool isValidText(const std::string& s)
    {
        if (s.empty())
        {
            return false;
        }
        if (s.front() == ' ' || s.back() == ' ' ||
            s.front() == '\t' || s.back() == '\t')
        {
            return false;
        }
        for (unsigned char c : s)
        {
            if (c < 32 || c == 127 || c == '|')
            {
                return false;
            }
        }
        return true;
    }

    // 考试编号：1~20 位数字/字母/下划线
    bool isValidExamId(const std::string& examId)
    {
        if (examId.empty() || examId.size() > 20)
        {
            return false;
        }
        for (char c : examId)
        {
            if (c >= '0' && c <= '9')
            {
                continue;
            }
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')
            {
                continue;
            }
            return false;
        }
        return true;
    }

    // 日期：YYYY-MM-DD 且为真实公历日期（大小月、闰年）
    bool isValidDate(const std::string& date)
    {
        if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        {
            return false;
        }
        for (int i = 0; i < 10; ++i)
        {
            if (i == 4 || i == 7)
            {
                continue;
            }
            if (date[i] < '0' || date[i] > '9')
            {
                return false;
            }
        }
        const int y = std::stoi(date.substr(0, 4));
        const int m = std::stoi(date.substr(5, 2));
        const int d = std::stoi(date.substr(8, 2));
        if (y < 1 || m < 1 || m > 12 || d < 1)
        {
            return false;
        }
        static const int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        int maxDay = days[m - 1];
        if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        {
            maxDay = 29;
        }
        return d <= maxDay;
    }
    // 九科配置：至少一科计入；计入满分 (0,1000] 且最多两位小数；不考科目满分为 0
    bool isValidExamConfig(const double fullScores[SUBJECT_COUNT],
        const bool included[SUBJECT_COUNT])
    {
        bool any = false;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            if (included[i])
            {
                any = true;
                if (!std::isfinite(fullScores[i]) || fullScores[i] <= 0.0 ||
                    fullScores[i] > 1000.0)
                {
                    return false;
                }
                if (std::fabs(fullScores[i] * 100.0 -
                    std::round(fullScores[i] * 100.0)) > 1e-6)
                {
                    return false;
                }
            }
            else if (fullScores[i] != 0.0)
            {
                return false;   // 不考科目满分为 0
            }
        }
        return any;
    }

    // 该场考试是否已被任何学生引用（有成绩记录，含全缺考记录）
    bool hasScoreOfExam(const StudentList& students, const std::string& examId)
    {
        for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        {
            if (st->scores.find(examId) != nullptr)
            {
                return true;
            }
        }
        return false;
    }

    // 该学生该场是否"成绩完整"：所有计入科目都有有效成绩（完整零分也算）
    bool isCompleteForTotal(const StudentNode& st, const ExamNode& exam)
    {
        const ScoreNode* s = st.scores.find(exam.id);
        if (s == nullptr)
        {
            return false;
        }
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            if (exam.included[i] && !s->hasScore[i])
            {
                return false;
            }
        }
        return true;
    }

    // 统一到两位小数比较，处理浮点同分
    bool scoreEquals(double a, double b)
    {
        return std::round(a * 100.0) == std::round(b * 100.0);
    }

    // 该学生该场总分（调用前应先用 scores.find 判断有无记录）
    double totalOf(const StudentNode& st, const std::string& examId)
    {
        const ScoreNode* s = st.scores.find(examId);
        return s == nullptr ? 0.0 : s->total;
    }

    // 该学生该场指定科得分
    double subjectOf(const StudentNode& st, const std::string& examId, int subject)
    {
        const ScoreNode* s = st.scores.find(examId);
        return s == nullptr ? 0.0 : s->score[subject];
    }

    // 该学生该场是否有该科有效成绩
    bool hasSubjectScore(const StudentNode& st, const std::string& examId, int subject)
    {
        const ScoreNode* s = st.scores.find(examId);
        return s != nullptr && s->hasScore[subject];
    }
}


namespace query
{

    // ==================== 查询 ====================

    // （只读查询）：按学号查询个人全部成绩。
    Result queryByStudentId(const StudentList& students,
        const ExamList& exams,
        const std::string& id)
    {
        const StudentNode* student=students.find(id);
        if (student==nullptr)
        {
            std::cout << "未找到\n";
            return Result::NotFound;
        }
        printStudent(*student, exams);
        return Result::Ok;
    }

    //（只读查询）：按姓名模糊查询学生成绩
    Result queryByName(const StudentList& students,
        const ExamList& exams,
        const std::string& name)
    {
        bool found=false;
        for (const StudentNode*student=students.head();
        student!=nullptr;
        student=student->next)
        {
            if (student->name.find(name)!=std::string::npos)
            {
                printStudent(*student, exams);
                found=true;
            }
        }
        if (!found)
        {
            std::cout << "未找到\n";
            return Result::NotFound;
        }
        return Result::Ok;
    }

    //（只读查询）：按班级查询学生成绩
    Result queryByClass(const StudentList& students,
        const ExamList& exams,
        const std::string& className)
    {
        bool found=false;
        for (const StudentNode*student=students.head();
        student!=nullptr;
        student=student->next)
        {
            if (student->className == className)
            {
                printStudent(*student, exams);
                found=true;
            }
        }
        if (!found)
        {
            std::cout << "未找到\n";
            return Result::NotFound;
        }
        return Result::Ok;
    }

    //（只读查询）：按考试查询学生成绩
    Result queryByExam(const StudentList& students,
        const ExamList& exams,
        const std::string& examId)
    {
        const ExamNode* exam = exams.find(examId);
        if (exam == nullptr)
        {
            std::cout << "未找到考试 " << examId << "\n"; // 考试不存在
            return Result::NotFound;
        }
        bool found=false;
        for(const StudentNode* student = students.head();
        student != nullptr;
        student = student->next)
        {
            const ScoreNode* s = student->scores.find(examId);
            if (s != nullptr)
            {
                printStudentExam(*student, *exam, *s);   // 只打印这一场
                found = true;
            }
        }
        if (!found)
        {
            std::cout << "未找到\n";
            return Result::NotFound;
        }
        return Result::Ok;
    }
    // ==================== 学生维护 ====================

    // 新增学生，校验学号不重复、姓名/班级非空。
    Result addStudent(StudentList& students,
        const std::string& id,
        const std::string& name,
        const std::string& className)
    {
        if (!isValidStudentId(id))
        {
            return Result::Invalid;
        }
        if (!isValidText(name) || !isValidText(className))
        {
            return Result::Invalid;
        }
        if (students.find(id) != nullptr)
        {
            return Result::DupId;
        }
        if (!students.add(id, name, className))
        {
            return Result::DupId;   // ← 检查返回值
        }
        return Result::Ok;
    }

    // 删除学生，校验学号存在
    Result removeStudent(StudentList& students, const std::string& id)
    {
        if (!students.remove(id))
        {
            return Result::NotFound;   // 学号不存在
        }
        return Result::Ok;             // 删除成功
    }

    // 更新学生信息，校验学号存在、姓名/班级非空。
    Result updateStudent(StudentList& students,
        const std::string& id,
        const std::string& newName,
        const std::string& newClassName)
    {
        if (!isValidText(newName) || !isValidText(newClassName))
        {
            return Result::Invalid;
        }
        StudentNode* student = students.find(id);
        if(student==nullptr)
        {
            return Result::NotFound;   // 学号不存在
        }
        student->name = newName;
        student->className = newClassName;
        return Result::Ok;
    }
    // ==================== 成绩维护 ====================

    Result addScore(StudentList& students,
        const ExamList& exams,
        const std::string& studentId,
        const std::string& examId,
        const double scores[SUBJECT_COUNT],
        const bool hasScore[SUBJECT_COUNT])
    {
        StudentNode* student = students.find(studentId);
        if(student==nullptr)
        {
            return Result::NotFound;   // 学号不存在
        }
        const ExamNode* exam = exams.find(examId);
        if(exam==nullptr)
        {
            return Result::NotFound;   // 考试不存在
        }
        if(student->scores.find(examId)!=nullptr)
        {
            return Result::DupId;      // 该生该场成绩已存在
        }
        double clean[SUBJECT_COUNT] = {0.0};
        bool flags[SUBJECT_COUNT] = {false};
        double total = 0.0;
        for (int i = 0; i < SUBJECT_COUNT; i++)
        {
            if (!hasScore[i])
            {
                continue;                       // 缺考：分数归零、标记 false
            }
            if (!exam->included[i])
            {
                return Result::Invalid;         // 该场不考此科，不能有成绩
            }
            if (!std::isfinite(scores[i]) || scores[i] < 0.0 ||
                scores[i] > exam->fullScore[i])
            {
                return Result::Invalid;
            }
            if (std::fabs(scores[i] * 100.0 - std::round(scores[i] * 100.0)) > 1e-6)
            {
                return Result::Invalid;         // 最多两位小数
            }
            clean[i] = scores[i];
            flags[i] = true;
            total += scores[i];                 // 只累计 计入且有成绩
        }
        if (!student->scores.add(examId, clean, flags, total))
        {
            return Result::DupId;               // 链表插入失败（内部已查重）
        }
        return Result::Ok;
    }
    Result updateScore(StudentList& students,
        const ExamList& exams,
        const std::string& studentId,
        const std::string& examId,
        int subject,
        double score,
        bool hasScore)

    {
        StudentNode* student = students.find(studentId);
        if(student==nullptr)
        {
            return Result::NotFound;   // 学号不存在
        }
        ExamNode* exam = exams.find(examId);
        if(exam==nullptr)
        {
            return Result::NotFound;   // 考试不存在
        }
        ScoreNode* sn = student->scores.find(examId);
        if (sn == nullptr)
        {
            return Result::NotFound;     // 该生该场成绩不存在
        }
        if (subject < 0 || subject >= SUBJECT_COUNT || !exam->included[subject])
        {
            return Result::Invalid;                            // 科目无效
        }
        if(hasScore)
        {
            if (!std::isfinite(score) || score < 0.0 || score > exam->fullScore[subject])
            {
                return Result::Invalid;
            }
            if (std::fabs(score * 100.0 - std::round(score * 100.0)) >1e-6)
            {
                return Result::Invalid;   // 最多两位小数
            }
        }
        if (hasScore)
        {
            sn->score[subject] = score; sn->hasScore[subject] = true;
        }
        else
        {
            sn->score[subject] = 0.0;
            sn->hasScore[subject] = false;
        }
        sn->total = computeTotal(sn);
        return Result::Ok;
    }

    Result deleteScore(StudentList& students,
        const std::string& studentId,
        const std::string& examId)
    {
        StudentNode* student = students.find(studentId);
        if(student==nullptr)
        {
            return Result::NotFound;   // 学号不存在
        }
        if (!student->scores.remove(examId))
        {
            return Result::NotFound;        // 该生该场没有成绩记录
        }
        return Result::Ok;
    }

    // ==================== 考试维护 ====================
    Result addExam(ExamList& exams,
        const std::string& id,
        const std::string& name,
        const std::string& date,
        const double fullScores[SUBJECT_COUNT],
        const bool included[SUBJECT_COUNT])
    {
        if (!isValidExamId(id) || !isValidText(name) || !isValidDate(date))
        {
            return Result::Invalid;
        }
        if (!isValidExamConfig(fullScores, included))
        {
            return Result::Invalid;
        }
        if (exams.find(id) != nullptr)
        {
            return Result::DupId;
        }
        if (!exams.add(id, name, date, fullScores, included))
        {
            return Result::DupId;
        }
        return Result::Ok;
    }

    Result removeExam(ExamList& exams,
        const StudentList& students,
        const std::string& id)
    {
        if (exams.find(id) == nullptr)
        {
            return Result::NotFound;
        }
        if (hasScoreOfExam(students, id))
        {
            return Result::Invalid;   // 已有成绩，拒绝删除
        }
        if (!exams.remove(id))
        {
            return Result::NotFound;
        }
        return Result::Ok;
    }

    Result updateExam(ExamList& exams,
        const StudentList& students,
        const std::string& id,
        const std::string& newName,
        const std::string& newDate,
        const double fullScores[SUBJECT_COUNT],
        const bool included[SUBJECT_COUNT])
    {
        ExamNode* exam = exams.find(id);
        if (exam == nullptr)
        {
            return Result::NotFound;
        }
        if (!isValidText(newName) || !isValidDate(newDate))
        {
            return Result::Invalid;
        }
        if (!isValidExamConfig(fullScores, included))
        {
            return Result::Invalid;
        }
        if (hasScoreOfExam(students, id))
        {
            for (int i = 0; i < SUBJECT_COUNT; ++i)
            {
                if (included[i] != exam->included[i])
                {
                    return Result::Invalid;   // 不允许改计入状态
                }
                if (fullScores[i] < exam->fullScore[i])
                {
                    return Result::Invalid; // 不允许缩小满分
                }
            }
        }
        exam->name = newName;
        exam->date = newDate;
        for (int i = 0; i < SUBJECT_COUNT; ++i)
        {
            exam->fullScore[i] = fullScores[i];
            exam->included[i] = included[i];
        }
        return Result::Ok;
    }

    // ==================== 排序 ====================

    Result sortStudentsByTotal(StudentList& students,
        const ExamList& exams,
        const std::string& examId,
        bool ascending)
    {
        if (exams.find(examId) == nullptr)
        {
            return Result::NotFound;
        }
        students.sort([&](const StudentNode& a, const StudentNode& b)
        {
            const bool ha = a.scores.find(examId) != nullptr;
            const bool hb = b.scores.find(examId) != nullptr;
            if (ha != hb)
            {
                return ha;   // 有记录者排前
            }
            if (!ha)
            {
                return false;   // 都无记录：保持原序
            }
            const double ta = totalOf(a, examId);
            const double tb = totalOf(b, examId);
            if (scoreEquals(ta, tb))
            {
                return false;
            }
            return ascending ? (ta < tb) : (ta > tb);
        });
        return Result::Ok;
    }

    Result sortStudentsBySubject(StudentList& students,
        const ExamList& exams,
        const std::string& examId,
        SubjectIndex subject,
        bool ascending)
    {
        const ExamNode* exam = exams.find(examId);
        if (exam == nullptr)
        {
            return Result::NotFound;
        }
        if (static_cast<int>(subject) < 0 || static_cast<int>(subject) >= SUBJECT_COUNT ||
            !exam->included[subject])
        {
            return Result::Invalid;
        }
        students.sort([&](const StudentNode& a, const StudentNode& b)
        {
            const bool ha = hasSubjectScore(a, examId, subject);
            const bool hb = hasSubjectScore(b, examId, subject);
            if (ha != hb)
            {
                return ha;
            }
            if (!ha)
            {
                return false;
            }
            const double sa = subjectOf(a, examId, subject);
            const double sb = subjectOf(b, examId, subject);
            if (scoreEquals(sa, sb))
            {
                return false;
            }
            return ascending ? (sa < sb) : (sa > sb);
        });
        return Result::Ok;
    }

    Result sortStudentsById(StudentList& students, bool ascending)
    {
        students.sort([&](const StudentNode& a, const StudentNode& b)
        {
            if (a.id == b.id)
            {
                return false;
            }
            return ascending ? (a.id < b.id) : (a.id > b.id);
        });
        return Result::Ok;
    }

    Result sortStudentsByName(StudentList& students, bool ascending)
    {
        students.sort([&](const StudentNode& a, const StudentNode& b)
        {
            if (a.name == b.name)
            {
                return false;
            }
            return ascending ? (a.name < b.name) : (a.name > b.name);
        });
        return Result::Ok;
    }

    // ==================== 排名 ====================

    void rankExam(const StudentList& students,
        const ExamList& exams,
        const std::string& examId)
    {
        const ExamNode* exam = exams.find(examId);
        if (exam == nullptr)
        {
            std::cout << "未找到考试 " << examId << "\n"; return;
        }
        const int n = students.size();
        const StudentNode** arr = new const StudentNode*[n > 0 ? n : 1];
        int cnt = 0;
        for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        {
            if (isCompleteForTotal(*st, *exam))
            {
                arr[cnt++] = st;
            }
        }
        for (int i = 1; i < cnt; ++i)
        {                                    // 稳定插入排序，按总分降序
            const StudentNode* key = arr[i];
            int j = i - 1;
            while (j >= 0 && totalOf(*arr[j], examId) < totalOf(*key, examId))
            {
                arr[j + 1] = arr[j];
                --j;
            }
            arr[j + 1] = key;
        }
        std::cout << "\n=== " << exam->name << "（" << exam->id << "）总分排名 ===\n";
        if (cnt == 0)
        {
            std::cout << "暂无有效成绩\n";
        }
        else
        {
            int rank = 1;
            for (int i = 0; i < cnt; ++i)
            {
                const double cur = totalOf(*arr[i], examId);
                const bool tie = i > 0 && scoreEquals(cur, totalOf(*arr[i - 1], examId));
                if (i > 0 && !tie)
                {
                    rank = i + 1;
                }
                std::cout << "第 " << rank << " 名  " << arr[i]->id << "  "
                    << arr[i]->name << "  总分=" << cur;
                if (tie)
                {
                    std::cout << "（并列）";
                }
                std::cout << "\n";
            }
        }
        bool anyIncomplete = false;
        for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        {
            if (!isCompleteForTotal(*st, *exam))
            {
                if (!anyIncomplete)
                {
                    std::cout << "\n成绩不完整，不参与总排名：\n"; anyIncomplete = true;
                }
                std::cout << "  " << st->id << "  " << st->name << "\n";
            }
        }
        delete[] arr;
    }

    void rankExamBySubject(const StudentList& students,
        const ExamList& exams,
        const std::string& examId,
        SubjectIndex subject)
    {
        const ExamNode* exam = exams.find(examId);
        if (exam == nullptr)
        {
            std::cout << "未找到考试 " << examId << "\n"; return;
        }
        if (static_cast<int>(subject) < 0 || static_cast<int>(subject) >= SUBJECT_COUNT)
        {
            std::cout << "输入无效\n"; return;
        }
        if (!exam->included[subject])
        {
            std::cout << "该场考试不考 " << SUBJECT_NAMES[subject] << "\n"; return;
        }
        const int n = students.size();
        const StudentNode** arr = new const StudentNode*[n > 0 ? n : 1];
        int cnt = 0;
        for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        {
            if (hasSubjectScore(*st, examId, subject))
            {
                arr[cnt++] = st;
            }
        }
        for (int i = 1; i < cnt; ++i)
        {
            const StudentNode* key = arr[i];
            int j = i - 1;
            while (j >= 0 && subjectOf(*arr[j], examId, subject) <
                subjectOf(*key, examId, subject))
            {
                arr[j + 1] = arr[j];
                --j;
            }
            arr[j + 1] = key;
        }
        std::cout << "\n=== " << exam->name << "（" << exam->id << "）"
            << SUBJECT_NAMES[subject] << " 单科排名 ===\n";
        if (cnt == 0)
        {
            std::cout << "暂无有效成绩\n";
        }
        else
        {
            int rank = 1;
            for (int i = 0; i < cnt; ++i)
            {
                const double cur = subjectOf(*arr[i], examId, subject);
                const bool tie = i > 0 && scoreEquals(cur, subjectOf(*arr[i - 1], examId, subject));
                if (i > 0 && !tie)
                {
                    rank = i + 1;
                }
                std::cout << "第 " << rank << " 名  " << arr[i]->id << "  "
                    << arr[i]->name << "  " << SUBJECT_NAMES[subject] << "=" << cur;
                if (tie)
                {
                    std::cout << "（并列）";
                }
                std::cout << "\n";
            }
        }
        bool anySkip = false;
        for (const StudentNode* st = students.head(); st != nullptr; st = st->next)
        {
            if (!hasSubjectScore(*st, examId, subject))
            {
                if (!anySkip)
                {
                    std::cout << "\n" << SUBJECT_NAMES[subject] << " 缺考/无成绩，不参与单科排名：\n";
                    anySkip = true;
                }
                std::cout << "  " << st->id << "  " << st->name << "\n";
            }
        }
        delete[] arr;
    }

}
//namespace query
