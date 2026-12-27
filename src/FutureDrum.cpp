#include "plugin.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// Spoken selector value ("Voice 3") while the underlying param stays 0-7.
struct SelectedVoiceQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		float v = getValue();
		int n = std::isfinite(v) ? (int) std::round(clampf(v, 0.f, 7.f)) : 0;
		return string::f("Voice %d", n + 1);
	}
};

struct FutureDrums : Module {
	static constexpr int VOICE_COUNT = 8;
	static constexpr int ASSIGN_SLOTS = 3;

	enum Algorithm {
		ALG_PULSE_DRUM = 0,
		ALG_FOLD_DRUM_1,
		ALG_COMPLEX_PULSE_DRUM,
		ALG_COMPLEX_SINE_DRUM,
		ALG_SPACE_SNARE,
		ALG_NOISE_CRUSH,
		ALG_FOLD_DRUM_2,
		ALG_SLAP,
		ALG_COUNT
	};

	enum AssignDest {
		DEST_TUNE = 0,
		DEST_PARAM2,
		DEST_DECAY,
		DEST_LEVEL,
		DEST_COUNT
	};

	struct VoiceState {
		int algorithm = 0;
		float tune = 0.5f;    // 0..1
		float param2 = 0.5f;  // 0..1
		float decay = 0.5f;   // 0..1
		float level = 0.8f;   // 0..1
		bool muted = false;
		bool soloed = false;
		int assignDest[ASSIGN_SLOTS] = {DEST_TUNE, DEST_PARAM2, DEST_DECAY};
		float assignAmount[ASSIGN_SLOTS] = {0.f, 0.f, 0.f}; // -1..1
	};

	struct VoiceRuntime {
		float phase = 0.f;
		float phase2 = 0.f;
		float env = 0.f;
		float pitchEnv = 0.f;
		float noise = 0.f;
		float noise2 = 0.f;
		float lp = 0.f;
		float hp = 0.f;
		float dc = 0.f;
		float lastTrig = 0.f;
		uint32_t rng = 1u;
	};

	std::array<VoiceState, VOICE_COUNT> voices{};
	std::array<VoiceRuntime, VOICE_COUNT> rt{};

	enum ParamId {
		SELECTED_VOICE_PARAM,
		ALGORITHM_PARAM,
		TUNE_PARAM,
		PARAM2_PARAM,
		DECAY_PARAM,
		LEVEL_PARAM,
		ASSIGN_DEST1_PARAM,
		ASSIGN_AMT1_PARAM,
		ASSIGN_DEST2_PARAM,
		ASSIGN_AMT2_PARAM,
		ASSIGN_DEST3_PARAM,
		ASSIGN_AMT3_PARAM,
		SATURATION_PARAM,
		COMPRESSOR_PARAM,
		MASTER_LEVEL_PARAM,
		OUTPUT_MODE_PARAM, // 0 pre-master dry, 1 post sat+comp
		SELECTED_VOICE_MUTE_PARAM,
		SELECTED_VOICE_SOLO_PARAM,
		PARAMS_LEN
	};

	enum InputId {
		ENUMS(TRIG_INPUT, VOICE_COUNT),
		ENUMS(VOCT_INPUT, VOICE_COUNT),
		ENUMS(PARAM2_CV_INPUT, VOICE_COUNT),
		ENUMS(DECAY_CV_INPUT, VOICE_COUNT),
		ENUMS(ASSIGN1_CV_INPUT, VOICE_COUNT),
		ENUMS(ASSIGN2_CV_INPUT, VOICE_COUNT),
		ENUMS(ASSIGN3_CV_INPUT, VOICE_COUNT),
		ENUMS(MUTE_CV_INPUT, VOICE_COUNT),
		INPUTS_LEN
	};

	enum OutputId {
		ENUMS(VOICE_OUTPUT, VOICE_COUNT),
		MIX_OUTPUT,
		POLY_OUTPUT,
		OUTPUTS_LEN
	};

	enum LightId { LIGHTS_LEN };

	int lastSelected = -1;

	static const char* algorithmName(int a) {
		switch (a) {
			case ALG_PULSE_DRUM: return "Pulse Drum";
			case ALG_FOLD_DRUM_1: return "Fold Drum 1";
			case ALG_COMPLEX_PULSE_DRUM: return "Complex Pulse Drum";
			case ALG_COMPLEX_SINE_DRUM: return "Complex Sine Drum";
			case ALG_SPACE_SNARE: return "Space Snare";
			case ALG_NOISE_CRUSH: return "Noise Crush";
			case ALG_FOLD_DRUM_2: return "Fold Drum 2";
			case ALG_SLAP: return "Slap";
			default: return "Unknown";
		}
	}

	std::string voiceLabel(int i) const {
		return string::f("Voice %d (%s)", i + 1, algorithmName(voices[i].algorithm));
	}

	std::string getStatusText() {
		const VoiceState& v = voices[selectedVoice()];
		std::string s = voiceLabel(selectedVoice());
		if (v.muted)
			s += ", muted";
		if (v.soloed)
			s += ", soloed";
		return s;
	}

	int selectedVoice() {
		return clamp((int)std::round(params[SELECTED_VOICE_PARAM].getValue()), 0, VOICE_COUNT - 1);
	}

	FutureDrums() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam<SelectedVoiceQuantity>(SELECTED_VOICE_PARAM, 0.f, VOICE_COUNT - 1, 0.f, "Selected voice");
		paramQuantities[SELECTED_VOICE_PARAM]->snapEnabled = true;

		configSwitch(ALGORITHM_PARAM, 0.f, ALG_COUNT - 1, 0.f, "Selected voice algorithm", {
			"Pulse Drum", "Fold Drum 1", "Complex Pulse Drum", "Complex Sine Drum",
			"Space Snare", "Noise Crush", "Fold Drum 2", "Slap"
		});
		configParam(TUNE_PARAM, 0.f, 1.f, 0.5f, "Selected voice tune", "%", 0.f, 100.f);
		configParam(PARAM2_PARAM, 0.f, 1.f, 0.5f, "Selected voice param 2", "%", 0.f, 100.f);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.5f, "Selected voice decay", "%", 0.f, 100.f);
		configParam(LEVEL_PARAM, 0.f, 1.f, 0.8f, "Selected voice level", "%", 0.f, 100.f);
		configSwitch(SELECTED_VOICE_MUTE_PARAM, 0.f, 1.f, 0.f, "Selected voice mute", {"Off", "On"});
		configSwitch(SELECTED_VOICE_SOLO_PARAM, 0.f, 1.f, 0.f, "Selected voice solo", {"Off", "On"});

		configSwitch(ASSIGN_DEST1_PARAM, 0.f, DEST_COUNT - 1, DEST_TUNE, "Selected voice assignable CV 1 destination", {"Tune", "Param 2", "Decay", "Level"});
		configParam(ASSIGN_AMT1_PARAM, -1.f, 1.f, 0.f, "Selected voice assignable CV 1 amount", "%", 0.f, 100.f);
		configSwitch(ASSIGN_DEST2_PARAM, 0.f, DEST_COUNT - 1, DEST_PARAM2, "Selected voice assignable CV 2 destination", {"Tune", "Param 2", "Decay", "Level"});
		configParam(ASSIGN_AMT2_PARAM, -1.f, 1.f, 0.f, "Selected voice assignable CV 2 amount", "%", 0.f, 100.f);
		configSwitch(ASSIGN_DEST3_PARAM, 0.f, DEST_COUNT - 1, DEST_DECAY, "Selected voice assignable CV 3 destination", {"Tune", "Param 2", "Decay", "Level"});
		configParam(ASSIGN_AMT3_PARAM, -1.f, 1.f, 0.f, "Selected voice assignable CV 3 amount", "%", 0.f, 100.f);

		configParam(SATURATION_PARAM, 0.f, 1.f, 0.f, "Master saturation", "%", 0.f, 100.f);
		configParam(COMPRESSOR_PARAM, 0.f, 1.f, 0.f, "Master compressor", "%", 0.f, 100.f);
		configParam(MASTER_LEVEL_PARAM, 0.f, 2.f, 1.f, "Master output level", "%", 0.f, 100.f);
		configSwitch(OUTPUT_MODE_PARAM, 0.f, 1.f, 0.f, "Voice output mode", {"Pre-master (dry)", "Post saturation and compressor"});

		for (int i = 0; i < VOICE_COUNT; i++) {
			configInput(TRIG_INPUT + i, string::f("Voice %d trigger input", i + 1));
			configInput(VOCT_INPUT + i, string::f("Voice %d V/Oct input", i + 1));
			configInput(PARAM2_CV_INPUT + i, string::f("Voice %d Param 2 CV input", i + 1));
			configInput(DECAY_CV_INPUT + i, string::f("Voice %d Decay CV input", i + 1));
			configInput(ASSIGN1_CV_INPUT + i, string::f("Voice %d assignable CV 1 input", i + 1));
			configInput(ASSIGN2_CV_INPUT + i, string::f("Voice %d assignable CV 2 input", i + 1));
			configInput(ASSIGN3_CV_INPUT + i, string::f("Voice %d assignable CV 3 input", i + 1));
			configInput(MUTE_CV_INPUT + i, string::f("Voice %d mute CV input", i + 1));
			configOutput(VOICE_OUTPUT + i, string::f("Voice %d audio output", i + 1));
		}
		configOutput(MIX_OUTPUT, "Mono mix output");
		configOutput(POLY_OUTPUT, "Polyphonic output");
		outputs[POLY_OUTPUT].setChannels(VOICE_COUNT);

		initVoices();
	}

	static void setAlgorithmDefaults(VoiceState& v, int algorithm) {
		v.algorithm = clamp(algorithm, 0, ALG_COUNT - 1);
		v.level = 0.8f;
		v.assignDest[0] = DEST_TUNE;
		v.assignDest[1] = DEST_PARAM2;
		v.assignDest[2] = DEST_DECAY;
		v.assignAmount[0] = 0.f;
		v.assignAmount[1] = 0.f;
		v.assignAmount[2] = 0.f;
		switch (v.algorithm) {
			case ALG_PULSE_DRUM:        v.tune = 0.28f; v.param2 = 0.35f; v.decay = 0.35f; break;
			case ALG_FOLD_DRUM_1:       v.tune = 0.32f; v.param2 = 0.45f; v.decay = 0.40f; break;
			case ALG_COMPLEX_PULSE_DRUM:v.tune = 0.36f; v.param2 = 0.40f; v.decay = 0.45f; break;
			case ALG_COMPLEX_SINE_DRUM: v.tune = 0.40f; v.param2 = 0.50f; v.decay = 0.45f; break;
			case ALG_SPACE_SNARE:       v.tune = 0.55f; v.param2 = 0.55f; v.decay = 0.30f; break;
			case ALG_NOISE_CRUSH:       v.tune = 0.50f; v.param2 = 0.60f; v.decay = 0.28f; break;
			case ALG_FOLD_DRUM_2:       v.tune = 0.34f; v.param2 = 0.45f; v.decay = 0.50f; break;
			case ALG_SLAP:              v.tune = 0.52f; v.param2 = 0.55f; v.decay = 0.25f; break;
			default:                    v.tune = 0.5f;  v.param2 = 0.5f;  v.decay = 0.4f;  break;
		}
	}

	void initVoices() {
		for (int i = 0; i < VOICE_COUNT; i++) {
			voices[i] = VoiceState();
			setAlgorithmDefaults(voices[i], i % ALG_COUNT);
			rt[i] = VoiceRuntime();
			rt[i].rng = 0xA341316Cu ^ (uint32_t)(i + 1) * 0x9E3779B9u;
		}
	}

	void onReset() override {
		Module::onReset();
		initVoices();
		lastSelected = -1;
		params[SELECTED_VOICE_PARAM].setValue(0.f);
		syncEditorFromVoice(0);
	}

	void syncEditorFromVoice(int v) {
		v = clamp(v, 0, VOICE_COUNT - 1);
		const VoiceState& s = voices[v];
		params[ALGORITHM_PARAM].setValue((float)s.algorithm);
		params[TUNE_PARAM].setValue(s.tune);
		params[PARAM2_PARAM].setValue(s.param2);
		params[DECAY_PARAM].setValue(s.decay);
		params[LEVEL_PARAM].setValue(s.level);
		params[SELECTED_VOICE_MUTE_PARAM].setValue(s.muted ? 1.f : 0.f);
		params[SELECTED_VOICE_SOLO_PARAM].setValue(s.soloed ? 1.f : 0.f);
		params[ASSIGN_DEST1_PARAM].setValue((float)s.assignDest[0]);
		params[ASSIGN_AMT1_PARAM].setValue(s.assignAmount[0]);
		params[ASSIGN_DEST2_PARAM].setValue((float)s.assignDest[1]);
		params[ASSIGN_AMT2_PARAM].setValue(s.assignAmount[1]);
		params[ASSIGN_DEST3_PARAM].setValue((float)s.assignDest[2]);
		params[ASSIGN_AMT3_PARAM].setValue(s.assignAmount[2]);
	}

	void applyEditorToVoice(int v) {
		v = clamp(v, 0, VOICE_COUNT - 1);
		VoiceState& s = voices[v];
		s.algorithm = clamp((int)std::round(params[ALGORITHM_PARAM].getValue()), 0, ALG_COUNT - 1);
		s.tune = clampf(params[TUNE_PARAM].getValue(), 0.f, 1.f);
		s.param2 = clampf(params[PARAM2_PARAM].getValue(), 0.f, 1.f);
		s.decay = clampf(params[DECAY_PARAM].getValue(), 0.f, 1.f);
		s.level = clampf(params[LEVEL_PARAM].getValue(), 0.f, 1.f);
		s.muted = params[SELECTED_VOICE_MUTE_PARAM].getValue() > 0.5f;
		s.soloed = params[SELECTED_VOICE_SOLO_PARAM].getValue() > 0.5f;
		s.assignDest[0] = clamp((int)std::round(params[ASSIGN_DEST1_PARAM].getValue()), 0, DEST_COUNT - 1);
		s.assignAmount[0] = clampf(params[ASSIGN_AMT1_PARAM].getValue(), -1.f, 1.f);
		s.assignDest[1] = clamp((int)std::round(params[ASSIGN_DEST2_PARAM].getValue()), 0, DEST_COUNT - 1);
		s.assignAmount[1] = clampf(params[ASSIGN_AMT2_PARAM].getValue(), -1.f, 1.f);
		s.assignDest[2] = clamp((int)std::round(params[ASSIGN_DEST3_PARAM].getValue()), 0, DEST_COUNT - 1);
		s.assignAmount[2] = clampf(params[ASSIGN_AMT3_PARAM].getValue(), -1.f, 1.f);
	}

	float noise(VoiceRuntime& r) {
		// xorshift32
		r.rng ^= r.rng << 13;
		r.rng ^= r.rng >> 17;
		r.rng ^= r.rng << 5;
		return ((int32_t)r.rng / 2147483648.f);
	}

	static float softClip(float x, float drive) {
		// drive 0 = clean, 1 = heavy saturation
		if (drive <= 0.0001f) return clampf(x, -1.2f, 1.2f);
		float d = 1.f + drive * 10.f;
		return std::tanh(x * d) / std::tanh(d);
	}

	void process(const ProcessArgs& args) override {
		int sel = selectedVoice();
		if (sel != lastSelected) {
			// editor already holds previous voice values; they were applied continuously
			syncEditorFromVoice(sel);
			lastSelected = sel;
		} else {
			applyEditorToVoice(sel);
		}

		float sat = clampf(params[SATURATION_PARAM].getValue(), 0.f, 1.f);
		float comp = clampf(params[COMPRESSOR_PARAM].getValue(), 0.f, 1.f);
		float master = clampf(params[MASTER_LEVEL_PARAM].getValue(), 0.f, 2.f);
		bool postMode = params[OUTPUT_MODE_PARAM].getValue() > 0.5f;

		float mix = 0.f;

		bool anySolo = false;
		for (int i = 0; i < VOICE_COUNT; i++)
			if (voices[i].soloed) anySolo = true;

		for (int i = 0; i < VOICE_COUNT; i++) {
			VoiceState& v = voices[i];
			VoiceRuntime& r = rt[i];

			float tune = v.tune;
			float p2 = v.param2;
			float dec = v.decay;
			float lev = v.level;

			// Apply dedicated CVs
			float voct = inputs[VOCT_INPUT + i].isConnected() ? inputs[VOCT_INPUT + i].getVoltage() : 0.f;
			if (inputs[PARAM2_CV_INPUT + i].isConnected()) p2 += inputs[PARAM2_CV_INPUT + i].getVoltage() / 10.f;
			if (inputs[DECAY_CV_INPUT + i].isConnected()) dec += inputs[DECAY_CV_INPUT + i].getVoltage() / 10.f;

			// Assignable CV slots
			for (int s = 0; s < ASSIGN_SLOTS; s++) {
				float cv = 0.f;
				if (s == 0) cv = inputs[ASSIGN1_CV_INPUT + i].getVoltage();
				else if (s == 1) cv = inputs[ASSIGN2_CV_INPUT + i].getVoltage();
				else cv = inputs[ASSIGN3_CV_INPUT + i].getVoltage();
				float mod = (cv / 10.f) * v.assignAmount[s];
				switch (v.assignDest[s]) {
					case DEST_TUNE: tune += mod; break;
					case DEST_PARAM2: p2 += mod; break;
					case DEST_DECAY: dec += mod; break;
					case DEST_LEVEL: lev += mod; break;
					default: break;
				}
			}

			tune = clampf(tune, 0.f, 1.f);
			p2 = clampf(p2, 0.f, 1.f);
			dec = clampf(dec, 0.01f, 1.f);
			lev = clampf(lev, 0.f, 1.f);

			// Trigger
			float trigV = inputs[TRIG_INPUT + i].getVoltage();
			bool trig = (trigV >= 1.f) && (r.lastTrig < 1.f);
			r.lastTrig = trigV;
			if (trig) {
				r.env = 1.f;
				r.pitchEnv = 1.f;
				r.phase = 0.f;
				r.phase2 = 0.f;
				r.lp = 0.f;
				r.hp = 0.f;
				// small noise burst seed variation
				r.noise2 = noise(r);
			}

			// Envelopes
			float ampDecaySeconds = 0.01f + dec * dec * 1.8f;
			float pitchDecaySeconds = 0.003f + dec * 0.25f;
			if (v.algorithm == ALG_COMPLEX_PULSE_DRUM || v.algorithm == ALG_COMPLEX_SINE_DRUM) {
				ampDecaySeconds = 0.08f + dec * dec * 0.8f; // more fixed, but still usable
				pitchDecaySeconds = 0.01f + p2 * 0.08f;
			} else if (v.algorithm == ALG_SPACE_SNARE || v.algorithm == ALG_SLAP) {
				ampDecaySeconds = 0.02f + dec * dec * 0.9f;
			} else if (v.algorithm == ALG_NOISE_CRUSH) {
				ampDecaySeconds = 0.01f + dec * dec * 1.2f;
			}
			float envDecay = std::exp(-1.f / (std::max(0.001f, ampDecaySeconds) * args.sampleRate));
			r.env *= envDecay;
			float pitchEnvDecay = std::exp(-1.f / (std::max(0.001f, pitchDecaySeconds) * args.sampleRate));
			r.pitchEnv *= pitchEnvDecay;
			if (r.env < 0.00001f) r.env = 0.f;

			// Base frequency: Tune is a musical control; V/Oct is real 1V/oct.
			float pitchOct = (tune - 0.5f) * 4.f + voct; // +/-2 octaves from center plus V/Oct
			float baseHz = 45.f * std::pow(2.f, pitchOct);
			if (v.algorithm == ALG_SPACE_SNARE) baseHz = 120.f * std::pow(2.f, (tune - 0.5f) * 2.f + voct * 0.5f);
			else if (v.algorithm == ALG_NOISE_CRUSH) baseHz = 100.f * std::pow(2.f, (tune - 0.5f) * 2.f);
			else if (v.algorithm == ALG_SLAP) baseHz = 90.f * std::pow(2.f, (tune - 0.5f) * 2.f + voct * 0.3f);

			float pitchEnvAmt = (0.2f + p2 * 1.2f);
			if (v.algorithm == ALG_FOLD_DRUM_2) pitchEnvAmt = (0.3f + dec * 2.8f);
			if (v.algorithm == ALG_COMPLEX_PULSE_DRUM || v.algorithm == ALG_COMPLEX_SINE_DRUM) pitchEnvAmt = 0.15f + p2 * 0.6f;
			if (v.algorithm == ALG_NOISE_CRUSH || v.algorithm == ALG_SLAP) pitchEnvAmt *= 0.2f;
			float freq = baseHz * (1.f + r.pitchEnv * pitchEnvAmt);
			freq = clampf(freq, 20.f, 12000.f);

			// Oscillator phases
			float phaseInc = freq / args.sampleRate;
			r.phase += phaseInc;
			if (r.phase >= 1.f) r.phase -= std::floor(r.phase);
			float ratio2 = 1.0f + p2 * 3.5f;
			if (v.algorithm == ALG_COMPLEX_PULSE_DRUM) ratio2 = 1.0f + p2 * 4.0f;
			if (v.algorithm == ALG_COMPLEX_SINE_DRUM) ratio2 = 1.0f + p2 * 6.0f;
			if (v.algorithm == ALG_FOLD_DRUM_1) ratio2 = 1.0f + p2 * 2.0f;
			r.phase2 += (freq * ratio2) / args.sampleRate;
			if (r.phase2 >= 1.f) r.phase2 -= std::floor(r.phase2);

			float osc1 = std::sin(2.f * M_PI * r.phase);
			float osc2 = std::sin(2.f * M_PI * r.phase2);
			float n = noise(r);

			float sig = 0.f;
			switch (v.algorithm) {
				case ALG_PULSE_DRUM: {
					// Pulse wave with pitch/FM decay character
					float fmAmt = p2 * 0.15f * r.pitchEnv;
					float p = r.phase + osc2 * fmAmt;
					p -= std::floor(p);
					float pulse = (p < (0.5f - p2 * 0.2f)) ? 1.f : -1.f;
					float body = std::sin(2.f * M_PI * p) * 0.25f;
					sig = (pulse * 0.75f + body) * r.env;
					break;
				}
				case ALG_FOLD_DRUM_1: {
					// Sine wave folded
					float foldAmt = 0.2f + p2 * 1.2f;
					float foldSig = std::sin(2.f * M_PI * r.phase) * (1.f + foldAmt * 2.5f);
					// simple wavefold
					foldSig = std::sin(foldSig * (1.2f + p2 * 2.0f));
					sig = foldSig * r.env;
					break;
				}
				case ALG_COMPLEX_PULSE_DRUM: {
					// Pulse modulated by sine
					float mod = osc2 * (0.1f + p2 * 0.4f);
					float p = r.phase + mod;
					p -= std::floor(p);
					float pulse = (p < 0.5f) ? 1.f : -1.f;
					// subtle shaping
					sig = (pulse * 0.7f + osc1 * 0.3f) * r.env;
					break;
				}
				case ALG_COMPLEX_SINE_DRUM: {
					// Sine FM by sine
					float fmIndex = 0.2f + p2 * 8.0f;
					sig = std::sin(2.f * M_PI * r.phase + osc2 * fmIndex) * r.env;
					break;
				}
				case ALG_SPACE_SNARE: {
					// Sine tone + high-passed noise
					float tone = osc1 * (0.7f - p2 * 0.4f);
					float noiseAmt = 0.25f + p2 * 0.9f;
					float hpCut = clampf(0.01f + p2 * 0.25f, 0.005f, 0.35f);
					r.hp += hpCut * (n - r.hp);
					float hn = n - r.hp;
					// a bit of band emphasis
					r.lp += 0.15f * (hn - r.lp);
					float noiseBand = hn - r.lp * 0.3f;
					sig = (tone + noiseBand * noiseAmt) * r.env;
					break;
				}
				case ALG_NOISE_CRUSH: {
					// Filtered noise + bitcrusher
					float lpCut = clampf(0.02f + (1.f - p2) * 0.5f, 0.005f, 0.8f);
					r.lp += lpCut * (n - r.lp);
					float hpCut = clampf(0.002f + p2 * 0.1f, 0.001f, 0.4f);
					r.hp += hpCut * (r.lp - r.hp);
					float filtered = r.lp - r.hp;
					float steps = 3.f + (1.f - p2) * 28.f;
					float crushed = std::round(filtered * steps) / steps;
					sig = crushed * r.env * 1.4f;
					break;
				}
				case ALG_FOLD_DRUM_2: {
					// Folded sine + attack noise, pitch envelope amount controlled by decay/p2
					float foldAmt = 1.0f + p2 * 3.0f;
					float foldSig = std::sin(2.f * M_PI * r.phase + osc2 * 0.2f) * foldAmt;
					foldSig = std::sin(foldSig);
					float attackNoise = n * r.pitchEnv * (0.15f + p2 * 0.25f);
					sig = (foldSig * 0.85f + attackNoise) * r.env;
					break;
				}
				case ALG_SLAP: {
					// Noisy resonant slap/clap
					float hpCut = clampf(0.01f + p2 * 0.15f, 0.005f, 0.3f);
					r.hp += hpCut * (n - r.hp);
					float hn = n - r.hp;
					// resonant-ish band via two poles
					float bpCut = clampf(0.02f + (1.f - p2) * 0.12f, 0.005f, 0.4f);
					r.lp += bpCut * (hn - r.lp);
					float band = r.lp;
					float tone = std::sin(2.f * M_PI * r.phase * 0.8f) * (0.25f + (1.f - p2) * 0.35f);
					sig = (band * (0.8f + p2 * 1.2f) + tone) * r.env;
					break;
				}
				default: sig = osc1 * r.env; break;
			}

			sig = clampf(sig * lev * 5.f, -10.f, 10.f);
			{
				bool cvMuted = inputs[MUTE_CV_INPUT + i].getVoltage() >= 1.f;
				bool audible = !v.muted && !cvMuted && (!anySolo || v.soloed);
				if (!audible) sig = 0.f;
			}

			float dry = sig;
			float processed = sig;
			// Processing for mix (always) and optionally for individual outputs.
			{
				float driven = (sat <= 0.0001f) ? processed : (softClip(processed / 5.f, sat) * 5.f);
				float outv = driven;
				if (comp > 0.0001f) {
					float levelAbs = std::fabs(driven);
					float threshold = 2.5f;
					if (levelAbs > threshold) {
						float compressed = threshold + (levelAbs - threshold) / (1.f + comp * 6.f);
						outv = driven * (compressed / std::max(0.0001f, levelAbs));
					}
					outv *= (1.f + comp * 0.6f); // makeup gain
				}
				processed = clampf(outv, -10.f, 10.f);
			}

			float voiceOut = postMode ? processed : dry;
			outputs[VOICE_OUTPUT + i].setVoltage(voiceOut);
			outputs[POLY_OUTPUT].setVoltage(voiceOut, i);
			mix += processed; // mix is always post sat/comp
		}

		// Mix is post saturation+compressor+master
		float mixOut = mix / std::sqrt((float)VOICE_COUNT);
		mixOut *= master;
		outputs[MIX_OUTPUT].setVoltage(clampf(mixOut, -10.f, 10.f));
	}

	json_t* dataToJson() override {
		// Apply pending editor changes before save.
		applyEditorToVoice(selectedVoice());

		json_t* rootJ = json_object();
		json_t* voicesJ = json_array();
		for (int i = 0; i < VOICE_COUNT; i++) {
			json_t* vJ = json_object();
			json_object_set_new(vJ, "algorithm", json_integer(voices[i].algorithm));
			json_object_set_new(vJ, "tune", json_real(voices[i].tune));
			json_object_set_new(vJ, "param2", json_real(voices[i].param2));
			json_object_set_new(vJ, "decay", json_real(voices[i].decay));
			json_object_set_new(vJ, "level", json_real(voices[i].level));
			json_object_set_new(vJ, "muted", json_boolean(voices[i].muted));
			json_object_set_new(vJ, "soloed", json_boolean(voices[i].soloed));
			json_t* destsJ = json_array();
			json_t* amtsJ = json_array();
			for (int s = 0; s < ASSIGN_SLOTS; s++) {
				json_array_append_new(destsJ, json_integer(voices[i].assignDest[s]));
				json_array_append_new(amtsJ, json_real(voices[i].assignAmount[s]));
			}
			json_object_set_new(vJ, "assignDest", destsJ);
			json_object_set_new(vJ, "assignAmount", amtsJ);
			json_array_append_new(voicesJ, vJ);
		}
		json_object_set_new(rootJ, "voices", voicesJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		if (!rootJ) return;
		json_t* voicesJ = json_object_get(rootJ, "voices");
		if (voicesJ && json_is_array(voicesJ)) {
			size_t n = std::min((size_t)VOICE_COUNT, json_array_size(voicesJ));
			for (size_t i = 0; i < n; i++) {
				json_t* vJ = json_array_get(voicesJ, i);
				if (!vJ || !json_is_object(vJ)) continue;
				VoiceState& v = voices[(int)i];
				json_t* x;
				x = json_object_get(vJ, "algorithm"); if (x && json_is_integer(x)) v.algorithm = clamp((int)json_integer_value(x), 0, ALG_COUNT - 1);
				x = json_object_get(vJ, "tune"); if (x && (json_is_real(x) || json_is_integer(x))) v.tune = clampf((float)json_number_value(x), 0.f, 1.f);
				x = json_object_get(vJ, "param2"); if (x && (json_is_real(x) || json_is_integer(x))) v.param2 = clampf((float)json_number_value(x), 0.f, 1.f);
				x = json_object_get(vJ, "decay"); if (x && (json_is_real(x) || json_is_integer(x))) v.decay = clampf((float)json_number_value(x), 0.f, 1.f);
				x = json_object_get(vJ, "level"); if (x && (json_is_real(x) || json_is_integer(x))) v.level = clampf((float)json_number_value(x), 0.f, 1.f);
				x = json_object_get(vJ, "muted"); if (x && json_is_boolean(x)) v.muted = json_boolean_value(x);
				x = json_object_get(vJ, "soloed"); if (x && json_is_boolean(x)) v.soloed = json_boolean_value(x);
				json_t* destsJ = json_object_get(vJ, "assignDest");
				json_t* amtsJ = json_object_get(vJ, "assignAmount");
				for (int sIdx = 0; sIdx < ASSIGN_SLOTS; sIdx++) {
					if (destsJ && json_is_array(destsJ) && sIdx < (int)json_array_size(destsJ)) {
						json_t* d = json_array_get(destsJ, sIdx);
						if (d && json_is_integer(d)) v.assignDest[sIdx] = clamp((int)json_integer_value(d), 0, DEST_COUNT - 1);
					}
					if (amtsJ && json_is_array(amtsJ) && sIdx < (int)json_array_size(amtsJ)) {
						json_t* a = json_array_get(amtsJ, sIdx);
						if (a && (json_is_real(a) || json_is_integer(a))) v.assignAmount[sIdx] = clampf((float)json_number_value(a), -1.f, 1.f);
					}
				}
			}
		}
		lastSelected = -1;
	}
};

struct ReadOnlyTextField : ui::TextField {
	std::string lockedText;

	void setLockedText(const std::string& s) {
		if (lockedText == s)
			return;
		lockedText = s;
		setText(s);
	}

	void step() override {
		if (text != lockedText)
			setText(lockedText);
		ui::TextField::step();
	}

	void onSelectText(const SelectTextEvent& e) override {
		(void) e;
	}

	// Read-only status display: never become Rack's selected widget, because
	// while a ui::TextField is selected RackAccess disables its keyboard
	// commands, including Command+Enter for the module menu.
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			// Consuming with a NULL target makes EventState clear selectedWidget.
			e.consume(NULL);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS) {
			// Right-clicking a read-only status display opens the module menu.
			if (ModuleWidget* mw = getAncestorOfType<ModuleWidget>()) {
				if (mw->module) {
					mw->createContextMenu();
					e.consume(this);
					return;
				}
			}
		}
		ui::TextField::onButton(e);
	}

	void onSelectKey(const SelectKeyEvent& e) override {
		// If this field was selected earlier, restore the module menu shortcut.
		bool menuKey = e.isKeyCommand(GLFW_KEY_ENTER, RACK_MOD_CTRL)
			|| e.isKeyCommand(GLFW_KEY_KP_ENTER, RACK_MOD_CTRL);
#if defined ARCH_MAC
		menuKey = menuKey || e.isKeyCommand(GLFW_KEY_ENTER, GLFW_MOD_CONTROL)
			|| e.isKeyCommand(GLFW_KEY_KP_ENTER, GLFW_MOD_CONTROL);
#endif
		if (e.action == GLFW_PRESS && menuKey) {
			APP->event->setSelectedWidget(NULL);
			if (ModuleWidget* mw = getAncestorOfType<ModuleWidget>())
				mw->createContextMenu();
			e.consume(this);
			return;
		}
		ui::TextField::onSelectKey(e);
	}
};


struct FutureDrumsWidget : ModuleWidget {
	ReadOnlyTextField* statusField = NULL;
	FutureDrums* futureModule = NULL;
	struct VoiceClipboard {
		bool has = false;
		FutureDrums::VoiceState voice;
	};
	static VoiceClipboard& clipboard() {
		static VoiceClipboard c;
		return c;
	}
	FutureDrumsWidget(FutureDrums* module) {
		futureModule = module;
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/FutureDrums.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		float x1 = 35.f, x2 = 75.f, x3 = 115.f, x4 = 155.f, x5 = 195.f, x6 = 235.f, x7 = 275.f, x8 = 315.f;

		// Group 1: Voice selection / editor
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(x1, 55.f), module, FutureDrums::SELECTED_VOICE_PARAM));

		// Selected-voice status (tabbable read-only text field, in the
		// empty top-right area right of the editor row).
		statusField = createWidget<ReadOnlyTextField>(Vec(65.f, 44.f));
		statusField->box.size = Vec(92.f, 22.f);
		statusField->placeholder = "Selected voice";
		statusField->setLockedText(module ? module->getStatusText() : "Voice 1 (Pulse Drum)");
		addChild(statusField);

		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(x2, 95.f), module, FutureDrums::ALGORITHM_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x3, 95.f), module, FutureDrums::TUNE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x4, 95.f), module, FutureDrums::PARAM2_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x5, 95.f), module, FutureDrums::DECAY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x6, 95.f), module, FutureDrums::LEVEL_PARAM));
		addParam(createParamCentered<CKSS>(Vec(x7, 95.f), module, FutureDrums::SELECTED_VOICE_MUTE_PARAM));
		addParam(createParamCentered<CKSS>(Vec(x8, 95.f), module, FutureDrums::SELECTED_VOICE_SOLO_PARAM));

		// Group 2: Assignable CV slots
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(x1, 131.f), module, FutureDrums::ASSIGN_DEST1_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x2, 131.f), module, FutureDrums::ASSIGN_AMT1_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(x3, 131.f), module, FutureDrums::ASSIGN_DEST2_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x4, 131.f), module, FutureDrums::ASSIGN_AMT2_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(x5, 131.f), module, FutureDrums::ASSIGN_DEST3_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x6, 131.f), module, FutureDrums::ASSIGN_AMT3_PARAM));

		// Group 3: Per-voice I/O blocks (contiguous per voice)
		for (int i = 0; i < FutureDrums::VOICE_COUNT; i++) {
			float y = 171.f + i * 22.f;
			addInput(createInputCentered<PJ301MPort>(Vec(x1, y), module, FutureDrums::TRIG_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x2, y), module, FutureDrums::VOCT_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x3, y), module, FutureDrums::PARAM2_CV_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x4, y), module, FutureDrums::DECAY_CV_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x5, y), module, FutureDrums::ASSIGN1_CV_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x6, y), module, FutureDrums::ASSIGN2_CV_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x7, y), module, FutureDrums::ASSIGN3_CV_INPUT + i));
			addInput(createInputCentered<PJ301MPort>(Vec(x8, y), module, FutureDrums::MUTE_CV_INPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(Vec(355.f, y), module, FutureDrums::VOICE_OUTPUT + i));
		}

		// Group 4: Master/processing/output
		float my = 352.f;
		addParam(createParamCentered<RoundBlackKnob>(Vec(x1, my), module, FutureDrums::SATURATION_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x2, my), module, FutureDrums::COMPRESSOR_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(x3, my), module, FutureDrums::MASTER_LEVEL_PARAM));
		addParam(createParamCentered<CKSS>(Vec(x4, my), module, FutureDrums::OUTPUT_MODE_PARAM));
		addOutput(createOutputCentered<PJ301MPort>(Vec(x5, my), module, FutureDrums::POLY_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(x8, my), module, FutureDrums::MIX_OUTPUT));
	}

	void step() override {
		ModuleWidget::step();
		if (statusField && futureModule) {
			std::string s = futureModule->getStatusText();
			if (s != statusField->lockedText)
				statusField->setLockedText(s);
		}
	}

	void appendContextMenu(Menu* menu) override {
		FutureDrums* m = dynamic_cast<FutureDrums*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Copy selected voice", "", [=]() {
			int src = m->selectedVoice();
			m->applyEditorToVoice(src);
			clipboard().voice = m->voices[src];
			clipboard().has = true;
		}));
		menu->addChild(createMenuItem("Cut selected voice", "", [=]() {
			int v = m->selectedVoice();
			m->applyEditorToVoice(v);
			clipboard().voice = m->voices[v];
			clipboard().has = true;
			int alg = m->voices[v].algorithm;
			FutureDrums::setAlgorithmDefaults(m->voices[v], alg);
			m->syncEditorFromVoice(v);
		}));
		menu->addChild(createMenuItem("Paste to selected voice", "", [=]() {
			if (!clipboard().has) return;
			int v = m->selectedVoice();
			m->applyEditorToVoice(v);
			m->voices[v] = clipboard().voice;
			m->syncEditorFromVoice(v);
		}));
		menu->addChild(createMenuItem("Copy selected voice settings to all voices", "", [=]() {
			int src = m->selectedVoice();
			m->applyEditorToVoice(src);
			FutureDrums::VoiceState copy = m->voices[src];
			for (int i = 0; i < FutureDrums::VOICE_COUNT; i++) {
				m->voices[i] = copy;
			}
			m->syncEditorFromVoice(src);
		}));
		menu->addChild(createMenuItem("Reset selected voice to algorithm defaults", "", [=]() {
			int v = m->selectedVoice();
			m->applyEditorToVoice(v);
			int alg = m->voices[v].algorithm;
			FutureDrums::setAlgorithmDefaults(m->voices[v], alg);
			m->syncEditorFromVoice(v);
		}));
		menu->addChild(createMenuItem("Reset all voices to defaults", "", [=]() {
			m->initVoices();
			m->syncEditorFromVoice(m->selectedVoice());
		}));
	}
};

Model* modelFutureDrums = createModel<FutureDrums, FutureDrumsWidget>("FutureDrums");
