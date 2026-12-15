// Ejemplos de audio sin Rack: make demo  -> demos/*.wav (48 kHz, 16 bits)
#include "../src/IterumEngine.hpp"
#include <cstdio>
#include <vector>
#include <string>
using namespace iterum;
static void wav(const std::string& path, const std::vector<float>& x) {
	FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
	int n = x.size(), sr = 48000, br = sr * 2, ds = n * 2, rs = 36 + ds; short ch = 1, ba = 2, bits = 16, fmt = 1; int s16 = 16;
	fwrite("RIFF", 1, 4, f); fwrite(&rs, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&s16, 4, 1, f);
	fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
	fwrite("data", 1, 4, f); fwrite(&ds, 4, 1, f);
	for (float v : x) { float c = v / 7.f; c = c > 1 ? 1 : (c < -1 ? -1 : c); short s = (short)(c * 32000); fwrite(&s, 2, 1, f); }
	fclose(f);
}
struct Step { float t; float pitch; };
int main(int argc, char** argv) {
	std::string dir = argc > 1 ? argv[1] : "demos";
	Kernel K;
	struct Demo { const char* name; Controls c; float every; std::vector<float> notes; float secs; };
	std::vector<Demo> demos;
	Controls c;
	c = Controls(); c.mode = SKIN; c.pitch = 0.f; c.envelope = 0.42f; c.lpf = 0.55f; c.bash = 0.25f; c.smash = 0.15f;
	demos.push_back({"1-skin-kick", c, 0.5f, {0}, 4});
	c = Controls(); c.mode = LIQUID; c.pitch = 0.f; c.envelope = 0.5f; c.lpf = 0.5f; c.smash = 0.3f; c.bash = 0.3f;
	demos.push_back({"2-liquid-kick", c, 0.5f, {0}, 4});
	c = Controls(); c.mode = SKIN; c.pitch = 1.f; c.envelope = 0.62f; c.lpf = 0.45f; c.sawMod = 0.35f; c.smash = 0.35f; c.bash = 0.4f;
	demos.push_back({"3-synth-bass", c, 0.25f, {0, 0, 1, 0, 0.583f, 0, 0.25f, 0.833f}, 4});
	c = Controls(); c.mode = SKIN; c.pitch = 3.f; c.envelope = 0.7f; c.lpf = 0.7f; c.sawMod = 0.6f; c.smash = 0.55f; c.deep = 0.35f; c.bash = 0.3f;
	demos.push_back({"4-crunchy-lead", c, 0.25f, {0, 0.25f, 0.583f, 0.833f, 1, 0.833f, 0.583f, 0.25f}, 4});
	c = Controls(); c.mode = METAL; c.pitch = 5.5f; c.envelope = 0.3f; c.lpf = 1.f; c.smash = 0.4f; c.bash = -0.2f;
	demos.push_back({"5-metal-hihat", c, 0.125f, {0}, 4});
	c = Controls(); c.mode = METAL; c.pitch = 3.f; c.envelope = 0.6f; c.lpf = 0.8f; c.smash = 0.25f; c.deep = 0.3f;
	demos.push_back({"6-metal-bell", c, 0.5f, {0, 0.583f, 0.25f, 1}, 4});
	c = Controls(); c.mode = SKIN; c.pitch = 0.5f; c.envelope = 1.f; c.lpf = 0.6f; c.sawMod = 0.25f; c.smash = 0.4f; c.deep = 0.7f;
	demos.push_back({"7-free-running-drone", c, 0.f, {0}, 6});
	for (auto& d : demos) {
		Voice v; std::vector<float> o; int n = (int)(d.secs * 48000), ev = (int)(d.every * 48000); int note = 0;
		for (int i = 0; i < n; i++) {
			bool t = (i == 0) || (ev > 0 && i % ev == 0);
			if (t && ev > 0) { if (i) note++; }
			Controls cc = d.c; cc.pitch += d.notes[note % d.notes.size()];
			if (d.every == 0.f) { cc.smash = d.c.smash + 0.3f * std::sin(i / 48000.f * 0.8f); cc.lpf = d.c.lpf + 0.2f * std::sin(i / 48000.f * 0.37f); }
			v.process(cc, t, 48000.f, K);
			o.push_back(v.out * 6.f);
		}
		wav(dir + "/" + d.name + ".wav", o);
		float pk = 0; for (float s : o) pk = std::fmax(pk, std::fabs(s));
		printf("%s pico %.2f V\n", d.name, pk);
	}
}
