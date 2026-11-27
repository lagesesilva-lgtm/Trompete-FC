// Trompete FX - motor de audio (traducao direta do JSFX v11, sem dependencias)
// Entrada mono, saida estereo. Os parametros usam as mesmas unidades dos sliders do JSFX.
#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>
#include <algorithm>
#include "SampleTable.h"

namespace tfx {

enum ParamId {           // indice = numero do slider no JSFX - 1
    pModo = 0, pCorrecao, pAutoAfin, pVelocidade, pCalibrar, pApagar, pHarmonia, pTom, pEscala,
    pVoz1, pVoz2, pVol1, pVol2, pPan1, pPan2, pAtraso, pDesafinar, pOriginal, pGate, pNotacao,
    pJanela, pSaida, pTimbre1, pTimbre2, pDinamica, pEq, kNumParams
};

struct ParamInfo { const char* id; const char* name; float mn, mx, step, def; };
static const ParamInfo kParams[kNumParams] = {
    {"modo",      "Modo",                    0, 2, 1, 0},
    {"correcao",  "Correcao por nota (%)",   0, 100, 1, 100},
    {"autoafin",  "Afinacao automatica (%)", 0, 100, 1, 0},
    {"velocidade","Velocidade (ms)",         5, 300, 1, 40},
    {"calibrar",  "Calibrar",                0, 1, 1, 0},
    {"apagar",    "Apagar calibracao",       0, 1, 1, 0},
    {"harmonia",  "Harmonia",                0, 1, 1, 0},
    {"tom",       "Tom",                     0, 12, 1, 0},
    {"escala",    "Escala",                  0, 2, 1, 0},
    {"voz1",      "Voz 1",                   0, 10, 1, 6},
    {"voz2",      "Voz 2",                   0, 10, 1, 9},
    {"vol1",      "Voz 1 volume (dB)",     -30, 6, 0.1f, -3},
    {"vol2",      "Voz 2 volume (dB)",     -30, 6, 0.1f, -4},
    {"pan1",      "Voz 1 pan",            -100, 100, 1, -40},
    {"pan2",      "Voz 2 pan",            -100, 100, 1, 40},
    {"atraso",    "Atraso das vozes (ms)",   0, 50, 1, 15},
    {"desafinar", "Desafinacao (cents)",     0, 25, 1, 6},
    {"original",  "Som original (dB)",     -30, 6, 0.1f, 0},
    {"gate",      "Gate de deteccao (dB)", -80, -20, 1, -50},
    {"notacao",   "Notacao",                 0, 1, 1, 0},
    {"janela",    "Janela do pitch shift (ms)", 10, 60, 1, 30},
    {"saida",     "Volume de saida (dB)",  -24, 6, 0.1f, -4},
    {"timbre1",   "Timbre da Voz 1",         0, 6, 1, 0},
    {"timbre2",   "Timbre da Voz 2",         0, 6, 1, 0},
    {"dinamica",  "Dinamica",                0, 2, 1, 0},
    {"eq",        "Equalizacao",             0, 6, 1, 0},
};

static const int kNumEq = 7;
static const char* const kEqNames[kNumEq] = { "Desligada", "Brilho", "Encorpado", "Jazz suave", "Palco", "Silent Brass", "Voz" };

class Engine {
public:
    static constexpr int DLMASK = 16383, CBMASK = 2047, OBMASK = 4095;
    static constexpr int kNS = 85;
    static constexpr double PI = 3.141592653589793;

    // ---- dados compartilhados com a interface ----
    double CAL[384] = {}, CNT[384] = {};   // calibracao 3 modos x 128 notas
    double curNote = -1, cents = 0, conf = 0, level = 0;
    double autoKey = 0;
    bool tbLoaded = false;
    double p[kNumParams];                  // valores atuais dos controles

    Engine() { for (int i = 0; i < kNumParams; ++i) p[i] = kParams[i].def; }

    // amostras (float, 44,1 kHz, mono). O ponteiro precisa continuar valido.
    void setSamples(const float* data, int64_t n) { smp = data; smpN = n; tbLoaded = (n > 1000); }

    void prepare(double sampleRate) {
        srate = sampleRate;
        std::memset(DL, 0, sizeof(DL)); std::memset(CB, 0, sizeof(CB)); std::memset(DY, 0, sizeof(DY));
        std::memset(SN, 0, sizeof(SN));
        sr2 = srate / DEC;
        ANWIN = (int)std::floor(sr2 * 0.016);
        taumax = std::min((int)std::floor(sr2 / 70), 1000);
        tmin = (int)std::floor(sr2 / 1200);
        lpA = std::exp(-2 * PI * 2500 / srate);
        lp1 = lp2 = 0; dcnt = 0; busy = 0; ctau = 1; ccum = 0;
        w = 0; cpos = 0; hopcnt = 0;
        curNote = -1; lastNote = -1; cents = 0; conf = 0; stable = 0; level = 0;
        mainSh = mainT = h1 = h1T = h2 = h2T = 0; xf = hx = 0;
        winT = std::floor(0.03 * srate); winCur = winT;
        aWin = std::exp(-1 / (0.03 * srate));
        aX = std::exp(-1 / (0.02 * srate));
        aH = std::exp(-1 / (0.008 * srate));
        aPl = std::exp(-1 / (0.04 * srate));
        aVA = std::exp(-1 / (0.01 * srate)); aVR = std::exp(-1 / (0.025 * srate));
        aEA = std::exp(-1 / (0.003 * srate)); aER = std::exp(-1 / (0.08 * srate));
        env = 0; nAbs = 0; perIn = srate / 440;
        std::memset(PCH, 0, sizeof(PCH));
        autoKey = 0; akCnt = 0; lastVoiced = -100000; vgate = 0;
        t1 = TVoice(); t2 = TVoice(); t1.pn = -1; t2.pn = -1;
        ps1 = Psola(); ps2 = Psola();
        s0 = Shifter(); s1 = Shifter(); s2 = Shifter();
        tn1 = tn2 = -1; tf1 = tf2 = 0;
        tA.set(srate); tB.set(srate);
        eqMode = -1;
        applyParams();
    }

    void eraseCalibration() {
        int m = (int)p[pModo];
        std::memset(CAL + m * 128, 0, 128 * sizeof(double));
        std::memset(CNT + m * 128, 0, 128 * sizeof(double));
    }

    // equivalente ao applySliders() do JSFX
    void applyParams() {
        mode = (int)p[pModo];
        corr = p[pCorrecao] / 100; autoA = p[pAutoAfin] / 100;
        aMain = std::exp(-1 / (std::max(p[pVelocidade], 1.0) * 0.001 * srate));
        calib = p[pCalibrar] > 0.5;
        harm = p[pHarmonia] > 0.5 ? 1 : 0;
        key = (int)p[pTom]; scl = (int)p[pEscala];
        iv1 = (int)p[pVoz1]; iv2 = (int)p[pVoz2];
        g1 = std::pow(10, p[pVol1] / 20); g2 = std::pow(10, p[pVol2] / 20);
        l1 = std::cos((p[pPan1] / 100 + 1) * PI / 4); r1 = std::sin((p[pPan1] / 100 + 1) * PI / 4);
        l2 = std::cos((p[pPan2] / 100 + 1) * PI / 4); r2 = std::sin((p[pPan2] / 100 + 1) * PI / 4);
        vd1 = p[pAtraso] * 0.001 * srate; vd2 = p[pAtraso] * 1.6 * 0.001 * srate;
        det = p[pDesafinar];
        gdry = std::pow(10, p[pOriginal] / 20);
        gate = std::pow(10, p[pGate] / 20);
        nota = (int)p[pNotacao]; if (mode == 2) nota = 1;
        winMs = p[pJanela];
        gout = std::pow(10, p[pSaida] / 20);
        tim1 = (int)p[pTimbre1]; tim2 = (int)p[pTimbre2]; dynMode = (int)p[pDinamica];
        { int e = (int)p[pEq]; if (e != eqMode) { eqMode = e; eqL.set(srate, e); eqR.set(srate, e); } }
        keyC = (key == 12) ? (int)autoKey : ((nota == 0) ? ((key + 10) % 12) : key);
        updateTargets();
    }

    int notation() const { return nota; }

    // processa um bloco: in (mono) -> outL/outR
    void process(const float* in, float* outL, float* outR, int n) {
        for (int i = 0; i < n; ++i) {
            double a, b;
            tick(in[i], a, b);
            outL[i] = (float)a; outR[i] = (float)b;
        }
    }

private:
    // ---------- estado ----------
    double srate = 48000;
    static constexpr int DEC = 3, hop = 512;
    double DL[16384], CB[2048], DY[1100], SN[2048];
    double sr2 = 0; int ANWIN = 0, taumax = 0, tmin = 0;
    double lpA = 0, lp1 = 0, lp2 = 0; int dcnt = 0;
    int busy = 0, ctau = 1; double ccum = 0;
    int w = 0, cpos = 0, hopcnt = 0;
    double lastNote = -1, stable = 0;
    double mainSh = 0, mainT = 0, h1 = 0, h1T = 0, h2 = 0, h2T = 0, xf = 0, hx = 0;
    double winT = 0, winCur = 0, aWin = 0, aX = 0, aH = 0, aPl = 0, aVA = 0, aVR = 0, aEA = 0, aER = 0;
    double env = 0; int64_t nAbs = 0; double perIn = 100;
    double PCH[12] = {}; int akCnt = 0; double lastVoiced = -100000, vgate = 0;
    double tn1 = -1, tn2 = -1, tf1 = 0, tf2 = 0;
    // parametros derivados
    int mode = 0; double corr = 1, autoA = 0, aMain = 0; bool calib = false; int harm = 0;
    int key = 0, scl = 0, iv1 = 6, iv2 = 9; double g1 = 1, g2 = 1, l1 = 0.7, r1 = 0.7, l2 = 0.7, r2 = 0.7;
    double vd1 = 0, vd2 = 0, det = 0, gdry = 1, gate = 0.003; int nota = 0; double winMs = 30, gout = 1;
    int tim1 = 0, tim2 = 0, dynMode = 0, keyC = 10, eqMode = -1;
    const float* smp = nullptr; int64_t smpN = 0;
    static constexpr double tbScale = 2.527867, tbSR = 44100;

    static constexpr int SCL[21] = {0,2,4,5,7,9,11, 0,2,3,5,7,8,10, 0,2,3,5,7,8,11};
    static constexpr int RG[8] = {34,67, 49,80, 44,75, 37,68};
    static constexpr double KPM[12] = {6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88};
    static constexpr double KPN[12] = {6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17};

    // ---------- amostras ----------
    int tbPick(double note, double layer, int inst) const {
        int best = -1; double bd = 1000;
        for (int i = 0; i < kNS; ++i) {
            if ((int)kTI[i][6] == inst) {
                double dd = std::fabs(kTI[i][0] - note) + ((kTI[i][1] == layer) ? 0 : 50);
                if (dd < bd) { bd = dd; best = i; }
            }
        }
        return std::max(best, 0);
    }

    struct Player {
        int64_t st = 0; double ls = 0, le = 0, pos = 0, rate = 0, rateT = 0, g = 0, gt = 0, root = 0, tun = 0; bool act = false;
    };
    void plStart(Player& P, double note, double layer, int inst, bool legato, double notef) {
        int k = tbPick(note, layer, inst);
        P.root = kTI[k][0]; P.st = (int64_t)kTI[k][2]; P.ls = kTI[k][3]; P.le = kTI[k][4]; P.tun = kTI[k][5];
        P.pos = legato ? std::floor(0.06 * tbSR) : 0;
        P.rateT = std::pow(2.0, (notef - P.root - P.tun / 100) / 12) * tbSR / srate; P.rate = P.rateT;
        P.g = legato ? 0 : 1; P.gt = 1; P.act = true;
    }
    void plPitch(Player& P, double notef) {
        P.rateT = std::pow(2.0, (notef - P.root - P.tun / 100) / 12) * tbSR / srate;
    }
    double plTick(Player& P) {
        double y = 0;
        if (P.act) {
            P.rate = P.rateT + 0.995 * (P.rate - P.rateT);
            int64_t i = (int64_t)std::floor(P.pos); double fr = P.pos - i;
            int64_t ia = P.st + i;
            double a = (ia >= 0 && ia < smpN) ? smp[ia] : 0;
            double b = (ia + 1 >= 0 && ia + 1 < smpN) ? smp[ia + 1] : 0;
            y = (a + (b - a) * fr) * P.g;
            P.pos += P.rate;
            if (P.pos >= P.le) P.pos -= (P.le - P.ls);
            P.g = P.gt + aPl * (P.g - P.gt);
            if (P.gt == 0 && P.g < 0.0005) P.act = false;
        }
        return y;
    }
    struct TVoice { Player p0, p1; int cur = 0; double pn = -1; double sil = 0; int pinst = 0; };
    double tvTick(TVoice& T, double ni, double nf, double layer, int inst, bool snd) {
        if (snd) {
            T.sil = 0;
            if (ni != T.pn || inst != T.pinst) {
                bool lg = (T.pn >= 0);
                if (T.cur == 0) { T.p0.gt = 0; plStart(T.p1, ni, layer, inst, lg, nf); T.cur = 1; }
                else            { T.p1.gt = 0; plStart(T.p0, ni, layer, inst, lg, nf); T.cur = 0; }
                T.pn = ni; T.pinst = inst;
            }
        } else {
            T.sil += 1;
            if (T.sil > 0.08 * srate) T.pn = -1;
        }
        if (T.cur == 0) plPitch(T.p0, nf); else plPitch(T.p1, nf);
        return plTick(T.p0) + plTick(T.p1);
    }

    // ---------- voz natural (PSOLA) ----------
    struct Psola { double ob[4096] = {}; double pcnt = 0; int o = 0; double mark = 0; };
    double rdAbs(double pos) const {
        double fi = std::floor(pos); double fr = pos - fi; int64_t i = (int64_t)fi;
        double a = DL[(i + 1048576) & DLMASK], b = DL[(i + 1048577) & DLMASK];
        return a + (b - a) * fr;
    }
    double psTick(Psola& S, double c, double dly) {
        double pin = perIn, r = std::pow(2.0, c / 1200), pout = pin / r;
        double na = (double)nAbs;
        if (na - S.mark > 6000 + dly || S.mark > na - dly) S.mark = na - 2 * pin - 4 - dly;
        while (S.mark + pin <= na - pin - 4 - dly) S.mark += pin;
        S.pcnt -= 1;
        if (S.pcnt <= 0) {
            int hp = (int)std::floor(pin); double gn = std::min(1.5, pout / pin);
            for (int k = -hp; k <= hp; ++k) {
                double wv = 0.5 + 0.5 * std::cos(PI * k / hp);
                S.ob[(S.o + hp + k + 65536) & OBMASK] += wv * gn * rdAbs(S.mark + k);
            }
            S.pcnt += std::max(pout, 8.0);
        }
        double y = S.ob[S.o]; S.ob[S.o] = 0; S.o = (S.o + 1) & OBMASK;
        return y;
    }

    // ---------- tom automatico ----------
    double keyScore(int k, const double* prof) const {
        double mx = 0, my = 0;
        for (int i = 0; i < 12; ++i) { mx += PCH[i]; my += prof[i]; }
        mx /= 12; my /= 12;
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; ++i) {
            double xv = PCH[(i + k) % 12] - mx, yv = prof[i] - my;
            sxy += xv * yv; sxx += xv * xv; syy += yv * yv;
        }
        return (sxx > 0) ? sxy / std::sqrt(sxx * syy) : -1;
    }
    void autoKeyUpdate(int n) {
        for (int i = 0; i < 12; ++i) PCH[i] *= 0.999;
        PCH[((n % 12) + 12) % 12] += 1;
        if (++akCnt >= 50) {
            akCnt = 0;
            const double* prof = (scl == 0) ? KPM : KPN;
            int best = (int)autoKey; double bs = keyScore(best, prof);
            for (int k = 0; k < 12; ++k) { double ks = keyScore(k, prof); if (ks > bs + 0.08) { bs = ks; best = k; } }
            if (best != (int)autoKey) { autoKey = best; if (key == 12) keyC = best; }
        }
    }

    // ---------- linha de atraso / pitch shift ----------
    double rd(double d) const {
        double pos = w - d; double fi = std::floor(pos); double fr = pos - fi; int i = (int)fi;
        double a = DL[(i + 65536) & DLMASK], b = DL[(i + 65537) & DLMASK];
        return a + (b - a) * fr;
    }
    struct Shifter { double p = 0; };
    double shifter(Shifter& S, double c, double extra) {
        double r = std::pow(2.0, c / 1200);
        S.p += (1 - r) / winCur; S.p -= std::floor(S.p);
        double q = S.p + 0.5; q -= std::floor(q);
        double ga = std::sin(PI * S.p); ga *= ga;
        double gb = std::sin(PI * q); gb *= gb;
        return rd(2 + extra + S.p * winCur) * ga + rd(2 + extra + q * winCur) * gb;
    }

    // ---------- filtros do "trombone (filtro)" ----------
    struct Biquad {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        void peak(double sr, double f, double gdb, double q) {
            double A = std::pow(10, gdb / 40), w0 = 2 * PI * f / sr, al = std::sin(w0) / (2 * q), cs = std::cos(w0);
            double a0 = 1 + al / A;
            b0 = (1 + al * A) / a0; b1 = -2 * cs / a0; b2 = (1 - al * A) / a0; a1 = -2 * cs / a0; a2 = (1 - al / A) / a0;
        }
        void lowShelf(double sr, double f, double gdb) {
            double A = std::pow(10, gdb / 40), w0 = 2 * PI * f / sr, cs = std::cos(w0), al = std::sin(w0) / 2 * std::sqrt(2.0);
            double sq = 2 * std::sqrt(A) * al;
            double a0 = (A + 1) + (A - 1) * cs + sq;
            b0 = A * ((A + 1) - (A - 1) * cs + sq) / a0;
            b1 = 2 * A * ((A - 1) - (A + 1) * cs) / a0;
            b2 = A * ((A + 1) - (A - 1) * cs - sq) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * cs) / a0;
            a2 = ((A + 1) + (A - 1) * cs - sq) / a0;
        }
        void lowPass(double sr, double f, double q) {
            double w0 = 2 * PI * f / sr, al = std::sin(w0) / (2 * q), cs = std::cos(w0), a0 = 1 + al;
            b0 = (1 - cs) / 2 / a0; b1 = (1 - cs) / a0; b2 = b0; a1 = -2 * cs / a0; a2 = (1 - al) / a0;
        }
        void highShelf(double sr, double f, double gdb) {
            double A = std::pow(10, gdb / 40), w0 = 2 * PI * f / sr, cs = std::cos(w0), al = std::sin(w0) / 2 * std::sqrt(2.0);
            double sq = 2 * std::sqrt(A) * al;
            double a0 = (A + 1) - (A - 1) * cs + sq;
            b0 = A * ((A + 1) + (A - 1) * cs + sq) / a0;
            b1 = -2 * A * ((A - 1) + (A + 1) * cs) / a0;
            b2 = A * ((A + 1) + (A - 1) * cs - sq) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * cs) / a0;
            a2 = ((A + 1) - (A - 1) * cs - sq) / a0;
        }
        void highPass(double sr, double f, double q) {
            double w0 = 2 * PI * f / sr, al = std::sin(w0) / (2 * q), cs = std::cos(w0), a0 = 1 + al;
            b0 = (1 + cs) / 2 / a0; b1 = -(1 + cs) / a0; b2 = b0; a1 = -2 * cs / a0; a2 = (1 - al) / a0;
        }
        double run(double x) {
            double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y; return y;
        }
    };
    struct TbFilter {
        Biquad f1, f2, f3, f4;
        void set(double sr) { f1 = Biquad(); f2 = Biquad(); f3 = Biquad(); f4 = Biquad();
            f1.lowShelf(sr, 300, 4); f2.peak(sr, 550, 3, 1.0); f3.peak(sr, 2500, -5, 0.8); f4.lowPass(sr, 4000, 0.707); }
        double run(double x) { return f4.run(f3.run(f2.run(f1.run(x)))); }
    };

    // ---------- equalizacao de saida (presets) ----------
    struct Eq {
        Biquad f[4]; int n = 0;
        void set(double sr, int mode) {
            for (auto& b : f) b = Biquad();
            n = 0;
            auto hp = [&](double fr) { f[n++].highPass(sr, fr, 0.707); };
            auto ls = [&](double fr, double g) { f[n++].lowShelf(sr, fr, g); };
            auto pk = [&](double fr, double g, double q) { f[n++].peak(sr, fr, g, q); };
            auto hs = [&](double fr, double g) { f[n++].highShelf(sr, fr, g); };
            switch (mode) {
                case 1: pk(2500, 2, 0.9); hs(5000, 4); break;                       // Brilho
                case 2: ls(220, 4); pk(800, 1.5, 0.8); pk(3500, -2, 0.9); break;    // Encorpado
                case 3: pk(400, 2, 0.8); hs(3000, -5); break;                       // Jazz suave
                case 4: hp(110); ls(250, -2); pk(3000, 3, 1.0); hs(9000, 1.5); break; // Palco
                case 5: hp(80); ls(250, 2.5); pk(2500, 4, 0.9); hs(6000, 3); break; // Silent Brass
                case 6: hp(90); pk(300, -3, 1.0); pk(3500, 3, 1.0); hs(10000, 2); break; // Voz
                default: break;
            }
        }
        double run(double x) { for (int i = 0; i < n; ++i) x = f[i].run(x); return x; }
    };
    Eq eqL, eqR;

    // ---------- harmonia ----------
    static int steps(int i) {
        static const int s[11] = {0, 2, 3, 4, 5, 7, -2, -3, -4, -5, -7};
        return (i >= 0 && i <= 10) ? s[i] : 0;
    }
    double harmSemis(double n, int stp) const {
        const int* base = SCL + scl * 7;
        double rel = n - keyC; double oct = std::floor(rel / 12); rel -= oct * 12;
        int d = 0;
        for (int i = 0; i < 7; ++i) if (base[i] <= rel) d = i;
        double chrom = rel - base[d];
        int t = d + stp; int toct = (int)std::floor(t / 7.0); int ti = t - toct * 7;
        return (keyC + (oct + toct) * 12 + base[ti] + chrom) - n;
    }
    void updateTargets() {
        if (curNote >= 0 && curNote < 128) {
            int k = mode * 128 + (int)curNote;
            double off = (CNT[k] > 0) ? CAL[k] : 0;
            double sh = -off * corr;
            double resid = cents + sh;
            sh -= resid * autoA;
            mainT = sh;
            h1T = (iv1 > 0) ? (harmSemis(curNote, steps(iv1)) * 100 + sh + det) : 0;
            h2T = (iv2 > 0) ? (harmSemis(curNote, steps(iv2)) * 100 + sh - det) : 0;
            tn1 = (iv1 > 0) ? (curNote + harmSemis(curNote, steps(iv1))) : -1;
            tn2 = (iv2 > 0) ? (curNote + harmSemis(curNote, steps(iv2))) : -1;
            if (tim1 >= 2 && tim1 <= 5) {
                while (tn1 > RG[(tim1 - 2) * 2 + 1]) tn1 -= 12;
                while (tn1 >= 0 && tn1 < RG[(tim1 - 2) * 2]) tn1 += 12;
            }
            if (tim2 >= 2 && tim2 <= 5) {
                while (tn2 > RG[(tim2 - 2) * 2 + 1]) tn2 -= 12;
                while (tn2 >= 0 && tn2 < RG[(tim2 - 2) * 2]) tn2 += 12;
            }
            tf1 = tn1 + (cents + sh + det) / 100;
            tf2 = tn2 + (cents + sh - det) / 100;
        }
    }

    // ---------- deteccao (YIN espalhado) ----------
    void startAnalysis() {
        int idx0 = cpos - ANWIN - taumax + 4096;
        double rms = 0;
        for (int j = 0; j < ANWIN + taumax; ++j) {
            double x = CB[(idx0 + j) & CBMASK];
            SN[j] = x;
            if (j < ANWIN) rms += x * x;
        }
        level = std::sqrt(rms / ANWIN);
        if (level > gate) { busy = 1; ctau = 1; ccum = 0; DY[0] = 1; }
    }
    void finishAnalysis() {
        int tau = tmin, best = 0;
        for (int c = 0; c < taumax - tmin - 2; ++c) {
            if (!best && DY[tau] < 0.2) {
                while (tau < taumax - 2 && DY[tau + 1] < DY[tau]) tau += 1;
                best = tau;
            }
            tau += 1;
        }
        if (best && DY[best] > 0.08 && 2 * best + 2 < taumax) {
            int jj = 2 * best - 2, bj = jj;
            for (int c = 0; c < 5; ++c) { if (DY[jj] < DY[bj]) bj = jj; jj += 1; }
            if (DY[bj] < 0.5 * DY[best]) best = bj;
        }
        if (best) {
            double a = DY[best - 1], b = DY[best], c = DY[best + 1];
            double den = a - 2 * b + c;
            double tt = (den != 0) ? (best + 0.5 * (a - c) / den) : best;
            double f = sr2 / tt;
            conf = 1 - b;
            double m = 69 + 12 * std::log(f / 440) / std::log(2.0);
            double rawNote = std::floor(m + 0.5);
            if (rawNote == lastNote) stable += 1; else stable = 0;
            lastNote = rawNote;
            if (curNote >= 0 && std::fabs(m - curNote) < 0.65 && !(rawNote != curNote && stable >= 4)) {
                cents = (m - curNote) * 100;
            } else {
                bool okSwitch = (std::fabs(std::fabs(m - curNote) - 12) < 1.5) ? (stable >= 3)
                              : ((std::fabs(m - curNote) < 0.65) ? (stable >= 4) : (stable >= 1));
                if (conf > 0.7 && (curNote < 0 || okSwitch)) {
                    curNote = rawNote;
                    cents = (m - curNote) * 100;
                    double per = srate / (440 * std::pow(2.0, (curNote - 69) / 12));
                    double nn = std::ceil(winMs * 0.0005 * srate / per); if (nn < 1) nn = 1;
                    winT = 2 * nn * per;
                }
            }
            if (calib && stable >= 3 && conf > 0.8 && curNote >= 0 && curNote < 128) {
                int k = mode * 128 + (int)curNote; double ncal = CNT[k];
                CAL[k] = (CAL[k] * ncal + cents) / (ncal + 1);
                CNT[k] = std::min(ncal + 1, 200.0);
            }
            if (conf > 0.6 && curNote >= 0 && std::fabs(m - curNote) < 1) { perIn = tt * DEC; lastVoiced = (double)nAbs; }
            if (conf > 0.75 && curNote >= 0) autoKeyUpdate((int)curNote);
            updateTargets();
        }
    }
    void stepAnalysis() {
        double s = 0;
        for (int j = 0; j < ANWIN; ++j) { double dd = SN[j] - SN[j + ctau]; s += dd * dd; }
        ccum += s;
        DY[ctau] = (ccum > 0) ? (s * ctau / ccum) : 1;
        ctau += 1;
        if (ctau > taumax) { busy = 0; finishAnalysis(); }
    }

    TVoice t1, t2; Psola ps1, ps2; Shifter s0, s1, s2; TbFilter tA, tB;

    // ---------- uma amostra (@sample) ----------
    void tick(double in, double& outL, double& outR) {
        DL[w] = in;
        lp1 = in + lpA * (lp1 - in);
        lp2 = lp1 + lpA * (lp2 - lp1);
        if (++dcnt >= DEC) { dcnt = 0; CB[cpos] = lp2; cpos = (cpos + 1) & CBMASK; }
        hopcnt += 1;
        if (hopcnt >= hop && !busy) { hopcnt = 0; startAnalysis(); }
        if (busy) stepAnalysis();

        winCur = winT + aWin * (winCur - winT);
        mainSh = mainT + aMain * (mainSh - mainT);
        h1 = h1T + aH * (h1 - h1T);
        h2 = h2T + aH * (h2 - h2T);

        double mainOn = (std::fabs(mainT) > 0.5) ? 1 : 0;
        xf = mainOn + aX * (xf - mainOn);
        hx = harm + aX * (hx - harm);

        double mainOut = (xf > 0.0001) ? shifter(s0, mainSh, 0) : 0;
        double dry = in * (1 - xf) + mainOut * xf;

        double ea = std::fabs(in);
        env = (ea > env) ? (ea + aEA * (env - ea)) : (ea + aER * (env - ea));
        bool snd = (env > gate * 2 && curNote >= 0);
        double lay = (dynMode == 0) ? 1 : ((dynMode == 1) ? 2 : ((env > 0.25) ? 2 : 1));
        double tbAmp = env * 3.5 * tbScale;

        double vgT = ((double)nAbs - lastVoiced < 0.035 * srate) ? 1 : 0;
        vgate = vgT + ((vgT > vgate) ? aVA : aVR) * (vgate - vgT);
        double v1 = 0, v2 = 0;
        if (hx > 0.0001 && iv1) {
            if (tim1 >= 2 && tim1 <= 5 && tbLoaded) v1 = tvTick(t1, tn1, tf1, lay, tim1 - 2, snd) * tbAmp * g1 * hx;
            else if (tim1 == 6) v1 = psTick(ps1, h1, vd1) * g1 * hx * vgate;
            else { v1 = shifter(s1, h1, vd1) * g1 * hx; if (tim1 == 1) v1 = tA.run(v1); }
        }
        if (hx > 0.0001 && iv2) {
            if (tim2 >= 2 && tim2 <= 5 && tbLoaded) v2 = tvTick(t2, tn2, tf2, lay, tim2 - 2, snd) * tbAmp * g2 * hx;
            else if (tim2 == 6) v2 = psTick(ps2, h2, vd2) * g2 * hx * vgate;
            else { v2 = shifter(s2, h2, vd2) * g2 * hx; if (tim2 == 1) v2 = tB.run(v2); }
        }
        double o0 = (dry * gdry + v1 * l1 + v2 * l2) * gout;
        double o1 = (dry * gdry + v1 * r1 + v2 * r2) * gout;
        if (eqMode > 0) { o0 = eqL.run(o0); o1 = eqR.run(o1); }
        auto lim = [](double o) { return (o > 1.5) ? 1.0 : ((o < -1.5) ? -1.0 : (o - 0.148148 * o * o * o)); };
        outL = lim(o0); outR = lim(o1);
        w = (w + 1) & DLMASK;
        nAbs += 1;
    }
};

} // namespace tfx
