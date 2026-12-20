#pragma once

#include <functional>
#include <string>
#include "model.h"

// 某学生某场考试的九科成绩结点。
class ScoreNode {
public:
    std::string examId;                     // 对应 ExamNode::id
    double score[SUBJECT_COUNT] = {0.0};   // 九科得分
    bool hasScore[SUBJECT_COUNT] = {false}; // 该科是否有有效成绩
    double total = 0.0;                     // 本场考试总分
    ScoreNode* next = nullptr;
};

class ScoreList {
public:
    ScoreList();
    ~ScoreList();

    ScoreList(const ScoreList&) = delete;
    ScoreList& operator=(const ScoreList&) = delete;

    bool add(const std::string& examId,
             const double scores[SUBJECT_COUNT],
             const bool hasScores[SUBJECT_COUNT],
             double total);
    bool remove(const std::string& examId);
    ScoreNode* find(const std::string& examId) const;
    ScoreNode* head() const;
    int size() const;
    void clear();

private:
    ScoreNode sentinel_;
    ScoreNode* tail_;
    int length_;
};

class StudentNode {
public:
    std::string id;
    std::string name;
    std::string className;
    ScoreList scores;
    StudentNode* next = nullptr;
};

class StudentList {
public:
    StudentList();
    ~StudentList();

    StudentList(const StudentList&) = delete;
    StudentList& operator=(const StudentList&) = delete;

    bool add(const std::string& id,
             const std::string& name,
             const std::string& className);
    bool remove(const std::string& id);
    StudentNode* find(const std::string& id) const;
    StudentNode* head() const;
    int size() const;
    void clear();

    // 稳定插入排序，只调整结点指针，保留每个学生及其成绩子链。
    // comesBefore 必须为严格比较器。比较抛出异常时链表仍保持有效。
    void sort(const std::function<bool(const StudentNode&, const StudentNode&)>& comesBefore);

private:
    StudentNode sentinel_;
    StudentNode* tail_;
    int length_;
};

class ExamNode {
public:
    std::string id;
    std::string name;
    std::string date;
    double fullScore[SUBJECT_COUNT] = {0.0};
    bool included[SUBJECT_COUNT] = {false};
    ExamNode* next = nullptr;
};

class ExamList {
public:
    ExamList();
    ~ExamList();

    ExamList(const ExamList&) = delete;
    ExamList& operator=(const ExamList&) = delete;

    bool add(const std::string& id,
             const std::string& name,
             const std::string& date,
             const double fullScores[SUBJECT_COUNT],
             const bool included[SUBJECT_COUNT]);
    bool remove(const std::string& id);
    ExamNode* find(const std::string& id) const;
    ExamNode* head() const;
    int size() const;
    void clear();

private:
    ExamNode sentinel_;
    ExamNode* tail_;
    int length_;
};
