#include "list.h"

ScoreList::ScoreList() : tail_(&sentinel_), length_(0) {}

ScoreList::~ScoreList() {
    clear();
}

bool ScoreList::add(const std::string& examId,
                    const double scores[SUBJECT_COUNT],
                    const bool hasScores[SUBJECT_COUNT],
                    double total) {
    if (find(examId) != nullptr) {
        return false;
    }

    ScoreNode* node = new ScoreNode();
    node->examId = examId;
    node->total = total;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        node->hasScore[i] = hasScores[i];
        node->score[i] = hasScores[i] ? scores[i] : 0.0;
    }

    tail_->next = node;
    tail_ = node;
    ++length_;
    return true;
}

bool ScoreList::remove(const std::string& examId) {
    ScoreNode* previous = &sentinel_;
    ScoreNode* current = sentinel_.next;

    while (current != nullptr) {
        if (current->examId == examId) {
            previous->next = current->next;
            if (tail_ == current) {
                tail_ = previous;
            }
            delete current;
            --length_;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

ScoreNode* ScoreList::find(const std::string& examId) const {
    ScoreNode* current = sentinel_.next;
    while (current != nullptr) {
        if (current->examId == examId) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

ScoreNode* ScoreList::head() const {
    return sentinel_.next;
}

int ScoreList::size() const {
    return length_;
}

void ScoreList::clear() {
    ScoreNode* current = sentinel_.next;
    while (current != nullptr) {
        ScoreNode* next = current->next;
        delete current;
        current = next;
    }
    sentinel_.next = nullptr;
    tail_ = &sentinel_;
    length_ = 0;
}

StudentList::StudentList() : tail_(&sentinel_), length_(0) {}

StudentList::~StudentList() {
    clear();
}

bool StudentList::add(const std::string& id,
                      const std::string& name,
                      const std::string& className) {
    if (find(id) != nullptr) {
        return false;
    }

    StudentNode* node = new StudentNode();
    node->id = id;
    node->name = name;
    node->className = className;

    tail_->next = node;
    tail_ = node;
    ++length_;
    return true;
}

bool StudentList::remove(const std::string& id) {
    StudentNode* previous = &sentinel_;
    StudentNode* current = sentinel_.next;

    while (current != nullptr) {
        if (current->id == id) {
            previous->next = current->next;
            if (tail_ == current) {
                tail_ = previous;
            }
            delete current; // ScoreList 析构函数会释放成绩子链。
            --length_;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

StudentNode* StudentList::find(const std::string& id) const {
    StudentNode* current = sentinel_.next;
    while (current != nullptr) {
        if (current->id == id) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

StudentNode* StudentList::head() const {
    return sentinel_.next;
}

int StudentList::size() const {
    return length_;
}

void StudentList::clear() {
    StudentNode* current = sentinel_.next;
    while (current != nullptr) {
        StudentNode* next = current->next;
        delete current; // 自动释放该学生的 ScoreList。
        current = next;
    }
    sentinel_.next = nullptr;
    tail_ = &sentinel_;
    length_ = 0;
}

ExamList::ExamList() : tail_(&sentinel_), length_(0) {}

ExamList::~ExamList() {
    clear();
}

bool ExamList::add(const std::string& id,
                   const std::string& name,
                   const std::string& date,
                   const double fullScores[SUBJECT_COUNT],
                   const bool included[SUBJECT_COUNT]) {
    if (find(id) != nullptr) {
        return false;
    }

    ExamNode* node = new ExamNode();
    node->id = id;
    node->name = name;
    node->date = date;
    for (int i = 0; i < SUBJECT_COUNT; ++i) {
        node->fullScore[i] = fullScores[i];
        node->included[i] = included[i];
    }

    tail_->next = node;
    tail_ = node;
    ++length_;
    return true;
}

bool ExamList::remove(const std::string& id) {
    ExamNode* previous = &sentinel_;
    ExamNode* current = sentinel_.next;

    while (current != nullptr) {
        if (current->id == id) {
            previous->next = current->next;
            if (tail_ == current) {
                tail_ = previous;
            }
            delete current;
            --length_;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

ExamNode* ExamList::find(const std::string& id) const {
    ExamNode* current = sentinel_.next;
    while (current != nullptr) {
        if (current->id == id) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

ExamNode* ExamList::head() const {
    return sentinel_.next;
}

int ExamList::size() const {
    return length_;
}

void ExamList::clear() {
    ExamNode* current = sentinel_.next;
    while (current != nullptr) {
        ExamNode* next = current->next;
        delete current;
        current = next;
    }
    sentinel_.next = nullptr;
    tail_ = &sentinel_;
    length_ = 0;
}
