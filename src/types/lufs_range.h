#pragma once

#include "../consts.h"

struct LufsRange {
    static constexpr double lowest = -60.0;
    static constexpr double highest = -1.0;

    double min = Consts::Lufs::min_lufs;
    double target = Consts::Lufs::target_lufs;
    double max = Consts::Lufs::max_lufs;
};
