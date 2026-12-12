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

#include "metric.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "types/stats.h"

LevelResponse Metric::analyze_lufs(double value, bool muted, bool silence, LufsRange& range)
{
    if (muted)
        return {QStringLiteral("MUTE"),
                QStringLiteral("#94a3b8"),
                QStringLiteral("rgba(148,163,184,0.14)"),
                QStringLiteral("rgba(148,163,184,0.38)")};

    if (silence || value <= Consts::Lufs::silence_db)
        return {QStringLiteral("SILENT"),
                QStringLiteral("#f59e0b"),
                QStringLiteral("rgba(245,158,11,0.14)"),
                QStringLiteral("rgba(245,158,11,0.38)")};

    if (value < range.min)
        return {QStringLiteral("LOW"),
                QStringLiteral("#facc15"),
                QStringLiteral("rgba(250,204,21,0.14)"),
                QStringLiteral("rgba(250,204,21,0.38)")};

    if (value <= range.max)
        return {QStringLiteral("OK"),
                QStringLiteral("#4ade80"),
                QStringLiteral("rgba(74,222,128,0.14)"),
                QStringLiteral("rgba(74,222,128,0.38)")};

    return {QStringLiteral("HIGH"),
            QStringLiteral("#f87171"),
            QStringLiteral("rgba(248,113,113,0.16)"),
            QStringLiteral("rgba(248,113,113,0.42)")};
}

QString Metric::format_db(double value, bool muted)
{
    if (muted || value <= Consts::Lufs::silence_db)
        return QStringLiteral("-inf");

    return QString::number(value, 'f', 1);
}

double Metric::ms_to_lufs(double ms)
{
    if (ms <= 1e-12)
        return -100.0;

    double lufs = -0.691 + 10.0 * std::log10(ms);
    return (lufs < Consts::Lufs::min_db) ? Consts::Lufs::min_db : lufs;
}

double Metric::ms_to_rms(double ms)
{
    if (ms <= 1e-14)
        return -100.0;

    double db = 20.0 * std::log10(std::sqrt(ms));
    return (db < Consts::Lufs::min_db) ? Consts::Lufs::min_db : db;
}

double Metric::peak_to_db(double peak)
{
    if (peak <= 1e-7)
        return -100.0;

    double db = 20.0 * std::log10(peak);
    return (db < Consts::Lufs::min_db) ? Consts::Lufs::min_db : db;
}

double Metric::calc_lra(const std::deque<double>& history)
{
    std::vector<double> valid;
    valid.reserve(history.size());

    for (double value : history)
        if (value > -65.0)
            valid.push_back(value);

    if (valid.size() < 2)
        return 0.0;

    std::sort(valid.begin(), valid.end());

    double index = static_cast<double>(valid.size() - 1);
    size_t low = std::min(static_cast<size_t>(std::floor(0.10 * index)), valid.size() - 1);
    size_t high = std::min(static_cast<size_t>(std::ceil(0.95 * index)), valid.size() - 1);

    double lra = valid[high] - valid[low];
    return std::max(0.0, lra);
}

double Metric::channel_weight(size_t channel)
{
    if (channel == 3)
        return 0.0;

    if (channel >= 4)
        return 1.4125375446;

    return 1.0;
}

double Metric::calc_stereo_corr(float* left, float* right, size_t frames, bool& valid)
{
    valid = false;
    if (!left || !right || frames == 0)
        return 0.0;

    double lr_sum = 0.0;
    double l2_sum = 0.0;
    double r2_sum = 0.0;

    for (size_t i = 0; i < frames; i++) {
        double l = static_cast<double>(left[i]);
        double r = static_cast<double>(right[i]);
        lr_sum += l * r;
        l2_sum += l * l;
        r2_sum += r * r;
    }

    double denom = std::sqrt(l2_sum * r2_sum);
    if (denom <= 1e-12)
        return 0.0;

    valid = true;
    return std::clamp(lr_sum / denom, -1.0, 1.0);
}

void Metric::scan_channel(float* samples,
                          size_t frames,
                          double gain,
                          uint32_t need_mask,
                          double& sq_sum,
                          double& peak,
                          double& true_peak,
                          double& dc_sum,
                          uint64_t& dc_count,
                          uint64_t& clip_count)
{
    bool want_tp = (need_mask & Stats::TruePeak) != 0u;
    bool want_clip = (need_mask & Stats::Clip) != 0u;
    bool want_dc = (need_mask & Stats::Dc) != 0u;

    sq_sum = 0.0;
    double prev = static_cast<double>(samples[0]);

    for (size_t i = 0; i < frames; i++) {
        double s = static_cast<double>(samples[i]);
        double abs_s = std::fabs(s);
        if (abs_s > peak)
            peak = abs_s;

        if (want_clip && abs_s * gain >= Consts::Signal::clip_threshold_linear)
            clip_count++;

        if (want_tp) {
            if (i > 0) {
                double mid = 0.5 * (prev + s);
                true_peak = std::max({true_peak, abs_s, std::fabs(mid)});
                prev = s;
            } else {
                true_peak = std::max(true_peak, abs_s);
            }
        }

        if (want_dc) {
            dc_sum += s;
            dc_count++;
        }

        sq_sum += s * s;
    }
}

double Metric::smooth_avg(double current, double target, double alpha)
{
    return (current <= 0.0) ? target : (current * (1.0 - alpha) + target * alpha);
}

double Metric::smooth_peak(double current, double target, double decay)
{
    return (target >= current) ? target : (current * decay);
}
