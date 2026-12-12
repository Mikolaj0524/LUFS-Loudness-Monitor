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

namespace Consts {
    namespace Lufs {
        constexpr double min_lufs = -18.0;
        constexpr double max_lufs = -13.0;
        constexpr double target_lufs = (min_lufs + max_lufs) / 2.0;
        constexpr double silence_db = -69.0;
        constexpr double silence_threshold = -55.0;
        constexpr double min_db = -70.0;
    }

    namespace Signal {
        constexpr double clip_threshold_linear = 0.988553;
        constexpr double dc_warn_db = -45.0;
    }

    namespace Volume {
        constexpr float min = 0.0f;
        constexpr float max = 2.0f;
    }

    namespace AutoGain {
        constexpr double min_lufs = -55.0;
        constexpr double gate_lufs = -45.0;
        constexpr double max_step_db = 0.3;
        constexpr double step_size = 0.1;
        constexpr float min_change = 0.001f;
    }

    namespace Polling {
        constexpr int interval_ms = 100;
        constexpr int rescan_ticks = 10;
        constexpr double interval_sec = 0.1;
    }

    namespace Ui {
        constexpr int min_v_card_w = 104;
        constexpr int max_v_card_w = 134;
        constexpr int def_v_card_w = 116;
        constexpr int min_h_card_w = 540;
        constexpr int max_h_card_w = 1120;
        constexpr int dock_card_w = 280;
        constexpr int badge_w = 55;
        constexpr int button_w = 36;
        constexpr int row_h = 18;
        constexpr int badge_h = 20;
    }
}
