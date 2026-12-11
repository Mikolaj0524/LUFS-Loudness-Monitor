#pragma once

namespace Consts {
	namespace Lufs {
		constexpr double
			min_lufs = -18.0,
			max_lufs = -13.0,
			target_lufs = (min_lufs + max_lufs) / 2.0,
			silence_db = -69.0,
			silence_threshold = -55.0,
			min_db = -70.0
		;
	}

	namespace Signal {
		constexpr double
			clip_threshold_linear = 0.988553,
			dc_warn_db = -45.0
		;
	}

	namespace Volume {
		constexpr float
			min = 0.0f,
			max = 2.0f
		;
	}

	namespace AutoGain {
		constexpr double
			min_lufs = -55.0,
			gate_lufs = -45.0,
			max_step_db = 0.3,
			step_size = 0.1
		;

		constexpr float min_change = 0.001f;
	}

	namespace Polling {
		constexpr int
			interval_ms = 100,
			rescan_ticks = 10
		;

		constexpr double interval_sec = 0.1;
	}

	namespace Ui {
		constexpr int
			min_v_card_w = 104,
			max_v_card_w = 134,
			def_v_card_w = 116,
			min_h_card_w = 540,
			max_h_card_w = 1120,
			max_h_row_h = 200,
			dock_card_w = 280,
			badge_w = 55,
			button_w = 36,
		    row_h = 18,
			badge_h = 20
		;
	}
}