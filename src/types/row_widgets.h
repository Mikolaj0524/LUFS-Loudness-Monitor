#pragma once

#include <QWidget>
#include <QLabel>

struct RowWidgets {
    QWidget* row = nullptr;
    QLabel* key = nullptr;
    QLabel* val = nullptr;
};
