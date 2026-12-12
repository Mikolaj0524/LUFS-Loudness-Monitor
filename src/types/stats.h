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

#include <cstdint>
#include <iterator>

namespace Stats {
    enum : uint32_t {
        Rms = 1u << 0,
        Peak = 1u << 1,
        TruePeak = 1u << 2,
        Lra = 1u << 3,
        Crest = 1u << 4,
        Noise = 1u << 5,
        Corr = 1u << 6,
        Dc = 1u << 7,
        Clip = 1u << 8,
        Silence = 1u << 9,
        In = 1u << 10,
    };

    struct Info {
        uint32_t bit;
        const char* name;
        const char* short_name;
        const char* description;
    };

    inline constexpr Info list[] = {
        {Rms, "RMS", "RMS", "Average output loudness of the signal after the fader (dB)."},
        {Peak, "Peak", "PEAK", "Highest output sample peak level (dBFS)."},
        {TruePeak,
         "True peak",
         "TP",
         "Estimated inter-sample output peak (dBTP) - helps catch clipping during encoding."},
        {Lra, "LRA", "LRA", "Loudness range over time (LU) - lower values mean more consistent loudness."},
        {Crest, "Crest factor", "CF", "Difference between Peak and RMS (dB) - shows short-term transients."},
        {Noise, "Noise floor", "NF", "Estimated background noise level of the input during quiet parts (dB)."},
        {Corr,
         "Correlation L/R",
         "CORR",
         "Phase correlation between left and right channels (-1.0 to +1.0). Negative values indicate phase issues when summed to mono."},
        {Dc, "DC offset", "DC", "Constant DC bias of the signal (dB) - wastes headroom and can cause clicks."},
        {Clip, "Clipping", "CLIP", "Number of output samples exceeding the clipping threshold."},
        {Silence, "Silence", "SIL", "Shows whether the source is below the silence threshold and for how long."},
        {In, "Input (IN)", "IN", "Input loudness (LUFS) and peak level before the OBS volume fader."},
    };

    constexpr int count = static_cast<int>(std::size(list));

    constexpr uint32_t all = (count >= 32) ? ~0u : ((1u << count) - 1u);

    constexpr uint32_t with_deps(uint32_t mask)
    {
        return ((mask & Crest) != 0u) ? (mask | Peak | Rms) : mask;
    }
}
