// FCP SATH - riga di comando
//   sath render IN.wav OUT.wav [--preset NOME] [--<id> valore ...] [--bits 16|24|32] [--layout chiave]
//   sath params              elenco dei parametri (id, intervallo, partenza)
//   sath presets             elenco dei preset
//   sath loudness FILE.wav   loudness integrata BS.1770 (senza porta relativa) e picco
//   sath measure DRY.wav WET.wav   misura indipendente dal motore: per banda quanto cambia la voce e dove finisce
//                             quello che SATH aggiunge (armoniche nelle medio-alte = durezza)
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "sath/Sath.h"
#include "sath/Presets.h"
#include "sath/Wav.h"

using namespace sath;

// ---------------------------------------------------------------- misura (indipendente dal motore)
namespace {
struct Bq {
    double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
    Bq(bool hp, double fs, double f) {
        const double w = 2 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * M_SQRT1_2), a0 = 1 + al;
        if (hp) { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; } else { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};
constexpr int kNB = 9;
const double kEdges[kNB][2] = {{60, 120}, {120, 200}, {200, 300}, {300, 500}, {500, 1000}, {1000, 2000}, {2000, 6000}, {6000, 10000}, {10000, 16000}};
const char* kNames[kNB] = {"60-120", "120-200", "200-300", "300-500", "500-1k", "1-2k", "2-6k", "6-10k", "10-16k"};
// energia per fotogrammi di 50 ms in ogni banda (canali mediati)
std::vector<std::array<double, kNB + 1>> frames(const std::vector<std::vector<float>>& ch, double fs) {
    std::vector<Bq> f;
    for (auto& e : kEdges) for (int k = 0; k < 2; ++k) { f.emplace_back(true, fs, e[0]); f.emplace_back(false, fs, std::min(e[1], 0.45 * fs)); }
    const int fr = int(fs * 0.05);
    std::vector<std::array<double, kNB + 1>> out;
    std::array<double, kNB + 1> acc{};
    int cnt = 0;
    const size_t N = ch.empty() ? 0 : ch[0].size();
    for (size_t i = 0; i < N; ++i) {
        double x = 0;
        for (auto& c : ch) x += c[i];
        x /= double(ch.size());
        for (int b = 0; b < kNB; ++b) {
            double y = x;
            for (int k = 0; k < 4; ++k) y = f[size_t(b * 4 + k)].run(y);
            acc[size_t(b)] += y * y;
        }
        acc[kNB] += x * x;
        if (++cnt == fr) { for (auto& v : acc) v /= fr; out.push_back(acc); acc = {}; cnt = 0; }
    }
    return out;
}
double pdb(double p) { return 10 * std::log10(p + 1e-20); }
double pct(std::vector<double> v, double q) { if (v.empty()) return NAN; std::sort(v.begin(), v.end()); return v[size_t(q * (v.size() - 1))]; }

// DRY e WET allineati (come escono da "sath render"): per banda, quanto cambia la voce e dove finisce quello che e'
// stato aggiunto (WET - DRY), solo nei fotogrammi con voce (entro 35 dB dal fotogramma piu' forte)
int measure(const WavData& dry, const WavData& wet) {
    const size_t N = std::min(dry.frames(), wet.frames());
    std::vector<std::vector<float>> diff(dry.ch.size(), std::vector<float>(N));
    for (size_t c = 0; c < dry.ch.size(); ++c)
        for (size_t i = 0; i < N; ++i) diff[c][i] = wet.ch[std::min(c, wet.ch.size() - 1)][i] - dry.ch[c][i];
    auto D = frames(dry.ch, dry.sampleRate), W = frames(wet.ch, wet.sampleRate), R = frames(diff, dry.sampleRate);
    const size_t F = std::min({D.size(), W.size(), R.size()});
    double top = -200;
    for (size_t i = 0; i < F; ++i) top = std::max(top, pdb(D[i][kNB]));
    std::array<double, kNB + 1> sd{}, sw{}, sr{};
    std::vector<double> lvD, lvW, body;
    size_t used = 0;
    for (size_t i = 0; i < F; ++i) {
        if (pdb(D[i][kNB]) < top - 35) continue;
        ++used;
        for (int b = 0; b <= kNB; ++b) { sd[size_t(b)] += D[i][size_t(b)]; sw[size_t(b)] += W[i][size_t(b)]; sr[size_t(b)] += R[i][size_t(b)]; }
        lvD.push_back(pdb(D[i][kNB])); lvW.push_back(pdb(W[i][kNB]));
        body.push_back(pdb(W[i][2]) - pdb(D[i][2]));
    }
    std::printf("fotogrammi con voce: %zu di %zu (50 ms)\n", used, F);
    std::printf("%-9s %9s %9s %12s\n", "banda Hz", "voce dB", "cambio dB", "aggiunto dB");
    for (int b = 0; b < kNB; ++b)
        std::printf("%-9s %9.1f %+9.2f %12.1f\n", kNames[b], pdb(sd[size_t(b)] / std::max<size_t>(used, 1)) , pdb(sw[size_t(b)]) - pdb(sd[size_t(b)]),
                    pdb(sr[size_t(b)]) - pdb(sd[size_t(b)]));
    std::printf("tutto     %9.1f %+9.2f %12.1f\n", pdb(sd[kNB] / std::max<size_t>(used, 1)), pdb(sw[kNB]) - pdb(sd[kNB]), pdb(sr[kNB]) - pdb(sd[kNB]));
    std::printf("corpo 200-300 Hz fotogramma per fotogramma: mediana %+.2f dB, p10 %+.2f, p90 %+.2f\n", pct(body, 0.5), pct(body, 0.1), pct(body, 0.9));
    std::printf("dinamica della voce (p90-p10 dei fotogrammi): prima %.1f dB, dopo %.1f dB\n", pct(lvD, 0.9) - pct(lvD, 0.1), pct(lvW, 0.9) - pct(lvW, 0.1));
    std::printf("(aggiunto = energia di WET-DRY rispetto alla voce nella stessa banda: sotto -30 dB non si sente)\n");
    return 0;
}
}  // namespace

static double loudness(const WavData& w, double* peakDb) {
    // blocchi di 400 ms, porta assoluta a -70 LUFS
    const Layout lay = layoutFor(int(w.ch.size()));
    const size_t B = size_t(w.sampleRate * 0.4), nb = B ? w.frames() / B : 0;
    std::vector<double> acc(nb, 0.0);
    double pk = 0;
    for (size_t c = 0; c < w.ch.size(); ++c) {
        Biquad a, b;
        designKWeighting(w.sampleRate, a, b);
        for (size_t i = 0; i < w.frames(); ++i) {
            const double v = b.process(a.process(w.ch[c][i]));
            pk = std::max(pk, double(std::fabs(w.ch[c][i])));
            if (i / B < nb) acc[i / B] += lay.weight[c] * v * v;
        }
    }
    double sum = 0;
    size_t used = 0;
    for (double e : acc) {
        const double ms = e / double(B);
        if (-0.691 + 10 * std::log10(ms + 1e-30) > -70) { sum += ms; ++used; }
    }
    if (peakDb) *peakDb = linToDb(pk);
    return used ? -0.691 + 10 * std::log10(sum / double(used)) : -INFINITY;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "uso: sath render IN.wav OUT.wav [--preset NOME] [--id valore ...] [--bits 24]\n"
                             "     sath params | presets | loudness FILE.wav | measure DRY.wav WET.wav\n");
        return 2;
    }
    const std::string cmd = argv[1];
    if (cmd == "params") {
        for (int i = 0; i < kNumParams; ++i) {
            const ParamInfo& p = paramInfo(i);
            std::printf("%-12s %-16s %8g .. %-8g partenza %-6g %s%s\n", p.id, p.name, p.min, p.max, p.def, p.unit,
                        i == pStyle ? "  (0 Tube, 1 Tape, 2 Iron, 3 Console, 4 Fuzz)" : "");
        }
        return 0;
    }
    if (cmd == "presets") {
        size_t n = 0;
        const Preset* ps = presets(n);
        for (size_t i = 0; i < n; ++i) std::printf("%-22s %s\n", ps[i].name, ps[i].description);
        return 0;
    }
    if (cmd == "loudness" && argc >= 3) {
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        double pk;
        const double l = loudness(w, &pk);
        std::printf("%.2f LUFS  picco %.2f dBFS  %zu canali  %.0f Hz\n", l, pk, w.ch.size(), w.sampleRate);
        return 0;
    }
    if (cmd == "measure" && argc >= 4) {
        WavData a, b; std::string err;
        if (!readWav(argv[2], a, err) || !readWav(argv[3], b, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        return measure(a, b);
    }
    if (cmd == "render" && argc >= 4) {
        Params p;
        int bits = 0;
        std::string layoutKey;
        for (int i = 4; i < argc; ++i) {
            std::string a = argv[i];
            if (a.rfind("--", 0) != 0 || i + 1 >= argc) { std::fprintf(stderr, "argomento non valido: %s\n", a.c_str()); return 2; }
            std::string id = a.substr(2), v = argv[++i];
            if (id == "bits") bits = std::atoi(v.c_str());
            else if (id == "layout") layoutKey = v;
            else if (id == "preset") {
                if (!applyPreset(v, p)) { std::fprintf(stderr, "preset sconosciuto: %s (sath presets)\n", v.c_str()); return 2; }
            } else if (!p.set(id, std::atof(v.c_str()))) {
                std::fprintf(stderr, "parametro sconosciuto: %s (sath params)\n", id.c_str()); return 2;
            }
        }
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        const int nch = int(w.ch.size());
        const Layout lay = layoutKey.empty() ? layoutFor(nch) : layoutFromKey(layoutKey, nch);
        double pkIn;
        const double lin = loudness(w, &pkIn);
        render(w.ch, w.sampleRate, p, lay, 512);
        double pkOut;
        const double lout = loudness(w, &pkOut);
        if (!bits) bits = w.isFloat ? 32 : (w.bits == 16 ? 16 : 24);
        if (!writeWav(argv[3], w, bits, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::printf("%s (%s, %d canali): %.2f -> %.2f LUFS, picco %.2f -> %.2f dBFS\n", argv[3], lay.key, nch, lin, lout,
                    pkIn, pkOut);
        return 0;
    }
    std::fprintf(stderr, "comando sconosciuto\n");
    return 2;
}
