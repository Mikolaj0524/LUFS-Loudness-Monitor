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

#include "../consts.h"

#include <cstdint>
#include <deque>
#include <string>

struct SourceState {
    std::string name;

    double in_ms = 0.0;
    double out_ms = 0.0;
    double in_loud_ms = 0.0;
    double out_loud_ms = 0.0;
    double in_peak = 0.0;
    double out_peak = 0.0;
    double in_tp = 0.0;
    double out_tp = 0.0;
    double in_lufs = -100.0;
    double out_lufs = -100.0;
    double out_rms = -100.0;
    double in_peak_db = -100.0;
    double out_peak_db = -100.0;
    double out_tp_db = -100.0;

    double lra = 0.0;
    double crest_db = 0.0;
    double noise_db = -100.0;
    double noise_ms = 0.0;
    double stereo_corr = 0.0;
    double dc_abs = 0.0;
    double dc_db = -100.0;

    bool muted = false;
    bool silence = true;
    bool auto_adjust = false;
    bool stereo = false;

    double agc_ms = 0.0;
    double dc_mean = 0.0;

    uint64_t last_audio_ns = 0ULL;
    uint64_t clips = 0ULL;

    double silence_sec = 0.0;
    float fader_vol = 1.0f;

    std::deque<double> history;
};
