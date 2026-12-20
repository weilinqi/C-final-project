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
    if (exam == nullptr)            // 考试不存在
    {
        std::cout << "未找到\n";
        return Result::NotFound;
    } 
   
    for(const StudentNode* student = students.head(); 
              student != nullptr; 
              student = student->next) 
    {
        for (const ScoreNode* score = student->scores.head();
             score != nullptr;
             score = score->next)
        {   
            if (score->examId == examId) 
            {
                printStudent(*student, exams);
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
    if (students.find(id)!=nullptr) 
    {
        return Result::DupId;          // 学号重复
    }
    if (name.empty()||className.empty()) 
    {
        return Result::Invalid;        // 姓名或班级为空
    }
    students.add(id, name, className); // StudentList::add 内部已查重，此处再查是为明确返回 DupId
    return Result::Ok;
}

// 删除学生，校验学号存在
Result removeStudent(StudentList& students, const std::string& id) 
{
     if (!students.remove(id)) {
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
    if(students.find(id)==nullptr)
    {
        return Result::NotFound;   // 学号不存在
    }
    if(newName.empty()||newClassName.empty())
    {
        return Result::Invalid;     // 新姓名或新班级为空
    }
    StudentNode* student = students.find(id);
    student->name = newName;
    student->className = newClassName;
    return Result::Ok;
}
}//namespace query