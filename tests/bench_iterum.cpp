// Medida de CPU del motor (una voz, 48 kHz): make bench
#include "../src/IterumEngine.hpp"
#include <chrono>
#include <cstdio>
using namespace iterum;
int main() {
	Kernel K; const float fs = 48000.f; const int n = 48000 * 10;
	const char* names[3] = {"SKIN", "LIQUID", "METAL"};
	for (int m = 0; m < 3; m++)
		for (int deep = 0; deep < 2; deep++) {
			Voice v; Controls c; c.mode = m; c.envelope = 0.8f; c.lpf = 0.6f; c.smash = 0.5f; c.sawMod = 0.3f; c.deep = deep ? 0.6f : 0.f; c.bash = 0.3f;
			float sink = 0; auto t0 = std::chrono::steady_clock::now();
			for (int i = 0; i < n; i++) { c.pitch = (i / 24000) % 6; v.process(c, i % 24000 == 0, fs, K); sink += v.out; }
			double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
			printf("%-6s profundity %s: %.2f %% de un nucleo (%.0f ns/muestra) %g\n", names[m], deep ? "si" : "no", 100 * s / 10, 1e9 * s / n, sink * 0);
		}
}
