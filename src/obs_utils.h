#pragma once

#include <obs-module.h>
#include <plugin-support.h>

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "consts.h"
#include "types/source_state.h"
#include "types/lufs_range.h"

class Controller;

namespace ObsUtils {
    void get_sources(std::vector<obs_source_t*>& sources);
    bool source_callback(void* param, obs_source_t* source);

    void analyze(SourceState& state, uint32_t need);
    void adjust(obs_source_t* source, double out_lufs, LufsRange& range);

    void sync_sources(std::vector<std::string>& names,
                      std::map<std::string, obs_source_t*>& hooked,
                      std::mutex& mutex_hooks,
                      std::mutex& mutex_states,
                      std::map<std::string, SourceState>& states,
                      uint32_t stat_mask,
                      LufsRange& range,
                      Controller* controller);

    void sources_callback(void* param, obs_source_t* source, const struct audio_data* data, bool muted);
    void detach_all(Controller* controller, std::map<std::string, obs_source_t*>& hooked, std::mutex& mutex_hooks);

    size_t get_channels();
    void process_audio(obs_source_t* source,
                       const struct audio_data* audio,
                       bool muted,
                       uint32_t stat_mask,
                       std::mutex& mutex_states,
                       std::map<std::string, SourceState>& states);
};
