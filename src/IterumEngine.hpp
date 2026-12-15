// Metcha Iterum: motor de sonido (sin dependencias de Rack).
//
// Voz de percusión/drone basada solo en dientes de sierra:
//   SKIN   6 osciladores aditivos (serie armónica), cada uno con su envolvente
//   LIQUID igual que SKIN + envolvente de tono (barrido hacia abajo)
//   METAL  2 cadenas de 3 osciladores en modulación de fase; cada oscilador es la
//          suma de dos sierras a la misma frecuencia (forma entre sierra y cuadrada)
//
// Como el original, el motor corre a una frecuencia de muestreo VARIABLE que es un
// múltiplo entero de la frecuencia del oscilador más grave: el aliasing cae sobre
// los armónicos del propio sonido. Después se remuestrea a la frecuencia de Rack con
// un filtro sinc-Kaiser de alta calidad (sin aliasing añadido por el remuestreo).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace iterum {

static inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

// ------------------------------------------------------------------ remuestreo
// Núcleo sinc con ventana de Kaiser, en unidades de muestras de salida.
struct Kernel {
	static const int HALF = 10;          // semiancho (muestras de salida)
	static const int RES = 128;          // puntos de tabla por muestra
	float tab[HALF * RES + 2];
	Kernel() { init(0.45f, 6.5f); }
	static double bessel0(double x) {
		double s = 1, t = 1;
		for (int k = 1; k < 40; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
		return s;
	}
	void init(float fc, float beta) {
		const double i0b = bessel0(beta);
		for (int i = 0; i <= HALF * RES + 1; i++) {
			double x = (double)i / RES;
			double r = x / HALF;
			double w = r < 1 ? bessel0(beta * std::sqrt(1 - r * r)) / i0b : 0;
			double a = 2 * M_PI * fc * x;
			double s = x == 0 ? 1.0 : std::sin(a) / a;
			tab[i] = (float)(2 * fc * s * w);
		}
		// normaliza la integral a 1 (ganancia 0 dB en continua)
		double sum = 0;
		for (int i = -HALF * RES; i <= HALF * RES; i++) sum += tab[i < 0 ? -i : i];
		sum /= RES;
		for (float& v : tab) v = (float)(v / sum);
	}
	inline float operator()(float x) const {
		x = std::fabs(x) * RES;
		int i = (int)x;
		if (i >= HALF * RES) return 0.f;
		float f = x - i;
		return tab[i] + (tab[i + 1] - tab[i]) * f;
	}
};

// ------------------------------------------------------------------ controles
enum Mode { SKIN = 0, LIQUID = 1, METAL = 2 };

struct Controls {
	float pitch = 0.f;     // voltios (1 V/oct) sobre C1, incluye BASS/ALTO/TREBLE
	int mode = SKIN;
	float envelope = 0.5f; // 0..1 (arriba del todo = libre)
	float lpf = 1.f;       // 0..1 (arriba del todo = sin filtro)
	float sawMod = 0.f;    // 0..1
	float smash = 0.f;     // 0..1
	float deep = 0.f;      // Profundity 0..1
	float bash = 0.f;      // -1..1 (envolvente -> Smash, Profundity, LPF)
};

static const float FREE_RUN = 0.975f;    // posición de Envelope a partir de la cual es libre
static const float C1 = 32.7032f;

// 6 parciales de SKIN/LIQUID: amplitud y factor de caída (los agudos caen antes)
static const float SK_AMP[6] = {1.f, 0.56f, 0.40f, 0.31f, 0.25f, 0.21f};
static const float SK_DEC[6] = {1.f, 0.66f, 0.48f, 0.38f, 0.31f, 0.26f};
// METAL: dos cadenas (portadora, mod 1, mod 2); relaciones de frecuencia
static const float MT_RATIO[2][3] = {{1.f, 1.4719f, 2.0931f}, {1.5893f, 2.7107f, 3.8317f}};
static const float MT_DEC[2][3] = {{1.f, 0.52f, 0.34f}, {0.82f, 0.45f, 0.29f}};
static const float MT_AMP[2] = {1.f, 0.72f};
static const float MT_INDEX[2][2] = {{0.95f, 0.75f}, {0.85f, 0.65f}};   // ciclos de desplazamiento de fase

struct Voice {
	// --- remuestreo
	static const int BUF = 512, MASK = BUF - 1;
	float xb[BUF];
	double tb[BUF];
	float db[BUF];
	int w = 0;
	double T = 0, tg = 0;

	// --- osciladores
	double ph[6] = {}, ph2[6] = {};
	double inc[6] = {}, inc2[6] = {};
	int N = 0;               // muestras internas por ciclo del oscilador más grave
	int lastMode = -1;

	// --- envolventes y estado
	float env = 0.f;         // envolvente principal 0..1
	bool attack = false;
	float pitchEnv = 0.f;    // LIQUID
	bool trigHigh = false;
	float ic1 = 0, ic2 = 0, jc1 = 0, jc2 = 0;   // filtros (2 x 2 polos)
	float dcx = 0, dcy = 0;
	uint32_t rng = 0x12345678u;
	float jit = 0.f, jitT = 0.f; int jitN = 0;

	// valores por muestra interna (se fijan en cada muestra de salida)
	float amp[6], amp2[6], k = 1, g = 1, fg = 0.5f, fa1 = 0, fa2 = 0, fa3 = 0, byp = 1;
	float mIdx[2][2], cAmp[2], cAmp2[2];
	bool useCopies = false;
	int mode = SKIN;

	// salidas
	float out = 0.f, envOut = 0.f;

	Voice() { reset(); }
	void reset() {
		std::memset(xb, 0, sizeof(xb));
		for (int i = 0; i < BUF; i++) tb[i] = -1e9, db[i] = 0.f;
		w = 0; T = 0; tg = 0; N = 0; env = 0; attack = false; pitchEnv = 0;
		ic1 = ic2 = jc1 = jc2 = 0; dcx = dcy = 0; out = envOut = 0;
		for (int i = 0; i < 6; i++) ph[i] = 0, ph2[i] = 0.5;
	}
	inline float rnd() { rng = rng * 1664525u + 1013904223u; return (int32_t)rng * (1.f / 2147483648.f); }

	void trigger(bool free) {
		attack = true;
		pitchEnv = 1.f;
		// reinicio duro de fase: siempre en modo libre; en modo envolvente solo si el
		// sonido ya se ha apagado (sin clic y golpe siempre igual)
		if (free || env < 0.003f)
			for (int i = 0; i < 6; i++) ph[i] = 0, ph2[i] = 0.5;
	}

	// sierra con Saw Mod: Frac((2s+1)*x)
	inline float saw(double p) const {
		float x = (float)p * k;
		return 2.f * (x - (float)(int)x) - 1.f;
	}
	inline float metalWave(double p) const {
		float x = (float)p * k, y = x + 0.5f * k;
		float a = x - (float)(int)x, b = y - (float)(int)y;
		return (2.f * a - 1.f - 0.55f * (2.f * b - 1.f)) * (1.f / 1.55f);
	}
	static inline double wrap1(double p) { p += 4.0; return p - (double)(int)p; }   // p > -4

	inline float genInternal() {
		float s = 0.f;
		if (mode != METAL) {
			for (int i = 0; i < 6; i++) {
				ph[i] += inc[i]; if (ph[i] >= 1.0) ph[i] -= 1.0;
				s += amp[i] * saw(ph[i]);
			}
			if (useCopies)
				for (int i = 0; i < 6; i++) {
					ph2[i] += inc2[i]; if (ph2[i] >= 1.0) ph2[i] -= 1.0;
					s += amp2[i] * saw(ph2[i]);
				}
		} else {
			for (int c = 0; c < 2; c++) {
				double* p = ph + 3 * c;
				const double* in = inc + 3 * c;
				for (int j = 0; j < 3; j++) { p[j] += in[j]; if (p[j] >= 1.0) p[j] -= 1.0; }
				float m2 = metalWave(p[2]);
				float m1 = metalWave(wrap1(p[1] + mIdx[c][1] * m2));
				double pm = mIdx[c][0] * m1;
				s += cAmp[c] * metalWave(wrap1(p[0] + pm));
				if (useCopies) {
					ph2[c] += inc2[c]; if (ph2[c] >= 1.0) ph2[c] -= 1.0;
					s += cAmp2[c] * metalWave(wrap1(ph2[c] + pm));
				}
			}
		}
		// SMASH: destructor por módulo (envuelve la onda en [-1, 1))
		float y = s * g;
		y -= 2.f * std::floor((y + 1.f) * 0.5f);
		// LPF: dos filtros de 2 polos sin resonancia, siguen al tono
		float v3 = y - ic2;
		float v1 = fa1 * ic1 + fa2 * v3;
		float v2 = ic2 + fa2 * ic1 + fa3 * v3;
		ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
		v3 = v2 - jc2;
		v1 = fa1 * jc1 + fa2 * v3;
		float l2 = jc2 + fa2 * jc1 + fa3 * v3;
		jc1 = 2 * v1 - jc1; jc2 = 2 * l2 - jc2;
		return l2 + (y - l2) * byp;
	}

	// Una muestra de salida. fs = frecuencia de Rack.
	void process(const Controls& c, bool trigIn, float fs, const Kernel& K) {
		const float dtOut = 1.f / fs;
		// ---- disparo (Schmitt hecho fuera: trigIn ya es un flanco)
		const bool free = c.envelope >= FREE_RUN;
		if (trigIn) trigger(free);

		// ---- envolvente AD principal
		float e = clamp01(c.envelope / FREE_RUN);
		float t60 = 0.006f * std::pow(1000.f, e);          // 6 ms .. 6 s
		if (free) t60 = 6.f;
		if (attack) {
			env += dtOut / 0.0004f;                           // ataque 0.4 ms (golpe)
			if (env >= 1.f) { env = 1.f; attack = false; }
		} else {
			env *= std::exp(-6.9078f * dtOut / t60);
			if (env < 1e-6f) env = 0.f;
		}
		envOut = env;

		// ---- Bash: envolvente -> Smash, Profundity, LPF (atenuversor)
		const float mod = c.bash * env;
		const float smash = clamp01(c.smash + mod);
		const float deep = clamp01(c.deep + mod);
		const float lpf = clamp01(c.lpf + mod);

		// ---- tono
		mode = c.mode;
		float f0 = C1 * std::exp2(clampf(c.pitch, -3.f, 9.5f));
		if (mode == LIQUID) {
			float tp = clampf(0.2f * t60, 0.012f, 0.5f);
			pitchEnv *= std::exp(-6.9078f * dtOut / tp);
			f0 *= std::exp2(2.2f * pitchEnv);
		}
		f0 = clampf(f0, 2.f, 14000.f);

		// frecuencia interna = N * f0, mantenida entre lo y hi veces la de Rack
		const float lo = fs >= 88000.f ? 1.2f * fs : 1.6f * fs, hi = lo * 2.2f;
		bool reinc = mode != lastMode;
		if (N <= 0 || N * f0 < lo || N * f0 > hi) {
			N = (int)std::ceil(1.4f * lo / f0);
			if (N < 2) N = 2;
			reinc = true;
		}

		// ---- Profundity: copias desfasadas + muestreo con deriva aleatoria
		useCopies = deep > 0.002f;
		if (--jitN <= 0) { jitT = rnd(); jitN = (int)(fs * (0.035f + 0.05f * (rnd() * 0.5f + 0.5f))); }
		jit += (jitT - jit) * (40.f * dtOut);
		const float drift = deep * deep * 0.018f * jit;
		const double dt = (double)fs / ((double)N * f0) * (1.0 + drift);

		if (reinc || useCopies) {
			const float det = 0.0075f * deep;
			if (mode != METAL)
				for (int i = 0; i < 6; i++) {
					inc[i] = (double)(i + 1) / N;
					inc2[i] = inc[i] * (1.0 + det * ((i & 1) ? -1.0 : 1.0) * (1.0 + 0.25 * i));
				}
			else
				for (int ch = 0; ch < 2; ch++) {
					for (int j = 0; j < 3; j++) inc[3 * ch + j] = (double)MT_RATIO[ch][j] / N;
					inc2[ch] = inc[3 * ch] * (1.0 + det * (ch ? -1.0 : 1.0));
				}
			if (mode != lastMode && lastMode >= 0) {
				for (int i = 0; i < 6; i++) ph2[i] = wrap1(ph[i] + 0.5);
			}
			lastMode = mode;
		}

		// ---- parámetros lentos: cada 4 muestras (o al cambiar algo importante)
		if (reinc || trigIn || (++ctl & 3) == 1) slowUpdate(c, free, deep, smash, lpf);
		genBlock(dt, free, dtOut, K);
	}

	int ctl = 0;
	void slowUpdate(const Controls& c, bool free, float deep, float smash, float lpf) {
		// ---- amplitudes por oscilador (cada uno con su envolvente relativa)
		const float le = std::log(env > 1e-6f ? env : 1e-6f);
		auto rel = [&](float m) { return free ? 1.f : std::exp(le * (1.f / m - 1.f)); };
		const float mix = 0.5f * deep;
		if (mode != METAL) {
			const float norm = 1.f / 3.23f;
			for (int i = 0; i < 6; i++) {
				float a = SK_AMP[i] * rel(SK_DEC[i]) * norm;
				amp[i] = a * (1.f - mix);
				amp2[i] = a * mix;
			}
		} else {
			const float norm = 1.f / 1.72f;
			for (int ch = 0; ch < 2; ch++) {
				float a = MT_AMP[ch] * rel(MT_DEC[ch][0]) * norm;
				cAmp[ch] = a * (1.f - mix); cAmp2[ch] = a * mix;
				mIdx[ch][0] = MT_INDEX[ch][0] * rel(MT_DEC[ch][1]);
				mIdx[ch][1] = MT_INDEX[ch][1] * rel(MT_DEC[ch][2]);
			}
		}
		k = 1.f + 2.f * clampf(c.sawMod, 0.f, 1.25f);
		g = 1.f + 11.f * smash * smash;

		// LPF: corte = f0 * 2^(9.5*lpf - 0.5); g = tan(pi fc / Fi) = tan(pi * mult / N)
		byp = clamp01((lpf - 0.94f) / 0.05f);
		{
			float r = std::exp2(9.5f * lpf - 0.5f) / N;
			r = clampf(r, 1e-6f, 0.45f);
			float gg = std::tan((float)M_PI * r);
			const float kk = 2.f;   // sin resonancia
			fa1 = 1.f / (1.f + gg * (gg + kk)); fa2 = gg * fa1; fa3 = gg * fa2;
		}

	}

	void genBlock(double dt, bool free, float dtOut, const Kernel& K) {
		// ---- genera muestras internas hasta el instante actual
		T += 1.0;
		while (tg < T) {
			xb[w] = genInternal();
			tb[w] = tg; db[w] = (float)dt;
			w = (w + 1) & MASK;
			tg += dt;
		}
		// ---- remuestreo: salida centrada en T - HALF (latencia de 10 muestras)
		const double tc = T - Kernel::HALF;
		float acc = 0.f;
		int idx = (w - 1) & MASK;
		for (int n = 0; n < BUF - 1; n++) {
			float d = (float)(tb[idx] - tc);
			if (d <= -(float)Kernel::HALF) break;
			acc += xb[idx] * db[idx] * K(d);
			idx = (idx - 1) & MASK;
		}
		// evita que el tiempo absoluto crezca sin límite
		if (T > 1e6) {
			T -= 1e6; tg -= 1e6;
			for (int i = 0; i < BUF; i++) tb[i] -= 1e6;
		}

		// ---- VCA (en modo libre la envolvente no toca el volumen) + bloqueo de DC
		const float vca = free ? 1.f : envDelayed(env);
		float y = acc * vca;
		float hp = y - dcx + (1.f - 50.27f * dtOut) * dcy;   // ~8 Hz
		dcx = y; dcy = hp;
		out = hp;
	}

	// la envolvente se retrasa lo mismo que el remuestreo para que el golpe no se adelante
	float envHist[32] = {}; int eh = 0;
	inline float envDelayed(float e) {
		envHist[eh] = e; eh = (eh + 1) & 31;
		return envHist[(eh - 1 - Kernel::HALF) & 31];
	}
};

} // namespace iterum
