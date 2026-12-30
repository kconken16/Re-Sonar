// Apertura: el logo flota sin fondo, suelta dos pings, encuentra senales y se enciende. Ventana propia, en su hilo, sin tapar el escritorio.
#pragma once
#include "motor.h"
#include <atomic>
#include <functional>
#include <mmsystem.h>
#include <thread>

struct LuzLogo {   // dibuja un cuadro en BGRA con alfa ya multiplicado. La luz es simetrica: se calcula un cuarto y se refleja
  int N = 0, H = 0; float z = 1; std::vector<float> m1, m2, L; static constexpr double B = 3.02;   // B: el golpe
  struct Sen { float x, y; double t = -1; float b = 0; int v = -1; } se[4] = {{-86, -40}, {92, -14}, {-70, 46}, {64, -66}};
  static float c1(float x) { return std::clamp(x, 0.f, 1.f); } static float su(double x) { float v = c1((float)x); return v * v * (3 - 2 * v); }
  static void trazo(Gdiplus::GraphicsPath& p, std::initializer_list<float> l) { std::vector<Gdiplus::PointF> v; for (auto i = l.begin(); i != l.end(); i += 2) v.push_back({i[0], i[1]}); p.AddPolygon(v.data(), (int)v.size()); }
  static void caja(Gdiplus::GraphicsPath& p, float x, float y, float w, float h) { p.AddRectangle(Gdiplus::RectF(x, y, w, h)); }
  void difuso(std::vector<float>& m, float s) {   // tres pasadas de caja: casi una campana
    int r = std::max(1, (int)lroundf(s * .98f)); std::vector<float> t(N); for (int k = 0; k < 3; k++) for (int eje = 0; eje < 2; eje++) for (int i = 0; i < N; i++) {
      auto at = [&](int j) -> float& { return eje ? m[(size_t)j * N + i] : m[(size_t)i * N + j]; }; double a = 0; for (int j = -r; j <= r; j++) if (j >= 0 && j < N) a += at(j); for (int j = 0; j < N; j++) { t[j] = (float)(a / (2 * r + 1)); if (j + r + 1 < N) a += at(j + r + 1); if (j - r >= 0) a -= at(j - r); } for (int j = 0; j < N; j++) at(j) = t[j]; }
  }
  void preparar(int n) {
    N = n & ~1; H = N / 2; z = N / 300.f; m1.assign((size_t)N * N, 0); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float a = fabsf(x + .5f - H) / z, b = fabsf(y + .5f - H) / z; if ((a < 21 && b < 46) || (a > 27 && a < 34 && b < 30) || (a > 40 && a < 47 && b < 15)) m1[(size_t)y * N + x] = 1; }
    m2 = m1; difuso(m1, 5.46f * z); difuso(m2, 1.68f * z); L.resize((size_t)H * H * 4); for (auto& s : se) s.t = -1, s.b = 0, s.v = -1;
  }
  float mapa(const std::vector<float>& m, float x, float y) const { x += H - .5f; y += H - .5f; if (x < 0 || y < 0 || x >= N - 1 || y >= N - 1) return 0; int i = (int)x, j = (int)y; float u = x - i, v = y - j; const float* p = &m[(size_t)j * N + i]; return (p[0] * (1 - u) + p[1] * u) * (1 - v) + (p[N] * (1 - u) + p[N + 1] * u) * v; }
  static float tramo(float x, std::initializer_list<std::pair<float, float>> l) { auto a = l.begin(); for (auto b = a + 1; b != l.end(); a = b++) if (x <= b->first) return a->second + (b->second - a->second) * (x - a->first) / (b->first - a->first); return 0; }
  float alfa(double u) const { return su(u / .32) * (1 - su((u - B - 1.45) / .8)); }
  void cuadro(uint32_t* px, double u) {
    static const float V[3] = {46, 224, 127}, C[3] = {214, 255, 232}; float en = su(u / .32), sa = 1 - su((u - B - 1.45) / .8), re = su((u - B + .03) / .42), de = u > B ? (float)exp(-(u - B) * 2.8) : 0, pu = u < B ? (float)exp(-fmod(u, 1.4) * 3.4) : 0;
    float esc = (.94f + .06f * en + .05f * de) * (1 + (1 - sa) * .05f), Z = z * esc, f = (.12f + .34f * su(u / B) + .24f * pu) * (1 - re) + re * .72f + de * .5f;
    struct Onda { float x, y, r, a, k; }; std::vector<Onda> ol; int num = 0; static const double ON[5][2] = {{.02, 1.1}, {1.42, 1.1}, {B, 1.6}, {B + .28, 1.1}, {B + 1.1, .5}};
    for (auto& o : ON) { int id = num++; double q = (u - o[0]) / 2.6; if (q < 0 || q > 1) continue; float m = 1 - (float)pow(1 - q, 2), d = m * Z * 92, x = Z * (40 + m * 6) + d, y = Z * (42 + m * 4) + d;
      for (int i = 0; i < 4; i++) { auto& s = se[i]; if ((id == 1 || (id == 0 && i < 2)) && u < B && fabsf(s.x * Z) <= x && fabsf(s.y * Z) <= y) { if (s.t < 0) s.t = u; if (s.v != id) s.v = id, s.b = 1; } }
      ol.push_back({x, y, std::min(x, y) * (.2f + .8f * c1((float)q * 2.2f)), sinf(c1((float)q * 7) * 1.5708f) * (float)pow(1 - q, 1.5) * (float)o[1], 1 - (float)q * .45f}); }
    float R1 = Z * (92 + f * 34), R2 = Z * (66 + f * 18); float g1 = c1(.5f + .4f * f), g2 = c1(.5f + .5f * f); const float an[4] = {13, 5, 1.5f, .55f}, op[4] = {.05f, .11f, .3f, .85f};
    for (int y = 0; y < H; y++) for (int x = 0; x < H; x++) {
      float X = x + .5f, Y = y + .5f, p[4] = {0, 0, 0, 0}; auto pon = [&](const float* c, float a) { if (a <= .0004f) return; if (a > 1) a = 1; for (int i = 0; i < 3; i++) p[i] = c[i] * a + p[i] * (1 - a); p[3] = a + p[3] * (1 - a); };
      float r = sqrtf(X * X + Y * Y); if (r < R1) pon(V, f * tramo(r / R1, {{0, .34f}, {.4f, .2f}, {.72f, .055f}, {1, 0}})); if (r < R2) { float t = r / R2, k = c1(t * 2); float c[3]; for (int i = 0; i < 3; i++) c[i] = C[i] + (V[i] - C[i]) * k; pon(c, f * tramo(t, {{0, .55f}, {.5f, .42f}, {.8f, .12f}, {1, 0}})); }
      for (auto& o : ol) { float qx = X - o.x + o.r, qy = Y - o.y + o.r, d = fabsf(sqrtf(std::max(qx, 0.f) * std::max(qx, 0.f) + std::max(qy, 0.f) * std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - o.r); if (d > Z * 7.5f) continue; for (int i = 0; i < 4; i++) { float w = Z * an[i] * o.k, cu = c1(w * .5f - d + .5f) * std::min(1.f, w); if (!i) cu = c1(1 - d / (w * .5f + .5f)) * 1.6f; if (cu > 0) pon(i == 3 ? C : V, c1(o.a * op[i]) * cu); } }
      pon(V, c1(mapa(m1, X / esc, Y / esc) * 1.15f) * g1); pon(V, c1(mapa(m2, X / esc, Y / esc) * 1.1f) * g2);
      uint32_t v = (uint32_t)(p[3] * 255 + .5f) << 24 | (uint32_t)(p[0] + .5f) << 16 | (uint32_t)(p[1] + .5f) << 8 | (uint32_t)(p[2] + .5f); px[(size_t)(H + y) * N + H + x] = px[(size_t)(H + y) * N + H - 1 - x] = px[(size_t)(H - 1 - y) * N + H + x] = px[(size_t)(H - 1 - y) * N + H - 1 - x] = v;
    }
    using namespace Gdiplus; Bitmap bm(N, N, N * 4, PixelFormat32bppPARGB, (BYTE*)px); Graphics g(&bm); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHighQuality); auto col = [](float a, const float* c) { return Color((BYTE)(c1(a) * 255), (BYTE)c[0], (BYTE)c[1], (BYTE)c[2]); };
    if (u < B + .05) for (int i = 0; i < 4; i++) { auto& s = se[i]; if (s.t < 0) continue; s.b *= .97f; float k2 = su((u - B + .95 + i * .03) / .95); k2 *= k2; float X = H + s.x * Z * (1 - k2), Y = H + s.y * Z * (1 - k2), l = c1((float)(u - s.t) * 7) * (.55f + .45f * s.b), R = Z * (9 + 6 * s.b), ex = (float)(u - s.t) * 1.3f; GraphicsPath gp; gp.AddEllipse(X - R, Y - R, R * 2, R * 2); PathGradientBrush pb(&gp); pb.SetCenterColor(col(.6f * l, V)); Color fu(0, 46, 224, 127); int n = 1; pb.SetSurroundColors(&fu, &n); g.FillPath(&pb, &gp); SolidBrush pt(col(l, C)); float q = Z * (1.7f + .8f * s.b); g.FillEllipse(&pt, X - q, Y - q, q * 2, q * 2); if (ex < 1) { Pen pe(col((1 - ex) * .9f, V), Z * .6f); q = Z * (3 + 13 * ex); g.DrawEllipse(&pe, X - q, Y - q, q * 2, q * 2); } }
    g.TranslateTransform((float)H, (float)H); g.ScaleTransform(Z, Z); SolidBrush ne(Color(255, 0, 0, 0)), bl(Color((BYTE)(re * 255), 245, 245, 246)), ve(Color((BYTE)(re * 255), 46, 224, 127)), me(Color((BYTE)(re * 255), 166, 255, 208)); { GraphicsPath p; caja(p, -21, -46, 42, 92); caja(p, -34, -30, 7, 60); caja(p, 27, -30, 7, 60); caja(p, -47, -15, 7, 30); caja(p, 40, -15, 7, 30); g.FillPath(&ne, &p); }
    if (re < 1) { Pen pe(Color((BYTE)(255 * (1 - re) * (.25f + .75f * su(u / B))), 217, 255, 233), .9f); pe.SetLineJoin(LineJoinRound); PointF q[7] = {{-21, 2}, {-11.5f, 2}, {-6, 6.5f}, {-2.5f, 16.5f}, {7, -17}, {11.5f, -5}, {21, -5}}; g.DrawLines(&pe, q, 7); }
    if (re > 0) { { GraphicsPath p; trazo(p, {-21, -46, 21, -46, 21, -10, 13, -10, 6, -26, -3, 8, -10, -12, -14, -3, -21, -3}); g.FillPath(&bl, &p); } { GraphicsPath p; trazo(p, {-21, 7, -9, 7, -2, 25, 8, -8, 10, 0, 21, 0, 21, 46, -21, 46}); g.FillPath(&ve, &p); }
      float vb = u > B ? (float)exp(-(u - B) * 1.5) * .2f : 0; for (int k = 0; k < 2; k++) { GraphicsState st = g.Save(); g.ScaleTransform(1, 1 + vb * fabsf(sinf((float)(u - B) * 7 - k * .6f))); GraphicsPath a, b; if (!k) { caja(a, -34, -30, 7, 27); caja(a, 27, -30, 7, 20); caja(b, -34, 7, 7, 23); caja(b, 27, 0, 7, 30); g.FillPath(&bl, &a); g.FillPath(&ve, &b); } else { caja(a, -47, -15, 7, 30); caja(a, 40, -15, 7, 30); g.FillPath(&me, &a); } g.Restore(st); } }
  }
};

struct Apertura {
  std::thread h; std::atomic<bool> salta{false}, viva{false}; std::vector<BYTE> son; ~Apertura() { parar(); }
  void parar() { salta = true; if (h.joinable()) h.join(); }
  // lista: se llama desde el hilo de la apertura cuando ya puede verse la ventana (o si se salta)
  bool empezar(HINSTANCE hi, int volumen, std::function<void()> lista) {
    if (viva) return false; if (h.joinable()) h.join(); salta = false; viva = true; PlaySoundW(0, 0, 0); son.clear();
    if (volumen > 0) if (HRSRC r = FindResourceW(hi, MAKEINTRESOURCEW(13), RT_RCDATA)) { auto* p = (const BYTE*)LockResource(LoadResource(hi, r)); son.assign(p, p + SizeofResource(hi, r)); float g = volumen / 100.f; for (size_t i = 44; i + 1 < son.size(); i += 2) { short* s = (short*)&son[i]; *s = (short)(*s * g); } }
    h = std::thread([this, hi, lista] { correr(hi, lista); viva = false; }); return true;
  }
  static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { auto* p = (Apertura*)GetWindowLongPtrW(w, GWLP_USERDATA); if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN) { if (p) p->salta = true; return 0; } if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE; if (m == WM_NCHITTEST) return HTCLIENT; return DefWindowProcW(w, m, a, b); }
  void correr(HINSTANCE hi, const std::function<void()>& lista) {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); static bool una = false; if (!una) { una = true; WNDCLASSW c{}; c.hInstance = hi; c.lpfnWndProc = proc; c.lpszClassName = L"ReSonarA"; c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c); }
    POINT c{}; GetCursorPos(&c); MONITORINFO mi{}; mi.cbSize = sizeof mi; GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTOPRIMARY), &mi); RECT a = mi.rcWork; int n = std::clamp((int)(std::min(a.right - a.left, a.bottom - a.top) * .64f), 360, 1000) & ~1; LuzLogo lu; lu.preparar(n);
    HWND w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ReSonarA", L"Re-Sonar", WS_POPUP, (a.left + a.right - n) / 2, (a.top + a.bottom - n) / 2, n, n, 0, 0, hi, 0); if (!w) { lista(); return; } SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)this);
    HDC s = GetDC(0), d = CreateCompatibleDC(s); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), n, -n, 1, 32, BI_RGB}; void* px = nullptr; HBITMAP hb = CreateDIBSection(s, &bi, DIB_RGB_COLORS, &px, 0, 0); HGDIOBJ ant = SelectObject(d, hb); bool dada = false; int cu = 0;
    if (hb) { if (!son.empty()) PlaySoundW((LPCWSTR)son.data(), 0, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double u = 0, corte = 0;
      while (true) { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } QueryPerformanceCounter(&t1); u = (double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart - .06; if (u < 0) u = 0; if (salta && !corte) { corte = u + 1e-6; PlaySoundW(0, 0, 0); if (!dada) dada = true, lista(); }
        if (!dada && u > LuzLogo::B + 1.35) { dada = true; lista(); } float al = lu.alfa(u); if (corte) al *= 1 - LuzLogo::su((u - corte) / .22); if (u > LuzLogo::B + 2.3 || (corte && u - corte > .22)) break;
        lu.cuadro((uint32_t*)px, u); GdiFlush(); SIZE q{n, n}; POINT o{0, 0}; BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(al * 255), AC_SRC_ALPHA}; UpdateLayeredWindow(w, s, 0, &q, d, &o, 0, &bf, ULW_ALPHA); if (!cu++) ShowWindow(w, SW_SHOWNOACTIVATE); QueryPerformanceCounter(&t1); double ms = 1000. * (t1.QuadPart - t0.QuadPart) / fq.QuadPart - (u + .06) * 1000; if (ms < 15) Sleep((DWORD)(15 - ms)); }
      logf("apertura: %d cuadros en %.1f s", cu, u); }
    if (!dada) lista(); SelectObject(d, ant); if (hb) DeleteObject(hb); DeleteDC(d); ReleaseDC(0, s); DestroyWindow(w);
  }
};
