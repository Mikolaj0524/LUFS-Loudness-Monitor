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

#include <QString>

#include <deque>

#include "consts.h"
#include "types/level_response.h"
#include "types/lufs_range.h"

namespace Metric {
    LevelResponse analyze_lufs(double value, bool muted, bool silence, LufsRange& range);
    QString format_db(double value, bool muted);
    double ms_to_lufs(double ms);
    double ms_to_rms(double ms);
    double peak_to_db(double peak);
    double calc_lra(const std::deque<double>& history);

    double channel_weight(size_t channel);
    double calc_stereo_corr(float* left, float* right, size_t frames, bool& valid);
    void scan_channel(float* samples,
                      size_t frames,
                      double gain,
                      uint32_t need_mask,
                      double& sq_sum,
                      double& peak,
                      double& true_peak,
                      double& dc_sum,
                      uint64_t& dc_count,
                      uint64_t& clip_count);
    double smooth_avg(double current, double target, double alpha);
    double smooth_peak(double current, double target, double decay);
};
