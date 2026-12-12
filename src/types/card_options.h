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

#include <QPoint>

#include <cstdint>
#include <functional>
#include <string>

#include "lufs_range.h"
#include "stats.h"

struct CardOptions {
    uint32_t stats = Stats::all;
    std::function<void(const std::string&, bool)> toggle;
    std::function<void(const QPoint&)> open_menu;
    LufsRange range;
};
