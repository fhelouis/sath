// FCP SATH - saturatore per la voce: carattere e corpo nella zona 200-250 Hz, senza sporcare le medio-alte.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
//
// Perche': per dare carattere a una voce si satura la zona del corpo (200-250 Hz), spesso con un saturatore
// spinto a fondo e messo in parallelo; corpo si', distorsione nelle medio-alte no.
// Un saturatore normale (anche in parallelo) satura tutta la voce: le armoniche delle medio-alte e delle esse
// finiscono a 2-8 kHz, proprio dove la voce e' gia' troppo brillante. SATH satura solo la zona del corpo.
//
// Come lavora (latenza 16 campioni, dichiarata all'host):
//   1. FOCUS / WIDTH: un incrocio Linkwitz-Riley a 3 bande (24 dB/ott, bordi a Focus / e x 2^(Width/2)) separa la
//      zona del corpo; la somma delle tre bande e' piatta (passa-tutto) e il ramo saturato e' in fase con la voce
//      anche sui fianchi della banda: niente cancellazioni a 500 Hz-1 kHz. Il resto della voce non passa dalla curva.
//   2. RIDE: la banda viene portata a un livello fisso (-18 dBFS RMS, a 250 ms, collegato su tutti i canali) prima
//      della curva e riportata al suo livello dopo: la saturazione ha lo stesso carattere sulle frasi piano e su
//      quelle urlate (un rapper cambia livello di 10-15 dB). Sotto -60 dBFS (pause, respiri) il Ride si ferma.
//   3. DRIVE / STYLE: cinque curve sovracampionate 4x (FIR a fase lineare, niente aliasing): TUBE (asimmetrica,
//      armoniche pari), TAPE (simmetrica morbida), IRON (i bassi della banda saturano prima, come il ferro),
//      CONSOLE (dispari morbide), FUZZ (spinta, pari e dispari, quasi squadrata: il "cannone").
//      Il ramo saturato e' compensato (stesso livello RMS della banda pulita a qualunque Drive), quindi Drive
//      cambia il carattere e Mix la quantita'.
//   4. HARMONICS: passa-basso a 24 dB/ott sul ramo saturato: le armoniche restano sotto questa frequenza
//      (di fabbrica 2,5 kHz: niente durezza a 2-6 kHz e niente sulle esse).
//   5. MIX: il ramo saturato si somma alla voce (parallelo): 30 % = corpo leggero, 100 % = banda raddoppiata.
//   6. LOW CUT: passa-alto a 12 dB/ott su tutta l'uscita (20 Hz = spento).
//   7. MATCH: stessa loudness (pesatura K) in ingresso e in uscita, lenta (2 s): A/B onesti, senza "piu' forte =
//      piu' bello". DELTA: si ascolta solo quello che SATH aggiunge. ACTIVE spento: la voce passa ritardata.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "sath/Dsp.h"

namespace sath {

// Parametri: l'ordine e gli id sono fissi (id dei parametri AU/VST3). Nuovi parametri solo in fondo.
enum ParamId {
    pActive, pDrive, pStyle, pFocus, pWidth, pHarmonics, pMix, pLowCut, pRide, pMatch, pDelta, pOutput,
    kNumParams
};
enum Style { kTube, kTape, kIron, kConsole, kFuzz, kNumStyles };

struct ParamInfo {
    const char* id;     // id stabile ("drive")
    const char* name;   // nome mostrato ("Drive")
    double min, max, def;
    const char* unit;   // "dB", "Hz", "%", "oct", ""...
    int steps;          // 0 continuo, altrimenti numero di valori (interruttori: 2, Style: 5)
    bool log;           // manopola logaritmica (frequenze)
};
const ParamInfo& paramInfo(int i);
int paramIndex(const std::string& id);  // -1 se non c'e'
const char* switchLabel(int i, int v);  // nomi dei valori a scatti ("Off"/"On", Style "Tube"...)

struct Params {
    double v[kNumParams];
    Params();
    double& operator[](int i) { return v[i]; }
    double operator[](int i) const { return v[i]; }
    bool set(const std::string& id, double value);  // false se l'id non c'e'; valore limitato all'intervallo
};

// Formati dei canali (ordine dell'host e dei file WAV)
enum class Format { Mono, Stereo, Quad, S51, S71, S714, Discrete };
struct Layout {
    Format format = Format::Stereo;
    int channels = 2;
    std::vector<std::pair<int, int>> pairs;
    std::vector<int> monos;
    int lfe = -1;                // l'LFE passa (solo ritardato)
    std::vector<double> weight;
    const char* key = "stereo";
};
enum ChannelOrder { kOrderSmpte, kOrderFilm, kOrderDts, kOrderAac, kNumOrders };
const char* orderKey(int order);
const char* orderName(int order);
int orderFromKey(const std::string& key);
const int* orderPerm(int order, int channels);
Layout layoutFor(int channels);
Layout layoutFromKey(const std::string& key, int channels);

struct Meters {
    double inPeakDb = -240, outPeakDb = -240;
    double heatDb = -99;     // picco della banda all'ingresso della curva (0 dB = ginocchio della curva)
    double bodyDb = 0;       // quanto e' salita la zona del corpo (banda + ramo saturato rispetto alla banda pulita)
    double rideDb = 0;       // guadagno del Ride (dB)
    double matchDb = 0;      // guadagno del Match (dB)
    double bandDb = -99;     // livello RMS della banda del corpo (dBFS)
    bool overload = false;
};

// Sovracampionatore 4x a fase lineare per un canale (latenza fissa kTaps campioni)
class Oversampler4 {
public:
    static constexpr int kTaps = 16, M = 4, N = M * kTaps + 1, T = kTaps + 1;
    void reset() { taps(); *this = Oversampler4(); }
    static constexpr int latency() { return kTaps; }
    template <class F> inline double process(double x, F&& f) {
        const double* hc = taps();
        ip_ = ip_ == 0 ? T - 1 : ip_ - 1;
        in_[ip_] = in_[ip_ + T] = x;
        const double* xi = in_ + ip_;
        double y = 0;
        for (int p = 0; p < M; ++p) {
            double acc = 0;
            for (int j = 0; p + j * M < N; ++j) acc += hc[p + j * M] * xi[j];
            const double v = f(acc * M);
            op_ = op_ == 0 ? N - 1 : op_ - 1;
            os_[op_] = os_[op_ + N] = v;
            if (p == 0) {
                const double* vo = os_ + op_;
                for (int k = 0; k < N; ++k) y += hc[k] * vo[k];
            }
        }
        return y;
    }
    static const double* taps();

private:
    double in_[2 * T] = {};
    double os_[2 * N] = {};
    int ip_ = 0, op_ = 0;
};

class Engine {
public:
    Engine();
    ~Engine();
    void prepare(double sampleRate, const Layout& layout, int maxBlock);  // alloca: fuori dal thread audio
    void setParams(const Params& p);                                     // senza allocazioni
    void reset();
    void process(float* const* ch, int n);  // sul posto, ch[0..channels-1]
    int latency() const { return Oversampler4::latency(); }
    // prima del primo blocco dopo reset() il cambio e' immediato (bypass senza email: l'audio esce identico da subito)
    void setBypass(bool on) { bypass_ = on; active_.set(!on && p_[pActive] > 0.5 ? 1.0 : 0.0); if (fresh_) active_.snap(); }
    const Layout& layout() const { return lay_; }
    const Params& params() const { return p_; }
    Meters meters() const { return m_; }
    // compensazione del ramo saturato per una curva e un drive (lineare): rms banda / rms curva a -18 dBFS
    static double compensation(int style, double drive);

private:
    struct Chan {
        LR4 xLo, xRest, xMid, xHigh;   // incrocio a 3 bande: sotto, corpo, sopra
        LR4 apLo, apHi;                // passa-tutto sulla banda bassa (fase uguale alle altre due)
        Biquad wLp1, wLp2, wHp;        // ramo saturato: armoniche, continua e sotto i 40 Hz
        Biquad lc;                     // low cut d'uscita
        Biquad kInS, kInH, kOutS, kOutH;  // pesatura K per il Match
        Oversampler4 os;
        double iron = 0;               // passa-basso del ferro (al tasso 4x)
        double dly[Oversampler4::kTaps + 1] = {}, cdl[Oversampler4::kTaps + 1] = {}, bdl[Oversampler4::kTaps + 1] = {};  // ingresso, somma delle bande, corpo
        int dp = 0;
        bool lfe = false;
    };
    void design();
    inline double curve(double v, double& iron) const;

    Layout lay_;
    Params p_;
    double fs_ = 48000;
    std::vector<Chan> ch_;
    int style_ = kTube;
    bool lowCutOn_ = false, ride_ = true, match_ = true, delta_ = false;
    double ironK_ = 0.02;

    Smoothed drive_, comp_, mix_, out_, active_, deltaMix_, rideG_, matchG_;
    double rideEnv_ = 0, inMs_ = 0, outMs_ = 0, rideTarget_ = 1, matchTarget_ = 1;
    double rideK_ = 0, rideA_ = 0, rideR1_ = 0, rideR2_ = 0, rideRef_ = 0, rideFast_ = 0, rideS_ = 0, matchK_ = 0;
    int sub_ = 0;
    bool bypass_ = false, fresh_ = true;
    Meters m_;
};

// Render offline (latenza compensata: l'uscita e' allineata all'ingresso)
void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay, int block = 512);

}  // namespace sath
