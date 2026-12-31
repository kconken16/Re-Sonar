// Efectos de cada canal y microfono. Sin nada de Windows, para poder medirlos aparte. Estereo entrelazado, 32 bits.
#pragma once
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

struct Fx {   // todo en 0 = pasa intacto
  float eq[8] = {}, graves = 0, rev = 0, eco = 0, voces = 0, ancho = 0, parejo = 0, ruido = 0, tecl = 0, puerta = 0, eses = 0, tono[2] = {}, vel = 35; int sala = 0, modo = 0; bool mic = false; float pt[2][3] = {{-2.25f, .8f, .1f}, {-.89f, .8f, .1f}};   // modo 1: 3D, 2: 8D
  bool nada() const { for (float e : eq) if (e) return false; return !(graves || rev || eco || voces || ancho || parejo || ruido || tecl || puerta || eses || tono[0] || tono[1] || modo); }
};
// La IA de ruido (DeepFilterNet) vive en su propia DLL; quien la carga da esta interfaz. 48 kHz, un canal
struct Limpiador { virtual ~Limpiador() {} virtual void pasar(const float* in, float* out, int n, float limite, float extra) = 0; };

struct Bq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {};
  void pon(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
  void pico(double fs, double f, double q, double db) { double A = pow(10, db / 40), w = 2 * M_PI * std::min(f, fs * .45) / fs, al = sin(w) / (2 * q), c = cos(w); pon(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
  void repisa(double fs, double f, double db, bool alta) { double A = pow(10, db / 40), w = 2 * M_PI * std::min(f, fs * .45) / fs, c = cos(w) * (alta ? -1 : 1), s = sin(w) / 2 * sqrt(2.), k = 2 * sqrt(A) * s, g = alta ? -1 : 1; pon(A * ((A + 1) - (A - 1) * c + k), g * 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - k), (A + 1) + (A - 1) * c + k, g * -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k); }
  void baja(double fs, double f, double q = .707) { double w = 2 * M_PI * std::min(f, fs * .45) / fs, al = sin(w) / (2 * q), c = cos(w); pon((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
  void alta(double fs, double f, double q = .707) { double w = 2 * M_PI * std::min(f, fs * .45) / fs, al = sin(w) / (2 * q), c = cos(w); pon((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
  float op(float x, int c = 0) { float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
};
struct Linea { std::vector<float> d; int p = 0; void largo(int n) { if ((int)d.size() != n) { d.assign(n, 0); p = 0; } } void mete(float x) { d[p] = x; if (++p >= (int)d.size()) p = 0; }
  float lee(float atras) const { int n = (int)d.size(); float q = p - 1 - atras; while (q < 0) q += n; int i = (int)q; float f = q - i; return d[i % n] * (1 - f) + d[(i + 1) % n] * f; } };

struct Reverb {   // red de 8 retardos: el tamano del lugar cambia el largo y la caida
  Linea l[8], pre; float lp[8] = {}, g[8] = {}, am = .3f; int n[8] = {}; float ult = -1; int sala = -1;
  void pon(float fs, int s) { if (fs == ult && s == sala) return; ult = fs; sala = s; static const float T[4] = {.55f, 1.f, 2.2f, 5.f}, E[4] = {.55f, .8f, 1.25f, 1.7f}, A[4] = {.45f, .3f, .3f, .22f}, P[4] = {.006f, .012f, .028f, .045f}; static const int B[8] = {1153, 1327, 1559, 1801, 2089, 2381, 2741, 3137};
    for (int i = 0; i < 8; i++) { n[i] = (int)(B[i] * E[s] * fs / 48000); l[i].largo(n[i] + 2); g[i] = powf(10, -3.f * n[i] / fs / T[s]); lp[i] = 0; } am = A[s]; pre.largo((int)(P[s] * fs) + 2); }
  void op(float L, float R, float& ol, float& orr) { float o[8], s = 0; pre.mete((L + R) * .5f); float in = pre.lee((float)pre.d.size() - 2); for (int i = 0; i < 8; i++) { float x = l[i].lee((float)n[i] - 1); lp[i] += (x - lp[i]) * (1 - am); o[i] = lp[i] * g[i]; s += o[i]; } s *= .25f; for (int i = 0; i < 8; i++) l[i].mete(o[i] - s + (i & 1 ? -in : in) * .5f); ol = o[0] + o[2] - o[4] + o[6]; orr = o[1] - o[3] + o[5] + o[7]; }
};
struct Tono {   // cambia la voz de grave a aguda con dos lecturas cruzadas
  Linea d; float f = 0; float op(float x, float r, float fs) { int W = (int)(fs * .030f); d.largo(W * 2 + 8); d.mete(x); f += (1 - r) / W; f -= floorf(f); float g = f + .5f; g -= floorf(g); auto w = [](float p) { float s = sinf(p * (float)M_PI); return s * s; }; return d.lee(f * W + 1) * w(f) + d.lee(g * W + 1) * w(g); } };
struct Oido {   // de donde viene el sonido: tiempo, sombra de la cabeza, altura y distancia
  Linea d; float t[2] = {-1, -1}, g[2] = {}, k[2] = {}, s[2] = {}, z = 0, zg = 0; Bq oreja; int cuenta = 0;
  void op(float x, float az, float alto, float dist, float fs, float& L, float& R) {
    d.largo((int)(fs * .004f) + 4); float lat = sinf(az), atras = std::max(0.f, -cosf(az)), cer = 1.35f / (.55f + dist);
    if (!(cuenta++ & 63)) oreja.pico(fs, 6500 + alto * 3500, 1.3, alto > .02f || atras > .02f ? -4 - 9 * atras + 12 * alto * (1 - atras) : 0);
    zg += (atras - zg) * .002f; z += (x - z) * (1 - .62f * zg); d.mete(oreja.op(z)); float* o[2] = {&L, &R};
    for (int e = 0; e < 2; e++) { float q = e ? lat : -lat, tt = fs * .00036f * (1 - q) + 1, gg = cer * (.62f + .38f * q), kk = q < 0 ? 1 + q * .80f : 1; if (t[e] < 0) { t[e] = tt; g[e] = gg; k[e] = kk; } t[e] += (tt - t[e]) * .002f; g[e] += (gg - g[e]) * .002f; k[e] += (kk - k[e]) * .002f; float v = d.lee(t[e]); s[e] += (v - s[e]) * k[e]; *o[e] += s[e] * g[e]; } }
};
struct Freno {   // limitador: mira 3 ms adelante, nunca pasa de -0.4 dB
  Linea l, r; std::vector<float> w; int p = 0; float g = 1;
  void op(float& L, float& R, float fs) { int n = (int)(fs * .003f); if ((int)w.size() != n) { w.assign(n, 1); l.largo(n + 1); r.largo(n + 1); p = 0; } float m = std::max(fabsf(L), fabsf(R)), q = m > .955f ? .955f / m : 1; w[p] = q; if (++p >= n) p = 0; float mn = 1; if (q < 1 || g < .9999f) for (float x : w) mn = std::min(mn, x); g += (mn - g) * (mn < g ? 1 - expf(-5.f / n) : 1 - expf(-1.f / (.09f * fs)));
    l.mete(L); r.mete(R); L = std::clamp(l.lee((float)n - 1) * g, -.98f, .98f); R = std::clamp(r.lee((float)n - 1) * g, -.98f, .98f); } };

// Aprende a que volumen hablas y apaga lo que quede muy por debajo: musica de fondo, otra persona, teclado
struct SoloVoz {
  void sabido(float s) { if (s > 1.02f && s <= 32) { sube = va = voz = s; ref = alto = .02f; } }   // lo de la vez pasada es una pista: hoy se confirma con la voz
  float e = 0, ref = .003f, g = 0, r = 0, sube = 1, va = 1, cru = 0, crL = 0; int cola = 0, k = 0, n = 0; bool abre = false, sabe = false; float alto = .003f, oye = 0, sal = 1, voz = 0;   // voz: lo que hizo falta subir la ultima vez que hablaste de verdad
  void cambia(float w) { ref *= w / sube; e *= w * w / (sube * sube); sube = w; }
  std::vector<float> d;
  void antes(float* x, int m, float fs) {
    // la IA borra una senal muy bajita como si fuera ruido: si entra algo y no sale nada, se sube hasta que la reconozca
    float s = 0; for (int i = 0; i < m; i++) s += x[i] * x[i]; s = sqrtf(s / std::max(m, 1)); float t = m / fs; cru += (s - cru) * (1 - expf(-t / (s > cru ? .04f : .8f))); if (!sabe && cru > .0005f && r < cru * sube * .05f && cru * sube < .03f) { float w = std::min(sube * powf(10, 14 * t / 20), 32.f); ref *= w / sube; e *= w * w / (sube * sube); sube = w; }
    // si con lo que sube se va a saturar, baja en el momento y no despues del grito
    float pk = 0; for (int i = 0; i < m; i++) pk = std::max(pk, fabsf(x[i])); if (sube > 1 && pk * sube > .7f) cambia(std::max({1.f, .55f / pk, sube * .6f}));
    for (int i = 0; i < m; i++) { va += (sube - va) * (1 - expf(-1 / (fs * .02f))); x[i] = std::clamp(x[i] * va, -.98f, .98f); } }
  float op(float x, float fuerza, float fs) {
    if ((int)d.size() != (int)(fs * .006f)) { d.assign((size_t)(fs * .006f), 0); k = 0; e = g = 0; } float s = d[k]; d[k] = x; if (++k >= (int)d.size()) k = 0;   // 6 ms de adelanto: no se come el principio de las palabras
    float q = x * x; e += (q - e) * (1 - expf(-1 / (fs * (q > e ? .006f : .03f)))); if (!(n++ & 15)) { r = sqrtf(e); float t = 16 / fs; if (r > ref) ref += (r - ref) * (1 - expf(-t / .35f)); else ref += (std::max(r, .0006f) - ref) * (1 - expf(-t / (abre ? 12 : 600)));
      alto = std::max(ref, alto * expf(-t / 90)); if (!abre && r > ref * .035f && r > .0004f) { oye += t; if (oye > .12f) ref = std::max(ref * expf(-t / .5f), std::max(alto * (oye > 5 ? .2f : .35f), .0006f)); } else oye = std::max(0.f, oye - t * .5f);   // hablas mas bajo que antes: la puerta baja a buscarte
      float um = std::clamp(ref * powf(10, -(27 - 9 * fuerza) / 20), .00012f, .010f); if (r > um) { abre = true; cola = (int)(fs * .3f / 16); } else if (r < um * .45f && cola > 0 && --cola == 0) abre = false; else if (r >= um * .45f && abre) cola = std::max(cola, (int)(fs * .1f / 16));
      if (abre && r > ref * .5f && r / va > .0006f) { if (ref > .03f && r > .02f) sabe = true; float falta = .05f / ref, p = falta > 3 ? 9.f : falta > 1.12f ? 2.f : falta < .4f ? -36.f : falta < .8f ? -12.f : 0; float w = std::clamp(sube * powf(10, p * t / 20), 1.f, 32.f);
        // el teclado y la respiracion tambien abren la puerta: sin hablar no puede pasar de 8 dB sobre lo que tu voz necesito
        if (voz > 0 && w > voz * 2.5f && p > 0) w = std::max(std::min(sube, w), voz * 2.5f); cambia(w); if (sabe && r > .03f && falta < 1.6f) voz = voz <= 0 || sube < voz ? sube : voz * powf(10, .02f * t / 20); else if (voz > 0) voz = std::min(32.f, voz * powf(10, .05f * t / 20)); } }
    float m = abre ? 1 : .006f + .1f * (1 - fuerza); g += (m - g) * (1 - expf(-1 / (fs * (m > g ? .004f : .07f)))); float w = ref > .0006f ? std::clamp(.09f / ref, 1.f, 4.f) : 1; sal += (w - sal) * (1 - expf(-1 / (fs * .4f))); if (float a = fabsf(x) * sal; a > .7f) sal += (.7f / fabsf(x) - sal) * (1 - expf(-1 / (fs * .0015f))); return s * g * sal; }   // sale siempre a un volumen que las apps reconocen como voz
};
struct Efectos {
  std::mutex m; Fx nuevo, f; bool cambio = true, usa = false; float fs = 0; std::unique_ptr<Limpiador> ia, iaNueva;
  Bq eq[8], sub, armLP, armHP, vozP, vozA, brillo, cuerpo, eseHP, eseB, corte, anchoHP; Reverb rv; Linea ecoL, ecoR, dec; Tono tn; Oido oi[2]; Freno fr; int cE = 0; SoloVoz sv; float ecoF[2] = {}, env = 0, gan = 1, pu = 0, piso = .001f, eE = 0, eT = 1, giro = 0, mez = 0; std::vector<float> a, b, seco;
  void pon(const Fx& x) { std::lock_guard<std::mutex> k(m); nuevo = x; cambio = true; }
  void ponIA(std::unique_ptr<Limpiador> x) { std::lock_guard<std::mutex> k(m); iaNueva = std::move(x); }
  static float db(float d) { return powf(10, d / 20); }
  void ajustar() {
    static const double HZ[8] = {60, 150, 400, 1000, 2400, 6000, 10000, 15000}; for (int i = 0; i < 8; i++) { if (!i) eq[i].repisa(fs, 90, f.eq[i], false); else if (i == 7) eq[i].repisa(fs, 12500, f.eq[i], true); else eq[i].pico(fs, HZ[i], .95, f.eq[i]); }
    sub.pico(fs, 52, .75, f.graves * 13); armLP.baja(fs, 105); armHP.alta(fs, 70); vozP.pico(fs, 2700, .7, f.voces * (f.mic ? 7 : 6)); vozA.repisa(fs, 220, -f.voces * (f.mic ? 3 : 5), false); brillo.repisa(fs, 3200, f.tono[1] * 7, true); cuerpo.repisa(fs, 230, -f.tono[1] * 6, false); eseHP.alta(fs, 5200); corte.alta(fs, 75); anchoHP.alta(fs, 220); rv.pon(fs, std::clamp(f.sala, 0, 3)); ecoL.largo((int)(fs * .34f) + 2); ecoR.largo((int)(fs * .34f) + 2); dec.largo((int)(fs * .014f) + 2);
  }
  // Procesa en el sitio
  void pasar(float* x, int n, float frec) {
    { std::unique_lock<std::mutex> k(m, std::try_to_lock); if (k.owns_lock() && iaNueva) ia = std::move(iaNueva); if (k.owns_lock() && (cambio || frec != fs)) { f = nuevo; cambio = false; fs = frec; usa = !f.nada(); if (usa) ajustar(); } } if (!fs) return; if (!usa && mez <= 0) return;
    seco.assign(x, x + n * 2); if (f.mic) voz(x, n); else canal(x, n);
    float paso = 1 / (fs * .012f); for (int i = 0; i < n; i++) { fr.op(x[i * 2], x[i * 2 + 1], fs); mez = std::clamp(mez + (usa ? paso : -paso), 0.f, 1.f); if (mez < 1) for (int c = 0; c < 2; c++) x[i * 2 + c] = seco[i * 2 + c] * (1 - mez) + x[i * 2 + c] * mez; }   // encender y apagar sin chasquido
  }
  float nivel(float L, float R, float fuerza, float meta, float maxs) {   // volumen parejo: sube lo bajito y frena lo fuerte
    float e = (L * L + R * R) * .5f; env += (e - env) * (e > env ? 1 - expf(-1 / (.012f * fs)) : 1 - expf(-1 / (.35f * fs))); float r = sqrtf(env) + 1e-7f, q = r < .0025f ? 1 : std::clamp(powf(meta / r, .85f * fuerza), .1f, maxs); gan += (q - gan) * (q < gan ? 1 - expf(-1 / (.008f * fs)) : 1 - expf(-1 / (.5f * fs))); return gan; }
  void sala(float& L, float& R) { if (f.eco > 0) { float dl = ecoL.lee((float)ecoL.d.size() - 2), dr = ecoR.lee((float)ecoR.d.size() - 2), fb = .28f + .47f * f.eco; ecoF[0] += (dl - ecoF[0]) * .45f; ecoF[1] += (dr - ecoF[1]) * .45f; if (f.mic) { ecoL.mete(L + ecoF[0] * fb); ecoR.mete(R + ecoF[1] * fb); } else { ecoL.mete((L + R) * .5f + ecoF[1] * fb); ecoR.mete(ecoF[0]); } float w = .25f + .5f * f.eco; L += dl * w; R += dr * w; }
    if (f.rev > 0) { float a1, b1; rv.op(L, R, a1, b1); if (f.mic) a1 = b1 = (a1 + b1) * .5f; float w = .9f * powf(f.rev, .8f), s = 1 - .38f * f.rev; L = L * s + a1 * w; R = R * s + b1 * w; } }
  void canal(float* x, int n) {
    float mx = 0; for (float e : f.eq) mx = std::max(mx, e); float pre = db(-.45f * mx - 4.5f * f.graves - (f.voces ? 2 : 0)), w = .25f + f.vel / 100 * 2.2f;
    for (int i = 0; i < n; i++) { float L = x[i * 2] * pre, R = x[i * 2 + 1] * pre;
      for (int k = 0; k < 8; k++) if (f.eq[k]) { L = eq[k].op(L, 0); R = eq[k].op(R, 1); }
      if (f.graves > 0) { L = sub.op(L, 0); R = sub.op(R, 1); float g = armLP.op((L + R) * .5f), h = armHP.op(tanhf(g * 3.2f)) * .30f * f.graves; L += h; R += h; }
      if (f.voces > 0) { float M = (L + R) * .5f, S = (L - R) * .5f; M = vozA.op(vozP.op(M)); S *= 1 - .6f * f.voces; L = M + S; R = M - S; }
      if (f.ancho > 0) { float M = (L + R) * .5f, S = (L - R) * .5f, q = anchoHP.op(M); dec.mete(q); S = S * (1 + 1.7f * f.ancho) + dec.lee(fs * .0113f) * .55f * f.ancho; L = M + S; R = M - S; }
      if (f.parejo > 0) { float g = nivel(L, R, f.parejo, .16f, 7); L *= g; R *= g; }
      if (f.modo) { if (f.modo == 2) { giro += w / fs; if (giro > 6.2831853f) giro -= 6.2831853f; } float in[2] = {L, R}; L = R = 0; for (int s = 0; s < 2; s++) { float a = f.pt[s][0] + (f.modo == 2 ? giro : 0); oi[s].op(in[s], atan2f(cosf(a), -sinf(a)), f.pt[s][2], f.pt[s][1], fs, L, R); } }
      sala(L, R); x[i * 2] = L; x[i * 2 + 1] = R; }
  }
  void voz(float* x, int n) {
    a.resize(n); b.resize(n); for (int i = 0; i < n; i++) a[i] = (x[i * 2] + x[i * 2 + 1]) * .5f; bool lim = f.ruido > 0 || f.tecl > 0; if (f.ruido > .3f) sv.antes(a.data(), n, fs);
    if (lim && ia && fs == 48000) { ia->pasar(a.data(), b.data(), n, f.ruido >= .9f || f.tecl >= .9f ? 100 : 8 + 42 * std::max(f.ruido, f.tecl * .8f), 0.f); a.swap(b); }
    float mx = 0; for (float e : f.eq) mx = std::max(mx, e); float pre = db(-.4f * mx), r = powf(2, f.tono[0] * 7 / 12), at = 1 - expf(-1 / (.004f * fs)), re = 1 - expf(-1 / (.12f * fs)); bool pt = fabsf(f.tono[0]) > .02f; float cal = std::max(f.puerta, lim && f.ruido <= 0 ? f.tecl * .6f : 0), solo = f.ruido > 0 ? std::clamp((f.ruido - .3f) / .7f, 0.f, 1.f) : 0;
    for (int i = 0; i < n; i++) { float v = corte.op(a[i]); if (solo > 0) v = sv.op(v, solo, fs);
      if (cal > 0) { float e = fabsf(v); pu += (e - pu) * (e > pu ? at : re * .5f); piso += (pu - piso) * (pu < piso ? 1e-4f : 1.5e-6f); float um = std::max(.0035f, piso * 3), q = pu > um ? 1 : powf(pu / um, 1 + 3 * cal); eT += ((1 - cal) + cal * q - eT) * (q > eT ? at : re); v *= eT; }
      if (pt) v = tn.op(v, r, fs); v *= pre; for (int k = 0; k < 8; k++) if (f.eq[k]) v = eq[k].op(v); if (f.tono[1]) v = cuerpo.op(brillo.op(v)); if (f.voces > 0) v = vozA.op(vozP.op(v));
      if (f.eses > 0) { float e = fabsf(eseHP.op(v)); eE += (e - eE) * (e > eE ? at * 2 : re); if (!(cE++ & 31)) eseB.repisa(fs, 5600, eE > .016f ? std::max(-18.f, 20 * log10f(.016f / eE) * .9f * f.eses) : 0, true); v = eseB.op(v); }
      if (f.parejo > 0) v *= nivel(v, v, f.parejo, .13f, 6); float L = v, R = v; sala(L, R); x[i * 2] = L; x[i * 2 + 1] = R; }
  }
};
