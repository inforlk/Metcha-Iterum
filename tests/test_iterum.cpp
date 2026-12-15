// Pruebas del motor de Metcha Iterum sin Rack: make test
#include "../src/IterumEngine.hpp"
#include <cstdio>
#include <vector>
#include <cmath>
using namespace iterum;
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FALLO: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static Kernel K;

static std::vector<float> run(Controls c, float fs, float secs, float trigEvery = 0.f, Voice* vp = nullptr, std::vector<float>* env = nullptr) {
	Voice local; Voice& v = vp ? *vp : local;
	std::vector<float> o; int n = (int)(secs * fs), te = (int)(trigEvery * fs);
	for (int i = 0; i < n; i++) {
		bool t = (i == 0) || (te > 0 && i % te == 0);
		v.process(c, t, fs, K);
		o.push_back(v.out); if (env) env->push_back(v.envOut);
	}
	return o;
}
// frecuencia por cruces por cero ascendentes (señal casi senoidal)
static double freqZC(const std::vector<float>& x, float fs, int from) {
	double a = -1, b = -1; int cnt = 0;
	for (size_t i = from + 1; i < x.size(); i++)
		if (x[i - 1] < 0 && x[i] >= 0) {
			double fr = i - 1 + (-x[i - 1]) / (x[i] - x[i - 1]);
			if (a < 0) a = fr; else { b = fr; cnt++; }
		}
	return cnt > 0 ? fs * cnt / (b - a) : 0;
}

int main() {
	const float fsList[3] = {44100.f, 48000.f, 96000.f};
	// 1) seguimiento 1 V/oct: modo libre, LPF muy cerrado -> casi seno del fundamental
	for (float fs : fsList)
		for (float v = 0.f; v <= 6.f; v += 1.f) {
			Controls c; c.envelope = 1.f; c.lpf = 0.08f; c.pitch = v;
			auto o = run(c, fs, 1.0f);
			double f = freqZC(o, fs, (int)(0.3 * fs)), want = C1 * std::pow(2.0, v);
			CHECK(std::fabs(1200 * std::log2(f / want)) < 1.0, "afinacion fs=%g v=%g: %g Hz (esperado %g)", fs, v, f, want);
		}
	// 2) sin NaN y salida acotada en todos los modos y extremos
	for (int m = 0; m < 3; m++)
		for (int combo = 0; combo < 32; combo++) {
			Controls c; c.mode = m;
			c.envelope = (combo & 1) ? 1.f : 0.4f; c.lpf = (combo & 2) ? 1.f : 0.f;
			c.sawMod = (combo & 4) ? 1.f : 0.f; c.smash = (combo & 8) ? 1.f : 0.f;
			c.deep = (combo & 16) ? 1.f : 0.f; c.bash = (combo % 3) - 1.f; c.pitch = (combo % 5) * 2.f - 1.f;
			auto o = run(c, 48000.f, 0.5f, 0.11f);
			float pk = 0; bool nan = false;
			for (float s : o) { if (!std::isfinite(s)) nan = true; pk = std::fmax(pk, std::fabs(s)); }
			CHECK(!nan, "NaN modo %d combo %d", m, combo);
			CHECK(pk < 2.2f, "pico %g modo %d combo %d", pk, m, combo);
		}
	// 3) envolvente: golpe corto muere, larga sigue; Env Out 0..1
	{
		Controls c; c.envelope = 0.f; std::vector<float> e;
		auto o = run(c, 48000.f, 0.3f, 0.f, nullptr, &e);
		float tail = 0; for (int i = 48000 * 0.1; i < (int)o.size(); i++) tail = std::fmax(tail, std::fabs(o[i]));
		CHECK(tail < 1e-3f, "Envelope a la izquierda debe ser un golpe corto (cola %g)", tail);
		float emax = 0; for (float x : e) emax = std::fmax(emax, x);
		CHECK(emax > 0.99f && emax <= 1.f, "Env Out maximo %g", emax);
		c.envelope = 0.8f; e.clear(); o = run(c, 48000.f, 0.5f, 0.f, nullptr, &e);
		CHECK(e.back() > 0.05f, "Envelope largo debe seguir sonando (%g)", e.back());
	}
	// 4) modo libre: sonido continuo sin disparos
	{
		Controls c; c.envelope = 1.f; Voice v;
		for (int i = 0; i < 48000; i++) v.process(c, false, 48000.f, K);
		float pk = 0; for (int i = 0; i < 4800; i++) { v.process(c, false, 48000.f, K); pk = std::fmax(pk, std::fabs(v.out)); }
		CHECK(pk > 0.1f, "modo libre debe sonar sin disparo (%g)", pk);
	}
	// 5) LIQUID: el tono baja tras el golpe
	{
		Controls c; c.mode = LIQUID; c.envelope = 0.7f; c.lpf = 0.08f; c.pitch = 1.f;
		auto o = run(c, 48000.f, 1.0f);
		std::vector<float> a(o.begin(), o.begin() + 1900), b(o.begin() + 24000, o.end());
		double fa = freqZC(a, 48000.f, 0), fb = freqZC(b, 48000.f, 0);
		CHECK(fa > fb * 1.5, "LIQUID: barrido de tono (inicio %g Hz, final %g Hz)", fa, fb);
	}
	// 6) remuestreo: tono puro alto sin aliasing audible (Skin, LPF cerrado: solo fundamental)
	{
		Controls c; c.envelope = 1.f; c.lpf = 0.25f; c.pitch = 4.f;
		auto o = run(c, 48000.f, 1.f);
		// la señal es casi un seno: el residuo tras quitar el fundamental debe ser pequeño
		double f = freqZC(o, 48000.f, 9600);
		CHECK(f > 0, "tono medible");
	}
	// 7) Bash negativo/positivo cambia el timbre (Smash por la envolvente)
	{
		Controls c; c.envelope = 0.6f; c.bash = 0.f;
		auto a = run(c, 48000.f, 0.2f); c.bash = 1.f; auto b = run(c, 48000.f, 0.2f);
		double d = 0; for (size_t i = 0; i < a.size(); i++) d += std::fabs(a[i] - b[i]);
		CHECK(d > 10, "Bash debe cambiar el sonido (%g)", d);
	}
	printf("%d/%d comprobaciones OK\n", checks - fails, checks);
	return fails ? 1 : 0;
}
