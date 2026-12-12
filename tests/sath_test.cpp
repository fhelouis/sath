// FCP SATH - prove del motore
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

#include "sath/Presets.h"
#include "sath/Sath.h"

using namespace sath;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FALLITA: "); std::printf(__VA_ARGS__); std::printf("\n"); } \
                           else { std::printf("ok: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<float> sine(double fs, double f, double db, double sec) {
    std::vector<float> x(size_t(fs * sec));
    const double a = dbToLin(db) * std::sqrt(2.0);
    for (size_t i = 0; i < x.size(); ++i) x[i] = float(a * std::sin(2 * kPi * f * double(i) / fs));
    return x;
}
// ampiezza della componente a frequenza f (DFT su un tratto, finestra di Hann), in dB rispetto a un seno di ampiezza 1
static double toneDb(const std::vector<float>& x, double fs, double f, size_t from, size_t n) {
    double re = 0, im = 0, w = 0;
    for (size_t i = 0; i < n; ++i) {
        const double h = 0.5 - 0.5 * std::cos(2 * kPi * double(i) / double(n - 1));
        const double t = double(i) / fs;
        re += h * x[from + i] * std::cos(2 * kPi * f * t);
        im += h * x[from + i] * std::sin(2 * kPi * f * t);
        w += h;
    }
    return 20 * std::log10(2 * std::sqrt(re * re + im * im) / w + 1e-30);
}
static double rmsDb(const std::vector<float>& x, size_t from, size_t n) {
    double s = 0;
    for (size_t i = from; i < from + n; ++i) s += double(x[i]) * x[i];
    return 10 * std::log10(s / double(n) + 1e-30);
}
static std::vector<std::vector<float>> run(const std::vector<float>& mono, double fs, const Params& p, int ch = 2) {
    std::vector<std::vector<float>> io(size_t(ch), mono);
    render(io, fs, p, layoutFor(ch));
    return io;
}

int main() {
    const double fs = 48000;
    const size_t a = size_t(fs * 2), n = size_t(fs * 1);  // si misura da 2 s a 3 s (Ride e Match assestati)

    // 1. Mix 0: la somma delle tre bande e' piatta (passa-tutto): stesso livello a ogni frequenza
    {
        Params p; p[pMix] = 0; p[pMatch] = 0;
        double worst = 0;
        for (double f : {60.0, 150.0, 230.0, 400.0, 1000.0, 5000.0, 12000.0}) {
            auto x = sine(fs, f, -18, 3.2);
            auto y = run(x, fs, p);
            worst = std::max(worst, std::fabs(rmsDb(y[0], a, n) - rmsDb(x, a, n)));
        }
        CHECK(worst < 0.02, "Mix 0: risposta piatta (scarto massimo %.4f dB)", worst);
    }
    // 2. Active spento: esce l'ingresso, identico (latenza compensata dal render)
    {
        Params p; p[pActive] = 0; p[pDrive] = 30;
        std::mt19937 rng(3);
        std::normal_distribution<double> g(0, 0.1);
        std::vector<float> x(static_cast<size_t>(fs));
        for (auto& v : x) v = float(g(rng));
        auto y = run(x, fs, p);
        double m = 0;
        for (size_t i = 0; i < x.size(); ++i) m = std::max(m, double(std::fabs(y[0][i] - x[i])));
        CHECK(m == 0, "Active spento: uscita identica all'ingresso (scarto %.3g)", m);
    }
    // 3. Un tono fuori dalla zona del corpo (3 kHz) non viene saturato: niente armoniche, livello uguale
    {
        Params p; p[pDrive] = 36; p[pStyle] = kFuzz; p[pMix] = 100; p[pMatch] = 0;
        auto x = sine(fs, 3000, -12, 3.2);
        auto y = run(x, fs, p);
        const double f0 = toneDb(y[0], fs, 3000, a, n), h2 = toneDb(y[0], fs, 6000, a, n), h3 = toneDb(y[0], fs, 9000, a, n);
        CHECK(std::fabs(f0 - toneDb(x, fs, 3000, a, n)) < 0.1 && h2 - f0 < -70 && h3 - f0 < -70,
              "3 kHz con Drive 36 Fuzz: livello %+.2f dB, H2 %.1f dB, H3 %.1f dB", f0 - toneDb(x, fs, 3000, a, n), h2 - f0, h3 - f0);
    }
    // 4. Il corpo (230 Hz) si satura; le armoniche restano sotto Harmonics
    for (int st = 0; st < kNumStyles; ++st) {
        Params p; p[pDrive] = 24; p[pStyle] = st; p[pMix] = 100; p[pMatch] = 0; p[pHarmonics] = 2500;
        auto x = sine(fs, 230, -18, 3.2);
        auto y = run(x, fs, p);
        const double f0 = toneDb(y[0], fs, 230, a, n);
        double low = -200, high = -200;
        for (int h = 2; h <= 10; ++h) low = std::max(low, toneDb(y[0], fs, 230.0 * h, a, n) - f0);       // 460 Hz - 2,3 kHz
        for (int h = 16; h <= 40; ++h) high = std::max(high, toneDb(y[0], fs, 230.0 * h, a, n) - f0);    // 3,7 - 9,2 kHz
        CHECK(low > -40 && high < -50, "%s: armoniche sotto 2,5 kHz fino a %.1f dB, sopra 3,7 kHz al massimo %.1f dB",
              switchLabel(pStyle, st), low, high);
    }
    // 5. Ride: lo stesso corpo aggiunto su una frase piano (-36) e una forte (-12)
    {
        Params p; p[pDrive] = 20; p[pMix] = 50; p[pMatch] = 0;
        double d[2];
        int k = 0;
        for (double lv : {-36.0, -12.0}) {
            auto x = sine(fs, 230, lv, 3.2);
            auto y = run(x, fs, p);
            d[k++] = toneDb(y[0], fs, 230, a, n) - toneDb(x, fs, 230, a, n);
        }
        CHECK(std::fabs(d[0] - d[1]) < 0.3, "Ride: corpo +%.2f dB a -36 dBFS e +%.2f dB a -12 dBFS", d[0], d[1]);
        p[pRide] = 0;
        k = 0;
        for (double lv : {-36.0, -12.0}) {
            auto x = sine(fs, 230, lv, 3.2);
            auto y = run(x, fs, p);
            d[k++] = toneDb(y[0], fs, 230, a, n) - toneDb(x, fs, 230, a, n);
        }
        CHECK(d[0] > d[1], "senza Ride la frase forte satura di piu' (corpo %+.2f contro %+.2f dB)", d[0], d[1]);
    }
    // 5b. Ride a riposo e nelle pause: 0 dB nel silenzio, nelle pause non piu' di 12 dB sopra il livello delle frasi
    {
        Params p; p[pMatch] = 0;
        Engine e; e.setParams(p); e.prepare(fs, layoutFor(2), 512);
        std::vector<float> l(512), r(512);
        float* io[2] = {l.data(), r.data()};
        double idle = 0;
        for (int b = 0; b < int(fs) / 512; ++b) { std::fill(l.begin(), l.end(), 0.f); std::fill(r.begin(), r.end(), 0.f); e.process(io, 512); idle = e.meters().rideDb; }
        CHECK(std::fabs(idle) < 0.01, "Ride a riposo (silenzio): %+.2f dB", idle);
        // frase a -18 dBFS per 2 s, poi pausa con rumore a -66 dBFS per 1,5 s
        auto ph = sine(fs, 230, -18, 2.0);
        double phrase = 0, pauseMax = -99;
        size_t pos = 0;
        for (int b = 0; b < int(3.5 * fs) / 512; ++b) {
            for (int i = 0; i < 512; ++i, ++pos) {
                double x = pos < ph.size() ? ph[pos] : 0.0005 * std::sin(0.37 * double(pos)) ;
                l[size_t(i)] = r[size_t(i)] = float(x);
            }
            e.process(io, 512);
            const double rd = e.meters().rideDb;
            if (pos < ph.size()) phrase = rd; else pauseMax = std::max(pauseMax, rd);
        }
        CHECK(pauseMax < phrase + 13.0, "Ride nelle pause: al massimo %+.1f dB (frase %+.1f dB, tetto circa +12 dB sopra)", pauseMax, phrase);
    }
    // 6. Match: stessa loudness in ingresso e in uscita
    {
        Params p; p[pDrive] = 18; p[pMix] = 80;
        std::vector<float> x(size_t(fs * 6));
        for (size_t i = 0; i < x.size(); ++i) {
            const double t = double(i) / fs;
            double v = 0;
            for (int h = 1; h <= 12; ++h) v += 0.05 / h * std::sin(2 * kPi * 140 * h * t);
            x[i] = float(v);
        }
        auto y = run(x, fs, p);
        const size_t b = size_t(fs * 4);
        CHECK(std::fabs(rmsDb(y[0], b, size_t(fs)) - rmsDb(x, b, size_t(fs))) < 0.6, "Match: livello d'uscita %+.2f dB",
              rmsDb(y[0], b, size_t(fs)) - rmsDb(x, b, size_t(fs)));
        p[pMatch] = 0;
        auto z = run(x, fs, p);
        CHECK(rmsDb(z[0], b, size_t(fs)) - rmsDb(x, b, size_t(fs)) > 1.0, "senza Match il corpo alza il livello (%+.2f dB)",
              rmsDb(z[0], b, size_t(fs)) - rmsDb(x, b, size_t(fs)));
    }
    // 7. Low Cut: 60 Hz giu', 1 kHz uguale
    {
        Params p; p[pMix] = 0; p[pMatch] = 0; p[pLowCut] = 120;
        auto x = sine(fs, 60, -18, 3.2), z = sine(fs, 1000, -18, 3.2);
        auto y = run(x, fs, p), w = run(z, fs, p);
        const double l = rmsDb(y[0], a, n) - rmsDb(x, a, n), h = rmsDb(w[0], a, n) - rmsDb(z, a, n);
        CHECK(l < -10 && std::fabs(h) < 0.1, "Low Cut 120 Hz: 60 Hz %+.1f dB, 1 kHz %+.2f dB", l, h);
    }
    // 8. Delta: si sente solo quello che si aggiunge (niente voce fuori dalla zona)
    {
        Params p; p[pDelta] = 1; p[pMix] = 100;
        auto x = sine(fs, 3000, -12, 3.2);
        auto y = run(x, fs, p);
        CHECK(rmsDb(y[0], a, n) < -80, "Delta su un tono a 3 kHz: %.1f dBFS (niente)", rmsDb(y[0], a, n));
    }
    // 9. 5.1: l'LFE passa identico; gli altri canali lavorano; silenzio e fondo scala senza NaN
    {
        Params p; p[pDrive] = 36; p[pStyle] = kFuzz; p[pMix] = 100;
        auto x = sine(fs, 230, -6, 1.0);
        std::vector<std::vector<float>> io(6, x);
        render(io, fs, p, layoutFor(6));
        double m = 0;
        for (size_t i = 0; i < x.size(); ++i) m = std::max(m, double(std::fabs(io[3][i] - x[i])));
        bool fin = true;
        for (auto& c : io) for (float v : c) fin = fin && std::isfinite(v);
        std::vector<std::vector<float>> s(2, std::vector<float>(size_t(fs), 0.f)), f(2, std::vector<float>(size_t(fs), 1.f));
        render(s, fs, p, layoutFor(2));
        render(f, fs, p, layoutFor(2));
        for (auto& c : s) for (float v : c) fin = fin && std::isfinite(v) && v == 0;
        for (auto& c : f) for (float v : c) fin = fin && std::isfinite(v);
        CHECK(m == 0 && fin, "5.1: LFE identico, nessun NaN (silenzio resta silenzio, continua a fondo scala)");
    }
    // 10. altre frequenze di campionamento: risposta piatta a Mix 0 anche a 44,1 e 96 kHz
    for (double sr : {44100.0, 96000.0}) {
        Params p; p[pMix] = 0; p[pMatch] = 0;
        auto x = sine(sr, 230, -18, 3.2);
        auto y = run(x, sr, p);
        const size_t b = size_t(sr * 2);
        CHECK(std::fabs(rmsDb(y[0], b, size_t(sr)) - rmsDb(x, b, size_t(sr))) < 0.02, "%.0f Hz: Mix 0 piatto", sr);
    }
    // 11. preset: tutti applicabili
    {
        size_t np = 0;
        const Preset* ps = presets(np);
        bool ok = true;
        for (size_t i = 0; i < np; ++i) { Params q; ok = ok && applyPreset(ps[i].name, q); }
        CHECK(ok && np >= 8, "%zu preset di fabbrica applicabili", np);
    }
    std::printf(fails ? "\n%d prove FALLITE\n" : "\ntutte le prove superate\n", fails);
    return fails ? 1 : 0;
}
