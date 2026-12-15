#include "plugin.hpp"
#include "IterumEngine.hpp"
#include "IterumLayout.hpp"

namespace L = iterum_layout;

static const iterum::Kernel& kernel() {
	static const iterum::Kernel k;
	return k;
}

struct MetchaIterum : Module {
	enum ParamId {
		PITCH_PARAM, ENV_PARAM, LPF_PARAM, BASH_PARAM, SAWMOD_PARAM, SMASH_PARAM, DEEP_PARAM,
		SLM_PARAM, BAT_PARAM, HIT_L_PARAM, HIT_R_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		PITCH_INPUT, ENV_INPUT, SLM_INPUT, BAT_INPUT, BASH_INPUT, LPF_INPUT, SAWMOD_INPUT,
		DEEP_INPUT, SMASH_INPUT, TRIG_INPUT,
		INPUTS_LEN
	};
	enum OutputId { ENV_OUTPUT, OUT_OUTPUT, OUTPUTS_LEN };
	enum LightId {
		TRIG_LIGHT_L, TRIG_LIGHT_R, HIT_LIGHT_L, HIT_LIGHT_R,
		ENUMS(SLM_LIGHT, 3), ENUMS(BAT_LIGHT, 3),
		LIGHTS_LEN
	};

	iterum::Voice voices[16];
	dsp::SchmittTrigger trig[16];
	dsp::BooleanTrigger slmBtn, batBtn, hitBtn;
	int slm = 0, bat = 0;           // SKIN/LIQUID/METAL y BASS/ALTO/TREBLE
	bool semitones = false;         // knob Pitch en semitonos (como girar pulsando el encoder)
	float boot = 1.2f;              // rojo/rojo al arrancar
	float hitFlash = 0.f, outPeak = 0.f;
	int channels = 1;
	dsp::ClockDivider lightDiv;

	MetchaIterum() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(PITCH_PARAM, -2.f, 5.f, 1.f, "Pitch", " Hz", 2.f, iterum::C1);
		configParam(ENV_PARAM, 0.f, 1.f, 0.5f, "Envelope (decay; fully clockwise = free running)", "%", 0.f, 100.f);
		configParam(LPF_PARAM, 0.f, 1.f, 1.f, "LPF (fully clockwise = off)", "%", 0.f, 100.f);
		configParam(BASH_PARAM, -1.f, 1.f, 0.f, "Bash (envelope to Smash, Profundity and LPF)", "%", 0.f, 100.f);
		configParam(SAWMOD_PARAM, 0.f, 1.f, 0.f, "Saw Mod", "%", 0.f, 100.f);
		configParam(SMASH_PARAM, 0.f, 1.f, 0.f, "Smash", "%", 0.f, 100.f);
		configParam(DEEP_PARAM, 0.f, 1.f, 0.f, "Profundity", "%", 0.f, 100.f);
		configButton(SLM_PARAM, "Skin / Liquid / Metal");
		configButton(BAT_PARAM, "Bass / Alto / Treble");
		configButton(HIT_L_PARAM, "Hit");
		configButton(HIT_R_PARAM, "Hit");
		configInput(PITCH_INPUT, "Pitch (1 V/oct)");
		configInput(ENV_INPUT, "Envelope CV (0-5 V)");
		configInput(SLM_INPUT, "Skin / Liquid / Metal CV (0-5 V)");
		configInput(BAT_INPUT, "Bass / Alto / Treble CV (0-5 V)");
		configInput(BASH_INPUT, "Bash CV (-5..5 V)");
		configInput(LPF_INPUT, "LPF CV (0-5 V)");
		configInput(SAWMOD_INPUT, "Saw Mod CV (0-5 V)");
		configInput(DEEP_INPUT, "Profundity CV (0-5 V)");
		configInput(SMASH_INPUT, "Smash CV (0-5 V)");
		configInput(TRIG_INPUT, "Trig");
		configOutput(ENV_OUTPUT, "Envelope (0-5 V)");
		configOutput(OUT_OUTPUT, "Audio");
		configLight(TRIG_LIGHT_L, "Envelope");
		configLight(TRIG_LIGHT_R, "Output level");
		configLight(HIT_LIGHT_L, "Hit");
		configLight(HIT_LIGHT_R, "Hit");
		configLight(SLM_LIGHT, "Skin (green) / Liquid (amber) / Metal (red)");
		configLight(BAT_LIGHT, "Bass (green) / Alto (amber) / Treble (red)");
		lightDiv.setDivision(64);
	}

	void onReset() override {
		slm = bat = 0; semitones = false;
		for (auto& v : voices) v.reset();
	}

	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "slm", json_integer(slm));
		json_object_set_new(r, "bat", json_integer(bat));
		json_object_set_new(r, "semitones", json_boolean(semitones));
		return r;
	}
	void dataFromJson(json_t* r) override {
		if (json_t* j = json_object_get(r, "slm")) slm = clamp((int)json_integer_value(j), 0, 2);
		if (json_t* j = json_object_get(r, "bat")) bat = clamp((int)json_integer_value(j), 0, 2);
		if (json_t* j = json_object_get(r, "semitones")) semitones = json_boolean_value(j);
	}

	static int cvStep(float v) { return clamp((int)(clamp(v, 0.f, 5.f) * (3.f / 5.f)), 0, 2); }
	float cv(int in, int c, float scale = 0.2f) { return inputs[in].getPolyVoltage(c) * scale; }

	void process(const ProcessArgs& args) override {
		if (slmBtn.process(params[SLM_PARAM].getValue() > 0.f)) slm = (slm + 1) % 3;
		if (batBtn.process(params[BAT_PARAM].getValue() > 0.f)) bat = (bat + 1) % 3;
		const bool hit = hitBtn.process(params[HIT_L_PARAM].getValue() > 0.f || params[HIT_R_PARAM].getValue() > 0.f);

		channels = std::max(1, std::max(inputs[PITCH_INPUT].getChannels(), inputs[TRIG_INPUT].getChannels()));
		float pk = params[PITCH_PARAM].getValue();
		if (semitones) pk = std::round(pk * 12.f) / 12.f;
		const float env = params[ENV_PARAM].getValue(), lpf = params[LPF_PARAM].getValue();
		const float bash = params[BASH_PARAM].getValue(), saw = params[SAWMOD_PARAM].getValue();
		const float smash = params[SMASH_PARAM].getValue(), deep = params[DEEP_PARAM].getValue();
		const iterum::Kernel& K = kernel();
		bool anyTrig = hit;

		for (int c = 0; c < channels; c++) {
			iterum::Controls ct;
			int b = bat, m = slm;
			if (inputs[BAT_INPUT].isConnected()) b = (b + cvStep(inputs[BAT_INPUT].getPolyVoltage(c))) % 3;
			if (inputs[SLM_INPUT].isConnected()) m = (m + cvStep(inputs[SLM_INPUT].getPolyVoltage(c))) % 3;
			ct.mode = m;
			ct.pitch = pk + inputs[PITCH_INPUT].getPolyVoltage(c) + 2.f * b;
			ct.envelope = clamp(env + cv(ENV_INPUT, c), 0.f, 1.f);
			ct.lpf = clamp(lpf + cv(LPF_INPUT, c), 0.f, 1.f);
			ct.bash = clamp(bash + cv(BASH_INPUT, c), -1.f, 1.f);
			ct.sawMod = clamp(saw + cv(SAWMOD_INPUT, c), 0.f, 1.25f);
			ct.smash = clamp(smash + cv(SMASH_INPUT, c), 0.f, 1.f);
			ct.deep = clamp(deep + cv(DEEP_INPUT, c), 0.f, 1.f);
			bool t = trig[c].process(inputs[TRIG_INPUT].getPolyVoltage(c), 0.6f, 1.8f) || hit;
			anyTrig |= t;
			iterum::Voice& v = voices[c];
			v.process(ct, t, args.sampleRate, K);
			outputs[OUT_OUTPUT].setVoltage(6.f * v.out, c);
			outputs[ENV_OUTPUT].setVoltage(5.f * v.envOut, c);
		}
		outputs[OUT_OUTPUT].setChannels(channels);
		outputs[ENV_OUTPUT].setChannels(channels);

		// ---- luces
		if (anyTrig) hitFlash = 1.f;
		outPeak = std::max(std::fabs(voices[0].out) * 1.2f, outPeak);
		if (lightDiv.process()) {
			const float dt = args.sampleTime * lightDiv.getDivision();
			hitFlash *= std::exp(-dt / 0.06f);
			outPeak *= std::exp(-dt / 0.08f);
			if (boot > 0.f) boot -= dt;
			if (boot > 0.f) {
				lights[TRIG_LIGHT_L].setBrightness(1.f);
				lights[TRIG_LIGHT_R].setBrightness(1.f);
			} else {
				lights[TRIG_LIGHT_L].setBrightness(voices[0].envOut);
				lights[TRIG_LIGHT_R].setBrightness(std::min(outPeak, 1.f));
			}
			lights[HIT_LIGHT_L].setBrightness(std::max(hitFlash, params[HIT_L_PARAM].getValue()));
			lights[HIT_LIGHT_R].setBrightness(std::max(hitFlash, params[HIT_R_PARAM].getValue()));
			int m = slm, b = bat;
			if (inputs[SLM_INPUT].isConnected()) m = (m + cvStep(inputs[SLM_INPUT].getVoltage(0))) % 3;
			if (inputs[BAT_INPUT].isConnected()) b = (b + cvStep(inputs[BAT_INPUT].getVoltage(0))) % 3;
			setRGB(SLM_LIGHT, m);
			setRGB(BAT_LIGHT, b);
		}
	}
	void setRGB(int id, int state) {
		// verde / ámbar / rojo
		static const float C[3][3] = {{0.56f, 1.f, 0.25f}, {1.f, 0.62f, 0.f}, {1.f, 0.08f, 0.05f}};
		for (int i = 0; i < 3; i++) lights[id + i].setBrightness(C[state][i]);
	}
};

// ------------------------------------------------------------------ componentes
static std::shared_ptr<window::Svg> compSvg(const std::string& name) {
	return Svg::load(asset::plugin(pluginInstance, "res/components/" + name + ".svg"));
}
struct IterumKnob : app::SvgKnob {
	IterumKnob() {
		minAngle = -0.75f * M_PI;
		maxAngle = 0.75f * M_PI;
		shadow->opacity = 0.f;
		setSvg(compSvg("IterumKnob"));
	}
};
struct IterumButton : app::SvgSwitch {
	IterumButton() {
		momentary = true;
		shadow->opacity = 0.f;
		addFrame(compSvg("IterumButton_0"));
		addFrame(compSvg("IterumButton_1"));
	}
};
struct IterumJack : app::SvgPort {
	IterumJack() {
		shadow->opacity = 0.f;
		setSvg(compSvg("IterumJack"));
	}
};
// botón invisible sobre los LEDs naranjas de HIT
struct HitPad : app::Switch {
	HitPad() {
		momentary = true;
		box.size = mm2px(Vec(5.2f, 5.2f));
	}
};
// LEDs redondos del tamaño del original (3.5 mm)
template <typename TBase>
struct IterumLed : TBase {
	IterumLed() {
		this->box.size = mm2px(Vec(3.5f, 3.5f));
		this->borderColor = nvgRGBA(0, 0, 0, 0);
	}
};
struct PureRedLight : GrayModuleLightWidget {
	PureRedLight() { addBaseColor(nvgRGB(0xff, 0x00, 0x00)); bgColor = nvgRGB(0x40, 0x06, 0x06); }
};
struct OrangeLight : GrayModuleLightWidget {
	OrangeLight() { addBaseColor(nvgRGB(0xff, 0x75, 0x00)); bgColor = nvgRGB(0x40, 0x20, 0x04); }
};
struct IterumRGBLight : GrayModuleLightWidget {
	IterumRGBLight() {
		addBaseColor(nvgRGB(0xff, 0x00, 0x00));
		addBaseColor(nvgRGB(0x00, 0xff, 0x00));
		addBaseColor(nvgRGB(0x00, 0x00, 0xff));
		bgColor = nvgRGB(0x1c, 0x22, 0x18);
	}
};

static Vec mmv(const float* p) { return mm2px(Vec(p[0], p[1])); }

struct MetchaIterumWidget : ModuleWidget {
	MetchaIterumWidget(MetchaIterum* module) {
		setModule(module);
		using M = MetchaIterum;
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MetchaIterum.svg")));

		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addParam(createParamCentered<IterumKnob>(mmv(L::PITCH_PARAM), module, M::PITCH_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::ENV_PARAM), module, M::ENV_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::LPF_PARAM), module, M::LPF_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::BASH_PARAM), module, M::BASH_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::SAWMOD_PARAM), module, M::SAWMOD_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::SMASH_PARAM), module, M::SMASH_PARAM));
		addParam(createParamCentered<IterumKnob>(mmv(L::DEEP_PARAM), module, M::DEEP_PARAM));
		addParam(createParamCentered<IterumButton>(mmv(L::SLM_PARAM), module, M::SLM_PARAM));
		addParam(createParamCentered<IterumButton>(mmv(L::BAT_PARAM), module, M::BAT_PARAM));

		addInput(createInputCentered<IterumJack>(mmv(L::PITCH_INPUT), module, M::PITCH_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::ENV_INPUT), module, M::ENV_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::SLM_INPUT), module, M::SLM_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::BAT_INPUT), module, M::BAT_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::BASH_INPUT), module, M::BASH_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::LPF_INPUT), module, M::LPF_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::SAWMOD_INPUT), module, M::SAWMOD_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::DEEP_INPUT), module, M::DEEP_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::SMASH_INPUT), module, M::SMASH_INPUT));
		addInput(createInputCentered<IterumJack>(mmv(L::TRIG_INPUT), module, M::TRIG_INPUT));
		addOutput(createOutputCentered<IterumJack>(mmv(L::ENV_OUTPUT), module, M::ENV_OUTPUT));
		addOutput(createOutputCentered<IterumJack>(mmv(L::OUT_OUTPUT), module, M::OUT_OUTPUT));

		addChild(createLightCentered<IterumLed<PureRedLight>>(mmv(L::TRIG_LIGHT_L), module, M::TRIG_LIGHT_L));
		addChild(createLightCentered<IterumLed<PureRedLight>>(mmv(L::TRIG_LIGHT_R), module, M::TRIG_LIGHT_R));
		addChild(createLightCentered<IterumLed<OrangeLight>>(mmv(L::HIT_LIGHT_L), module, M::HIT_LIGHT_L));
		addChild(createLightCentered<IterumLed<OrangeLight>>(mmv(L::HIT_LIGHT_R), module, M::HIT_LIGHT_R));
		addChild(createLightCentered<IterumLed<IterumRGBLight>>(mmv(L::SLM_LIGHT), module, M::SLM_LIGHT));
		addChild(createLightCentered<IterumLed<IterumRGBLight>>(mmv(L::BAT_LIGHT), module, M::BAT_LIGHT));
		addParam(createParamCentered<HitPad>(mmv(L::HIT_LIGHT_L), module, M::HIT_L_PARAM));
		addParam(createParamCentered<HitPad>(mmv(L::HIT_LIGHT_R), module, M::HIT_R_PARAM));
	}

	void appendContextMenu(Menu* menu) override {
		MetchaIterum* m = getModule<MetchaIterum>();
		menu->addChild(new MenuSeparator);
		menu->addChild(createBoolPtrMenuItem("Pitch knob in semitone steps", "", &m->semitones));
		menu->addChild(createIndexSubmenuItem("Skin / Liquid / Metal", {"Skin", "Liquid", "Metal"},
			[=]() { return m->slm; }, [=](int i) { m->slm = i; }));
		menu->addChild(createIndexSubmenuItem("Bass / Alto / Treble", {"Bass", "Alto", "Treble"},
			[=]() { return m->bat; }, [=](int i) { m->bat = i; }));
	}
};

Model* modelMetchaIterum = createModel<MetchaIterum, MetchaIterumWidget>("MetchaIterum");
