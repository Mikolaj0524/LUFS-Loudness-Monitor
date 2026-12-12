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
