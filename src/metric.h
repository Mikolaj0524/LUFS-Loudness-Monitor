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
