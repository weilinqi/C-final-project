#include "service_query.h"
#include <bits/stdc++.h>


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
        if (!exam.included[i]) std::cout << "不考";
        else if (s.hasScore[i]) std::cout << s.score[i];
        else { std::cout << "-"; incomplete = true; }
        std::cout << " ";
    }
    std::cout << "总分=" << s.total;
    if (incomplete) std::cout << "（缺科，为已录入科目合计）";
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
    return false;
    for (char c : id) 
    {
        if (c < '0' || c > '9') 
        return false;
    }
    return true;
}

// 文本：非空、无首尾空白、不含 | 和控制字符
bool isValidText(const std::string& s) 
{
    if (s.empty()) 
    return false;
    if (s.front() == ' ' || s.back() == ' ' ||
        s.front() == '\t' || s.back() == '\t') 
    return false;
    for (unsigned char c : s) 
    {
        if (c < 32 || c == 127 || c == '|') 
        return false;
    }
    return true;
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
    bool found=false;
    const ExamNode* exam = exams.find(examId);
    if (exam == nullptr)            
    {
        std::cout << "未找到考试 " << examId << "\n";       // 考试不存在
    } 
   
    for(const StudentNode* student = students.head(); 
              student != nullptr; 
              student = student->next) 
    {
        for (const ScoreNode* score = student->scores.head();
             score != nullptr;
             score = score->next)
        {   
            const ScoreNode* s = student->scores.find(examId);
            if (s != nullptr) 
            {
                printStudentExam(*student, *exam, *s);   // 只打印这一场
                found = true;
            }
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
    return Result::Invalid;
    if (!isValidText(name) || !isValidText(className)) 
    return Result::Invalid;
    if (students.find(id) != nullptr) 
    return Result::DupId;
    if (!students.add(id, name, className)) 
    return Result::DupId;   // ← 检查返回值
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
    return Result::Invalid;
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


}//namespace query