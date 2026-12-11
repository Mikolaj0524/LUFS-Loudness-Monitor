#pragma once

#include "../consts.h"

#include <cstdint>
#include <deque>
#include <string>

struct SourceState {
	std::string name;

	double
		in_ms = 0.0,
		out_ms = 0.0,
		in_loud_ms = 0.0,
		out_loud_ms = 0.0,

		in_peak = 0.0,
		out_peak = 0.0,
		in_tp = 0.0,
		out_tp = 0.0,

		in_lufs = -100.0,
		out_lufs = -100.0,

		out_rms = -100.0,

		in_peak_db = -100.0,
		out_peak_db = -100.0,
		out_tp_db = -100.0
	;

	double 
		lra = 0.0,
		crest_db = 0.0,
		noise_db = -100.0,
		noise_ms = 0.0,
		stereo_corr = 0.0,
		dc_abs = 0.0,
		dc_db = -100.0
	;

	bool 
		muted = false,
		silence = true,
		auto_adjust = false,
		stereo = false
	;

	double 
		agc_ms = 0.0,
		dc_mean = 0.0
	;

	uint64_t 
		last_audio_ns = 0ULL,
		clips = 0ULL
	;

	double silence_sec = 0.0;
	float fader_vol = 1.0f;

	std::deque<double> history;
};