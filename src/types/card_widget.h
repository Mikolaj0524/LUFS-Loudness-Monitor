/*
LUFS Loudness Monitor
Copyright (C) 2026 Mikolaj0524 contact@host-it.space

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#pragma once

#include <QFrame>
#include <QLabel>
#include <QPointer>
#include <QPushButton>

#include <array>
#include <cstdint>

#include "stats.h"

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
