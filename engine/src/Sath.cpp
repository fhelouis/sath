// FCP SATH - motore (vedi Sath.h)
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include "sath/Sath.h"

#include <array>
#include <cstring>

namespace sath {

// ---------------------------------------------------------------- parametri
static const ParamInfo kInfo[kNumParams] = {
    {"active", "Active", 0, 1, 1, "", 2, false},
    {"drive", "Drive", 0, 36, 12, "dB", 0, false},             // quanto forte la banda entra nella curva
    {"style", "Style", 0, 4, 0, "", 5, false},                 // Tube, Tape, Iron, Console, Fuzz
    {"focus", "Focus", 120, 600, 230, "Hz", 0, true},          // centro della zona del corpo (voce: 200-250 Hz)
    {"width", "Width", 0.5, 3, 1.2, "oct", 0, false},          // larghezza della zona saturata
    {"harmonics", "Harmonics", 600, 12000, 2500, "Hz", 0, true},  // le armoniche aggiunte restano sotto questa frequenza
    {"mix", "Mix", 0, 100, 30, "%", 0, false},                 // quanto ramo saturato si somma alla voce
    {"lowCut", "Low Cut", 20, 300, 20, "Hz", 0, true},         // passa-alto sull'uscita (20 = spento)
    {"ride", "Ride", 0, 1, 1, "", 2, false},                   // stessa saturazione sulle frasi piano e forti
    {"match", "Match", 0, 1, 1, "", 2, false},                 // stessa loudness in ingresso e in uscita
    {"delta", "Delta", 0, 1, 0, "", 2, false},                 // ascolto di cio' che SATH aggiunge
    {"output", "Output", -18, 18, 0, "dB", 0, false},
};

const ParamInfo& paramInfo(int i) { return kInfo[std::max(0, std::min(kNumParams - 1, i))]; }
int paramIndex(const std::string& id) {
    for (int i = 0; i < kNumParams; ++i)
        if (id == kInfo[i].id) return i;
    return -1;
}
const char* switchLabel(int i, int v) {
    if (i == pStyle) {
        static const char* s[kNumStyles] = {"Tube", "Tape", "Iron", "Console", "Fuzz"};
        return s[std::max(0, std::min(kNumStyles - 1, v))];
    }
    return v ? "On" : "Off";
}
Params::Params() { for (int i = 0; i < kNumParams; ++i) v[i] = kInfo[i].def; }
bool Params::set(const std::string& id, double value) {
    int i = paramIndex(id);
    if (i < 0) return false;
    v[i] = clampd(value, kInfo[i].min, kInfo[i].max);
    if (kInfo[i].steps > 1) v[i] = std::round(v[i]);
    return true;
}

// ---------------------------------------------------------------- formati
Layout layoutFor(int n) {
    Layout l;
    l.channels = n;
    l.weight.assign(size_t(std::max(n, 1)), 1.0);
    auto sur = [&](int i) { l.weight[size_t(i)] = 1.41; };
    switch (n) {
        case 1: l.format = Format::Mono; l.key = "mono"; l.monos = {0}; break;
        case 2: l.format = Format::Stereo; l.key = "stereo"; l.pairs = {{0, 1}}; break;
        case 4: l.format = Format::Quad; l.key = "quad"; l.pairs = {{0, 1}, {2, 3}}; sur(2); sur(3); break;
        case 6:  // L R C LFE Ls Rs
            l.format = Format::S51; l.key = "5.1"; l.pairs = {{0, 1}, {4, 5}}; l.monos = {2}; l.lfe = 3;
            sur(4); sur(5); break;
        case 8:  // L R C LFE + due coppie surround (laterali e posteriori, in qualsiasi ordine)
            l.format = Format::S71; l.key = "7.1"; l.pairs = {{0, 1}, {4, 5}, {6, 7}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        case 12:  // 7.1 + Ltf Rtf Ltr Rtr
            l.format = Format::S714; l.key = "7.1.4";
            l.pairs = {{0, 1}, {4, 5}, {6, 7}, {8, 9}, {10, 11}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        default:
            l.format = Format::Discrete; l.key = "discrete";
            for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    if (l.lfe >= 0) l.weight[size_t(l.lfe)] = 0.0;
    return l;
}
// ---------------------------------------------------------------- ordine dei canali
const char* orderKey(int o) {
    static const char* k[kNumOrders] = {"smpte", "film", "dts", "aac"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
const char* orderName(int o) {
    static const char* k[kNumOrders] = {"SMPTE / ITU", "Film / Pro Tools", "DTS", "AAC / MPEG"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
int orderFromKey(const std::string& key) {
    for (int o = 0; o < kNumOrders; ++o) if (key == orderKey(o)) return o;
    return kOrderSmpte;
}
const int* orderPerm(int o, int n) {
    //                                     L  R  C  LFE Ls Rs Lrs Rrs Ltf Rtf Ltr Rtr
    static const int film51[6] = {0, 2, 1, 5, 3, 4};                              // L C R Ls Rs LFE
    static const int dts51[6] = {0, 1, 4, 5, 2, 3};                               // L R Ls Rs C LFE
    static const int aac51[6] = {1, 2, 0, 5, 3, 4};                               // C L R Ls Rs LFE
    static const int film71[12] = {0, 2, 1, 7, 3, 4, 5, 6, 8, 9, 10, 11};         // L C R Ls Rs Lrs Rrs LFE (+ alti)
    static const int dts71[12] = {0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 10, 11};          // L R Ls Rs C LFE Lrs Rrs (+ alti)
    static const int aac71[12] = {1, 2, 0, 7, 3, 4, 5, 6, 8, 9, 10, 11};          // C L R Ls Rs Lrs Rrs LFE (+ alti)
    if (o <= kOrderSmpte || o >= kNumOrders) return nullptr;
    if (n == 6) return o == kOrderFilm ? film51 : o == kOrderDts ? dts51 : aac51;
    if (n == 8 || n == 12) return o == kOrderFilm ? film71 : o == kOrderDts ? dts71 : aac71;
    return nullptr;
}

Layout layoutFromKey(const std::string& key, int n) {
    static const std::pair<const char*, int> keys[] = {{"mono", 1}, {"stereo", 2}, {"quad", 4},
                                                       {"5.1", 6}, {"7.1", 8}, {"7.1.4", 12}};
    for (auto& k : keys)
        if (key == k.first && n == k.second) return layoutFor(n);
    Layout l = layoutFor(n);
    if (key == "discrete") {
        l.format = Format::Discrete; l.key = "discrete"; l.pairs.clear(); l.monos.clear(); l.lfe = -1;
        l.weight.assign(size_t(n), 1.0);
        for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    return l;
}

// ---------------------------------------------------------------- sovracampionatore
const double* Oversampler4::taps() {
    static const std::array<double, N> h = [] {
        std::array<double, N> t{};
        const double centre = (N - 1) / 2.0, beta = 7.0, fc = 0.92 / (2.0 * M);
        auto i0 = [](double x) { double s = 1, u = 1, q = x * x / 4; for (int k = 1; k < 40; ++k) { u *= q / (double(k) * k); s += u; } return s; };
        double sum = 0;
        for (int k = 0; k < N; ++k) {
            const double d = k - centre, r = d / centre;
            const double sinc = d == 0 ? 2 * fc : std::sin(2 * kPi * fc * d) / (kPi * d);
            t[size_t(k)] = sinc * i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta);
            sum += t[size_t(k)];
        }
        for (double& v : t) v /= sum;
        return t;
    }();
    return h.data();
}

// ---------------------------------------------------------------- curve (pendenza 1 nell'origine: 0 dB = ginocchio)
namespace {
constexpr double kTubeB = 0.35, kConsB = 0.08, kFuzzB = 0.3;
const double kTubeT = std::tanh(kTubeB), kTubeN = 1.0 / (1.0 - kTubeT * kTubeT);
const double kFuzzT = std::tanh(kFuzzB), kFuzzN = 1.0 / (2.0 * (1.0 - kFuzzT * kFuzzT));
inline double cubic(double u) { return u >= 1 ? 2.0 / 3.0 : u <= -1 ? -2.0 / 3.0 : u - u * u * u / 3.0; }
const double kConsC = cubic(kConsB), kConsN = 1.0 / (1.0 - kConsB * kConsB);
constexpr double kRideFloor = 0.06309573444801933;  // -12 dB (in potenza): quanto il Ride puo' salire sopra le frasi
constexpr double kRefRms = 0.1258925411794167;  // -18 dBFS: livello della banda a cui il Ride la porta
}  // namespace

inline double Engine::curve(double v, double& iron) const {
    switch (style_) {
        case kTube: return (std::tanh(v + kTubeB) - kTubeT) * kTubeN;
        case kTape: return v / std::sqrt(1.0 + v * v);
        case kIron: {
            iron += ironK_ * (v - iron);  // la parte bassa della banda "entra nel ferro" 6 dB prima
            return std::tanh((v - iron) + 0.5 * std::tanh(2.0 * iron));
        }
        case kConsole: return (cubic(v + kConsB) - kConsC) * kConsN;
        default: return (std::tanh(2.0 * v + kFuzzB) - kFuzzT) * kFuzzN;
    }
}

double Engine::compensation(int style, double drive) {
    // una sinusoide a -18 dBFS RMS (il livello del Ride) nella curva: rms(ingresso) / rms(uscita senza continua)
    Engine e;
    e.style_ = style;
    e.ironK_ = 0.0;
    constexpr int K = 256;
    const double A = kRefRms * std::sqrt(2.0);
    double y[K], mean = 0, sx = 0;
    double iron = 0;
    for (int k = 0; k < K; ++k) {
        const double x = A * std::sin(2 * kPi * k / K);
        double v = x * drive;
        if (style == kIron) { iron = 0.4 * v; y[k] = std::tanh(0.6 * v + 0.5 * std::tanh(2.0 * iron)); }
        else y[k] = e.curve(v, iron);
        mean += y[k];
        sx += x * x;
    }
    mean /= K;
    double sy = 0;
    for (double& v : y) sy += (v - mean) * (v - mean);
    return sy > 1e-30 ? std::sqrt(sx / sy) : 1.0;
}

// ---------------------------------------------------------------- motore
Engine::Engine() = default;
Engine::~Engine() = default;

void Engine::prepare(double sampleRate, const Layout& layout, int maxBlock) {
    (void)maxBlock;
    fs_ = sampleRate > 0 ? sampleRate : 48000;
    lay_ = layout;
    ch_.assign(size_t(std::max(1, lay_.channels)), Chan());
    for (int c = 0; c < lay_.channels; ++c) ch_[size_t(c)].lfe = c == lay_.lfe;
    Oversampler4::taps();  // coefficienti calcolati qui, non nel thread audio
    drive_.setTime(30, fs_); comp_.setTime(30, fs_); mix_.setTime(20, fs_); out_.setTime(20, fs_);
    active_.setTime(15, fs_); deltaMix_.setTime(15, fs_); rideG_.setTime(60, fs_); matchG_.setTime(250, fs_);
    rideK_ = timeCoef(250, fs_);   // rilascio del livello della banda
    rideA_ = timeCoef(30, fs_); rideS_ = timeCoef(10, fs_);    // attacco: la sillaba dopo una pausa abbassa subito il Ride
    rideR1_ = timeCoef(2000, fs_); rideR2_ = timeCoef(10000, fs_);  // livello delle frasi: rilascio in voce / in pausa
    matchK_ = timeCoef(2000, fs_);
    ironK_ = 1.0 - std::exp(-2 * kPi * 120.0 / (Oversampler4::M * fs_));
    design();
    reset();
}

void Engine::setParams(const Params& p) {
    p_ = p;
    if (!ch_.empty()) design();
}

void Engine::design() {
    style_ = int(std::lround(clampd(p_[pStyle], 0, kNumStyles - 1)));
    const double dr = dbToLin(p_[pDrive]);
    drive_.set(dr);
    comp_.set(compensation(style_, dr));
    mix_.set(p_[pMix] / 100.0);
    out_.set(dbToLin(p_[pOutput]));
    active_.set(!bypass_ && p_[pActive] > 0.5 ? 1.0 : 0.0);
    delta_ = p_[pDelta] > 0.5;
    deltaMix_.set(delta_ ? 1.0 : 0.0);
    ride_ = p_[pRide] > 0.5;
    match_ = p_[pMatch] > 0.5;
    lowCutOn_ = p_[pLowCut] > 20.5;
    const double ny = 0.45 * fs_;
    const double half = std::pow(2.0, 0.5 * p_[pWidth]);
    const double fl = clampd(p_[pFocus] / half, 20, ny), fh = clampd(p_[pFocus] * half, 40, ny);
    const double fhar = clampd(p_[pHarmonics], 200, ny);
    for (Chan& c : ch_) {
        c.xLo.setLowpassKeep(fs_, fl);
        c.xRest.setHighpassKeep(fs_, fl);
        c.xMid.setLowpassKeep(fs_, fh);
        c.xHigh.setHighpassKeep(fs_, fh);
        c.apLo.setLowpassKeep(fs_, fh);
        c.apHi.setHighpassKeep(fs_, fh);
        c.wLp1.setLowpass(fs_, fhar, 0.5411961001461970);  // Butterworth del 4o ordine
        c.wLp2.setLowpass(fs_, fhar, 1.3065629648763766);
        c.wHp.setHighpass(fs_, std::max(40.0, 0.75 * fl), M_SQRT1_2);  // niente fango dai suoni differenza sotto la banda
        c.lc.setHighpass(fs_, clampd(p_[pLowCut], 20, ny), M_SQRT1_2);
        designKWeighting(fs_, c.kInS, c.kInH);
        designKWeighting(fs_, c.kOutS, c.kOutH);
    }
}

void Engine::reset() {
    for (Chan& c : ch_) {
        for (LR4* x : {&c.xLo, &c.xRest, &c.xMid, &c.xHigh, &c.apLo, &c.apHi}) x->reset();
        for (Biquad* b : {&c.wLp1, &c.wLp2, &c.wHp, &c.lc, &c.kInS, &c.kInH, &c.kOutS, &c.kOutH}) b->reset();
        c.os.reset();
        c.iron = 0;
        std::memset(c.dly, 0, sizeof c.dly);
        std::memset(c.bdl, 0, sizeof c.bdl);
        std::memset(c.cdl, 0, sizeof c.cdl);
        c.dp = 0;
    }
    rideEnv_ = rideRef_ = rideFast_ = 0;  // a riposo il Ride resta a 0 dB
    inMs_ = outMs_ = 0;
    rideTarget_ = matchTarget_ = 1;
    rideG_.set(1); matchG_.set(1);
    for (Smoothed* s : {&drive_, &comp_, &mix_, &out_, &active_, &deltaMix_, &rideG_, &matchG_}) s->snap();
    sub_ = 0;
    fresh_ = true;
    m_ = Meters();
}

void Engine::process(float* const* io, int n) {
    const int nch = lay_.channels;
    const int D = Oversampler4::kTaps;
    double ipk = 0, opk = 0, heat = 0, eb = 0, ebw = 0, bandMs = 0, rideSum = 0;
    int bandN = 0;
    double wsum = 0;
    for (int c = 0; c < nch; ++c) if (!ch_[size_t(c)].lfe) wsum += lay_.weight[size_t(c)];
    const double winv = wsum > 0 ? 1.0 / wsum : 1.0;
    for (int i = 0; i < n; ++i) {
        const double dr = drive_.next(), cp = comp_.next(), mx = mix_.next(), og = out_.next();
        const double ac = active_.next(), dm = deltaMix_.next();
        const double rg = ride_ ? rideG_.next() : 1.0, mg = match_ ? matchG_.next() : 1.0;
        const double g = dr * rg, back = cp / rg;
        double bandE = 0, kin = 0, kout = 0;
        for (int c = 0; c < nch; ++c) {
            Chan& h = ch_[size_t(c)];
            const double x = io[c][i];
            ipk = std::max(ipk, std::fabs(x));
            // ingresso ritardato come il sovracampionatore (Active spento) e somma delle tre bande (passa-tutto)
            h.dly[h.dp] = x;
            const int rp = h.dp == D ? 0 : h.dp + 1;
            const double raw = h.dly[rp];
            if (h.lfe) { h.dp = rp; io[c][i] = float(raw); continue; }
            const double lo0 = h.xLo.process(x), rest = h.xRest.process(x);
            const double lo = h.apLo.process(lo0) + h.apHi.process(lo0);
            const double b = h.xMid.process(rest), hi = h.xHigh.process(rest);
            h.cdl[h.dp] = lo + b + hi;
            h.bdl[h.dp] = b;
            const double d = h.cdl[rp], bd = h.bdl[rp];
            h.dp = rp;
            const double wgt = lay_.weight[size_t(c)];
            bandE += wgt * b * b;
            heat = std::max(heat, std::fabs(b * g));
            double s = h.os.process(b * g, [&](double v) { return curve(v, h.iron); });
            const double w = h.wHp.process(h.wLp2.process(h.wLp1.process(s))) * back;
            double y = d + mx * w;
            eb += bd * bd;
            ebw += (bd + mx * w) * (bd + mx * w);
            if (lowCutOn_) y = h.lc.process(y);
            {
                const double ki = h.kInH.process(h.kInS.process(d)), ko = h.kOutH.process(h.kOutS.process(y));
                kin += wgt * ki * ki;
                kout += wgt * ko * ko;
            }
            const double ym = y * mg, dl = mx * w;
            const double o = (ym + dm * (dl - ym)) * og;
            const double f = raw + ac * (o - raw);
            opk = std::max(opk, std::fabs(f));
            io[c][i] = float(f);
        }
        // Ride: livello della banda (collegato su tutti i canali), Match: loudness K in ingresso e in uscita
        bandE *= winv;
        rideFast_ = bandE + rideS_ * (rideFast_ - bandE);  // 10 ms: toglie l'ondulazione della potenza istantanea
        rideEnv_ = rideFast_ + (rideFast_ > rideEnv_ ? rideA_ : rideK_) * (rideEnv_ - rideFast_);
        // livello delle frasi (picco con rilascio lento): nelle pause il Ride non sale piu' di 12 dB sopra quello delle frasi
        if (rideEnv_ > rideRef_) rideRef_ = rideEnv_;
        else rideRef_ = rideEnv_ + (rideFast_ > rideRef_ * kRideFloor ? rideR1_ : rideR2_) * (rideRef_ - rideEnv_);
        bandMs += bandE; ++bandN;
        if (!delta_ && ac > 0.5) {
            inMs_ = kin * winv + matchK_ * (inMs_ - kin * winv);
            outMs_ = kout * winv + matchK_ * (outMs_ - kout * winv);
        }
        if (++sub_ >= 32) {
            sub_ = 0;
            if (rideEnv_ > 1e-7)  // -12..+24 dB, fermo sotto -70 dBFS
                rideTarget_ = clampd(kRefRms / std::sqrt(std::max(rideEnv_, rideRef_ * kRideFloor)), 0.25, 16.0);
            rideG_.set(rideTarget_);
            if (inMs_ > 1e-7 && outMs_ > 1e-12) matchTarget_ = clampd(std::sqrt(inMs_ / outMs_), 0.25, 4.0);
            matchG_.set(matchTarget_);
        }
        rideSum += rg;
    }
    if (n > 0) fresh_ = false;
    m_.inPeakDb = linToDb(ipk);
    m_.outPeakDb = linToDb(opk);
    m_.heatDb = heat > 0 ? linToDb(heat) : -99;
    m_.bodyDb = eb > 1e-14 ? powToDb(ebw / eb) : 0;
    m_.rideDb = ride_ && n > 0 ? linToDb(rideSum / n) : 0;
    m_.matchDb = match_ ? linToDb(matchG_.cur) : 0;
    m_.bandDb = bandN > 0 ? powToDb(bandMs / bandN) : -99;
    m_.overload = opk > 1.0;
}

// ---------------------------------------------------------------- render offline
void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay, int block) {
    Engine e;
    e.setParams(p);
    e.prepare(sampleRate, lay, block);
    const size_t frames = ch.empty() ? 0 : ch[0].size();
    const size_t L = size_t(e.latency());
    for (auto& c : ch) c.resize(frames + L, 0.f);
    std::vector<float*> ptr(ch.size());
    for (size_t pos = 0; pos < frames + L; pos += size_t(block)) {
        const int n = int(std::min(frames + L - pos, size_t(block)));
        for (size_t c = 0; c < ch.size(); ++c) ptr[c] = ch[c].data() + pos;
        e.process(ptr.data(), n);
    }
    for (auto& c : ch) c.erase(c.begin(), c.begin() + long(L));
}

}  // namespace sath
