#pragma once
#include "list.h"

namespace ui {

void showMainMenu();

bool handleMenuChoice(int choice,
                      ExamList& exams,
                      StudentList& students);

}
