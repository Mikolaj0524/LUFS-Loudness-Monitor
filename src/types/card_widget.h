#pragma once

#include <QFrame>
#include <QLabel>
#include <QPointer>
#include <QPushButton>

#include "lufs_range.h"
#include "stats.h"

struct CardOptions {
    uint32_t stats = Stats::all;
    std::function<void(const std::string&, bool)> toggle;
    std::function<void(const QPoint&)> open_menu;
    LufsRange range;
};

struct CardWidgets {
    QPointer<QFrame> card;
    QPointer<QLabel> title_label;
    QPointer<QLabel> badge_label;
    QPointer<QPushButton> auto_button;
    QPointer<QLabel> lufs_label;
    std::array<QPointer<QLabel>, Stats::count> stat_labels;

    int width = 116;
    bool vertical = true;
    bool built = false;
    bool show_title = false;
    uint32_t mask = 0;
};
