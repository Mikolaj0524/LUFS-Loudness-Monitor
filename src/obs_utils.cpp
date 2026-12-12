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

#include "obs_utils.h"
#include "controller.h"
#include "metric.h"
#include "types/stats.h"

#include <util/platform.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

void ObsUtils::get_sources(std::vector<obs_source_t*>& sources)
{
    obs_enum_sources(source_callback, &sources);
}

bool ObsUtils::source_callback(void* param, obs_source_t* source)
{
    auto* list = static_cast<std::vector<obs_source_t*>*>(param);
    if (!source)
        return true;

    if ((obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) != 0) {
        obs_source_t* ref = obs_source_get_ref(source);
        if (ref)
            list->push_back(ref);
    }

    return true;
}

void ObsUtils::analyze(SourceState& state, uint32_t need)
{
    state.in_lufs = Metric::ms_to_lufs(state.in_loud_ms);
    state.out_lufs = Metric::ms_to_lufs(state.out_loud_ms);
    state.silence = state.in_lufs <= Consts::Lufs::silence_threshold;

    if ((need & Stats::Rms) != 0u)
        state.out_rms = Metric::ms_to_rms(state.out_ms);

    if ((need & Stats::Peak) != 0u)
        state.out_peak_db = Metric::peak_to_db(state.out_peak);

    if ((need & Stats::TruePeak) != 0u)
        state.out_tp_db = Metric::peak_to_db(state.out_tp);

    if ((need & Stats::In) != 0u)
        state.in_peak_db = Metric::peak_to_db(state.in_peak);

    if ((need & Stats::Noise) != 0u)
        state.noise_db = Metric::ms_to_rms(state.noise_ms);

    if ((need & Stats::Dc) != 0u)
        state.dc_db = Metric::peak_to_db(state.dc_abs);

    if ((need & Stats::Crest) != 0u)
        state.crest_db = (state.out_peak_db > -100.0 && state.out_rms > -100.0)
                           ? std::max(0.0, state.out_peak_db - state.out_rms)
                           : 0.0;
}

void ObsUtils::adjust(obs_source_t* source, double out_lufs, LufsRange& range)
{
    if (!source)
        return;

    if (out_lufs <= Consts::AutoGain::min_lufs || out_lufs <= Consts::Lufs::silence_db)
        return;

    if (out_lufs >= range.min && out_lufs <= range.max)
        return;

    double step_db = std::clamp((range.target - out_lufs) * Consts::AutoGain::step_size,
                                -Consts::AutoGain::max_step_db,
                                Consts::AutoGain::max_step_db);
    double gain = std::pow(10.0, step_db / 20.0);

    float volume = obs_source_get_volume(source);
    float target =
        std::clamp(static_cast<float>(static_cast<double>(volume) * gain), Consts::Volume::min, Consts::Volume::max);

    if (std::fabs(target - volume) >= Consts::AutoGain::min_change)
        obs_source_set_volume(source, target);
}

void ObsUtils::sync_sources(std::vector<std::string>& names,
                            std::map<std::string, obs_source_t*>& hooked,
                            std::mutex& mutex_hooks,
                            std::mutex& mutex_states,
                            std::map<std::string, SourceState>& states,
                            uint32_t stat_mask,
                            LufsRange& range,
                            Controller* controller)
{
    names.clear();
    std::vector<obs_source_t*> sources;
    get_sources(sources);

    std::map<std::string, obs_source_t*> current;
    for (obs_source_t* source : sources) {
        const char* name = obs_source_get_name(source);
        if (!name || !*name || obs_source_removed(source) || !current.emplace(name, source).second)
            obs_source_release(source);
    }

    std::lock_guard<std::mutex> hooks_lock(mutex_hooks);

    for (auto item = hooked.begin(); item != hooked.end();) {
        auto found = current.find(item->first);
        if (found != current.end() && found->second == item->second) {
            ++item;
            continue;
        }

        obs_source_remove_audio_capture_callback(item->second, sources_callback, controller);
        obs_source_release(item->second);
        item = hooked.erase(item);
    }

    for (auto& [name, source] : current) {
        names.push_back(name);
        if (hooked.find(name) == hooked.end()) {
            obs_source_add_audio_capture_callback(source, sources_callback, controller);
            hooked[name] = source;
        } else {
            obs_source_release(source);
        }
    }

    uint32_t need = Stats::with_deps(stat_mask);
    bool want_lra = (need & Stats::Lra) != 0u;
    uint64_t now = os_gettime_ns();

    std::vector<std::pair<obs_source_t*, double>> to_adjust;
    {
        std::lock_guard<std::mutex> states_lock(mutex_states);

        for (auto it = states.begin(); it != states.end();)
            it = current.count(it->first) ? std::next(it) : states.erase(it);

        for (std::string& name : names) {
            obs_source_t* source = hooked[name];
            SourceState& state = states[name];
            state.name = name;
            state.muted = obs_source_muted(source);
            state.fader_vol = obs_source_get_volume(source);

            if (now - state.last_audio_ns > 500000000ULL) {
                state.in_ms = state.out_ms = 0.0;
                state.in_loud_ms = state.out_loud_ms = 0.0;
                state.in_peak = state.out_peak = 0.0;
                state.in_tp = state.out_tp = 0.0;
                state.dc_abs = 0.0;
                state.stereo = false;
            }

            analyze(state, need);

            if (state.silence) {
                state.silence_sec += Consts::Polling::interval_sec;
            } else {
                state.silence_sec = 0.0;
            }

            if (want_lra && !state.muted && state.out_lufs > Consts::Lufs::silence_db) {
                state.history.push_back(state.out_lufs);
                if (state.history.size() > 300)
                    state.history.pop_front();

                state.lra = Metric::calc_lra(state.history);
            }

            if (state.auto_adjust && !state.muted && state.in_lufs > Consts::AutoGain::gate_lufs) {
                state.agc_ms = Metric::smooth_avg(state.agc_ms, state.in_loud_ms, 0.03);
                to_adjust.emplace_back(source, Metric::ms_to_lufs(state.agc_ms * state.fader_vol * state.fader_vol));
            }
        }
    }

    for (auto& [source, out_lufs] : to_adjust)
        adjust(source, out_lufs, range);
}

void ObsUtils::detach_all(Controller* controller, std::map<std::string, obs_source_t*>& hooked, std::mutex& mutex_hooks)
{
    std::lock_guard<std::mutex> lock(mutex_hooks);
    for (auto& [name, source] : hooked) {
        if (source) {
            obs_source_remove_audio_capture_callback(source, sources_callback, controller);
            obs_source_release(source);
            source = nullptr;
        }
    }
    hooked.clear();
}

void ObsUtils::sources_callback(void* param, obs_source_t* source, const struct audio_data* data, bool muted)
{
    auto* controller = static_cast<Controller*>(param);
    if (controller)
        controller->on_audio_data(source, data, muted);
}

size_t ObsUtils::get_channels()
{
    size_t count = 2;
    if (audio_t* ctx = obs_get_audio()) {
        size_t out = audio_output_get_channels(ctx);
        if (out > 0)
            count = std::min<size_t>(out, static_cast<size_t>(MAX_AUDIO_CHANNELS));
    }

    return count;
}

void ObsUtils::process_audio(obs_source_t* source,
                             const struct audio_data* audio,
                             bool muted,
                             uint32_t stat_mask,
                             std::mutex& mutex_states,
                             std::map<std::string, SourceState>& states)
{
    if (!source || !audio || !audio->data[0] || audio->frames == 0)
        return;

    const char* name = obs_source_get_name(source);
    if (!name || !*name)
        return;

    size_t count = get_channels();
    uint32_t need = Stats::with_deps(stat_mask);

    bool want_tp = (need & Stats::TruePeak) != 0u;
    bool want_clip = (need & Stats::Clip) != 0u;
    bool want_dc = (need & Stats::Dc) != 0u;
    bool want_corr = (need & Stats::Corr) != 0u;

    bool is_muted = muted || obs_source_muted(source);
    float vol = obs_source_get_volume(source);
    double gain = is_muted ? 0.0 : static_cast<double>(vol);

    size_t frames = static_cast<size_t>(audio->frames);
    double sq_sum = 0.0;
    double w_sq_sum = 0.0;
    double max_abs = 0.0;
    double max_tp = 0.0;
    double dc_sum = 0.0;
    uint64_t dc_cnt = 0;
    uint64_t sample_cnt = 0;
    uint64_t clips = 0;

    for (size_t ch = 0; ch < count; ch++) {
        float* samples = reinterpret_cast<float*>(audio->data[ch]);
        if (!samples)
            continue;

        double ch_sq = 0.0;
        Metric::scan_channel(samples, frames, gain, need, ch_sq, max_abs, max_tp, dc_sum, dc_cnt, clips);

        double w = Metric::channel_weight(ch);
        if (w > 0.0) {
            sq_sum += ch_sq;
            w_sq_sum += ch_sq * w;
            sample_cnt += static_cast<uint64_t>(frames);
        }
    }

    if (sample_cnt == 0)
        return;

    bool has_corr = false;
    double corr = 0.0;
    if (want_corr && count > 1) {
        float* ch_l = reinterpret_cast<float*>(audio->data[0]);
        float* ch_r = reinterpret_cast<float*>(audio->data[1]);
        corr = Metric::calc_stereo_corr(ch_l, ch_r, frames, has_corr);
    }

    double f_frames = static_cast<double>(frames);
    double in_ms = sq_sum / static_cast<double>(sample_cnt);
    double in_loud_ms = w_sq_sum / f_frames;
    double dc_abs = (want_dc && dc_cnt > 0) ? dc_sum / static_cast<double>(dc_cnt) : 0.0;

    double gain_sq = gain * gain;
    double out_ms = in_ms * gain_sq;
    double out_loud_ms = in_loud_ms * gain_sq;
    double out_peak = max_abs * gain;
    double out_tp = max_tp * gain;

    std::lock_guard<std::mutex> lock(mutex_states);
    SourceState& st = states[name];
    st.name = name;
    st.fader_vol = vol;
    st.muted = is_muted;
    st.last_audio_ns = os_gettime_ns();

    st.in_loud_ms = Metric::smooth_avg(st.in_loud_ms, in_loud_ms, 0.15);
    st.out_loud_ms = Metric::smooth_avg(st.out_loud_ms, out_loud_ms, 0.15);
    st.in_ms = Metric::smooth_avg(st.in_ms, in_ms, 0.15);
    st.out_ms = Metric::smooth_avg(st.out_ms, out_ms, 0.15);

    st.in_peak = Metric::smooth_peak(st.in_peak, max_abs, 0.80);
    st.out_peak = Metric::smooth_peak(st.out_peak, out_peak, 0.80);

    if (want_tp) {
        st.in_tp = Metric::smooth_peak(st.in_tp, max_tp, 0.82);
        st.out_tp = Metric::smooth_peak(st.out_tp, out_tp, 0.82);
    }

    if (want_dc) {
        st.dc_mean += 0.01 * (dc_abs - st.dc_mean);
        st.dc_abs = std::fabs(st.dc_mean);
    }

    if (want_clip)
        st.clips += clips;

    if (want_corr) {
        if (has_corr) {
            st.stereo_corr = st.stereo ? (st.stereo_corr * 0.80 + corr * 0.20) : corr;
            st.stereo = true;
        } else {
            st.stereo = false;
            st.stereo_corr = 0.0;
        }
    }

    if (in_ms > 1e-12 && in_ms < 1e-4)
        st.noise_ms = Metric::smooth_avg(st.noise_ms, in_ms, 0.05);

    analyze(st, need);
}
