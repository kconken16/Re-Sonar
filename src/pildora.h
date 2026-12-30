// Bateria flotante: pastilla transparente que se arrastra y se queda encima de todo
#pragma once
#include "bateria.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <functional>
// Mueve una ventana pegada al mouse hasta que se suelta. DwmFlush espera al siguiente cuadro: a 270 Hz son 270 pasos por segundo.
// Los temporizadores (medidores, dispositivos) esperan: compartian hilo con el arrastre y le robaban cuadros
static bool deslizar(HWND h) {
  POINT o, c; RECT r; if (!GetCursorPos(&o) || !GetWindowRect(h, &r)) return false; int b = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON; POINT u = o; bool movio = false; ULONGLONG t0 = GetTickCount64(); HMONITOR mo = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
  while ((GetAsyncKeyState(b) & 0x8000) && IsWindow(h) && GetTickCount64() - t0 < 60000) {
    MSG m; for (int i = 0; i < 12 && PeekMessageW(&m, 0, 0, 0, PM_REMOVE); i++) { if (m.message == WM_QUIT) { PostQuitMessage((int)m.wParam); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); return movio; } if (m.message == WM_TIMER || (m.hwnd == h && m.message >= WM_MOUSEFIRST && m.message <= WM_MOUSELAST)) continue; TranslateMessage(&m); DispatchMessageW(&m); }
    if (GetCursorPos(&c) && (c.x != u.x || c.y != u.y)) { u = c; movio = true; SetWindowPos(h, 0, r.left + c.x - o.x, r.top + c.y - o.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER); HMONITOR x = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST); if (x != mo) { mo = x; RECT q; GetWindowRect(h, &q); /* otra pantalla: puede cambiar de tamano, se vuelve a agarrar donde quedo */ o = c; r = q; } }
    if (FAILED(DwmFlush())) Sleep(3); }
  if (GetCursorPos(&c) && (c.x != u.x || c.y != u.y) && abs(c.x - u.x) < 200 && abs(c.y - u.y) < 200) { movio = true; SetWindowPos(h, 0, r.left + c.x - o.x, r.top + c.y - o.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER); }
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); return movio; }
struct Pildora {
  HWND w = nullptr; std::vector<Bateria::Item> l; float fondo = .75f, tam = 1; int dpi = 96; bool vert = false, fija = false, vidrio = false, encima = false;
  std::function<void(int)> orden;   // 1 abrir, 2 cerrar, 3 se movio
  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    Pildora* p = (Pildora*)GetWindowLongPtrW(h, GWLP_USERDATA); if (!p) return DefWindowProcW(h, m, a, b);
    switch (m) {
      case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_LBUTTONDBLCLK: p->orden(1); return 0;
      case WM_LBUTTONDOWN: if (!p->fija && deslizar(h)) p->orden(3); return 0;
      case WM_MOUSEMOVE:
        if (!p->encima) { p->encima = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); p->pintar(); } return 0; case WM_MOUSELEAVE: p->encima = false; p->pintar(); return 0;
      case WM_RBUTTONUP: { POINT q; GetCursorPos(&q); HMENU x = CreatePopupMenu(); AppendMenuW(x, 0, 1, tx(L"Abrir Re-Sonar", L"Open Re-Sonar")); AppendMenuW(x, 0, 2, tx(L"Cerrar bater\u00eda flotante", L"Close floating battery")); SetForegroundWindow(h); int c = TrackPopupMenu(x, TPM_RETURNCMD | TPM_RIGHTBUTTON, q.x, q.y, 0, h, 0); DestroyMenu(x); if (c) p->orden(c); return 0; }
      case WM_DPICHANGED: { p->dpi = LOWORD(a); RECT* r = (RECT*)b; SetWindowPos(h, 0, r->left, r->top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); p->pintar(); return 0; }
    } return DefWindowProcW(h, m, a, b);
  }
  void mostrar(HINSTANCE hi, int x, int y, bool hay) {
    if (w) return; static bool una = false; if (!una) { una = true; WNDCLASSW c{}; c.style = CS_DBLCLKS; c.hInstance = hi; c.lpfnWndProc = proc; c.lpszClassName = L"ReSonarP"; c.hCursor = LoadCursor(0, IDC_SIZEALL); RegisterClassW(&c); }
    POINT p{x, y}; if (!hay || !MonitorFromPoint(p, MONITOR_DEFAULTTONULL)) { RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); p = {a.right - MulDiv(300, GetDpiForSystem(), 96), a.top + 24}; }
    w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ReSonarP", L"Re-Sonar", WS_POPUP, p.x, p.y, 10, 10, 0, 0, hi, 0); SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)this); dpi = GetDpiForWindow(w); pintar(); ShowWindow(w, SW_SHOWNOACTIVATE);
  }
  void cerrar() { if (w) { HWND h = w; w = nullptr; SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); encima = false; } }
  void arriba() { if (w) SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
  static void redondo(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) { p.AddArc(x, y, r * 2, r * 2, 180, 90); p.AddArc(x + w - r * 2, y, r * 2, r * 2, 270, 90); p.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0, 90); p.AddArc(x, y + h - r * 2, r * 2, r * 2, 90, 90); p.CloseFigure(); }
  // Dibujos de cada aparato, centrados en cx, cy
  static void dibuja(Gdiplus::Graphics& g, Gdiplus::Pen& t, const string& k, float cx, float cy) { using namespace Gdiplus;
    if (k == "dia") { g.DrawArc(&t, RectF(cx - 7.4f, cy - 7.4f, 14.8f, 14.8f), 180, 180); g.DrawLine(&t, cx - 7.4f, cy, cx - 7.4f, cy + 2); g.DrawLine(&t, cx + 7.4f, cy, cx + 7.4f, cy + 2); for (int z : {-1, 1}) { GraphicsPath q; redondo(q, z < 0 ? cx - 7.4f : cx + 3.4f, cy + 1.5f, 4, 6, 1.4f); g.DrawPath(&t, &q); } }
    else if (k == "mou") { GraphicsPath q; redondo(q, cx - 5, cy - 7.6f, 10, 15.2f, 4.9f); g.DrawPath(&t, &q); g.DrawLine(&t, cx, cy - 4, cx, cy - 1); }
    else if (k == "tec") { GraphicsPath q; redondo(q, cx - 9, cy - 5.5f, 18, 11, 2.4f); g.DrawPath(&t, &q); for (int i = -2; i < 3; i++) g.DrawLine(&t, cx + i * 3 - .1f, cy - 1.8f, cx + i * 3 + .1f, cy - 1.8f); g.DrawLine(&t, cx - 3.5f, cy + 2, cx + 3.5f, cy + 2); }
    else if (k == "man") { GraphicsPath q; redondo(q, cx - 9, cy - 5, 18, 10.5f, 5); g.DrawPath(&t, &q); g.DrawLine(&t, cx - 6, cy, cx - 2.5f, cy); g.DrawLine(&t, cx - 4.2f, cy - 1.8f, cx - 4.2f, cy + 1.8f); g.DrawLine(&t, cx + 4.6f, cy - .1f, cx + 4.6f, cy + .1f); }
    else if (k == "bud") for (int z : {-1, 1}) { g.DrawEllipse(&t, cx + z * 4.6f - 3.2f, cy - 6.6f, 6.4f, 6.4f); g.DrawLine(&t, cx + z * 4.6f, cy + .4f, cx + z * 4.6f, cy + 6.4f); }
    else { PointF q[6] = {{cx - 4.5f, cy - 4}, {cx + 4.5f, cy + 4}, {cx, cy + 8}, {cx, cy - 8}, {cx + 4.5f, cy - 4}, {cx - 4.5f, cy + 4}}; g.DrawLines(&t, q, 6); } }
  static float letrero(Gdiplus::Graphics& g, const wstring& s, float x, float cy, float px, Gdiplus::Color c) { using namespace Gdiplus; auto& lf = Dac::letras(); FontFamily fam; int k = 0; bool propia = lf.GetFamilyCount() && lf.GetFamilies(1, &fam, &k) == Ok && k; FontFamily seg(L"Segoe UI"); GraphicsPath q(FillModeWinding); q.AddString(s.c_str(), -1, propia ? &fam : &seg, propia ? FontStyleRegular : FontStyleBold, px, PointF(0, 0), StringFormat::GenericTypographic()); RectF r; q.GetBounds(&r); Matrix m; m.Translate(x - r.X, cy - r.Y - r.Height / 2); q.Transform(&m); SolidBrush b(c); g.FillPath(&b, &q); return r.Width; }
  void pintar() {
    if (!w) return; using namespace Gdiplus; const float M = 14, PASO = 112; int n = std::max(1, (int)l.size()); bool ve = vert && n > 1; const float H = ve ? 8 + 52.f * n : 64; float W = l.empty() ? 170 : ve ? 8 + PASO : 8 + PASO * n, e = dpi / 96.f * tam; int pw = (int)ceilf((W + M * 2) * e), ph = (int)ceilf((H + M * 2) * e);
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), pw, -ph, 1, 32, BI_RGB}; void* bits = nullptr; HDC s = GetDC(0), d = CreateCompatibleDC(s); HBITMAP hb = CreateDIBSection(s, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ ant = SelectObject(d, hb);
    if (bits) {
      Bitmap bm(pw, ph, pw * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&bm); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.Clear(Color(0, 0, 0, 0)); g.ScaleTransform(e, e); float f = vidrio ? fondo * .8f : encima ? std::max(fondo, .92f) : fondo;
      for (int i = 7; i > 0; i--) { GraphicsPath p; redondo(p, M - i * 1.6f, M - i * 1.6f + 3, W + i * 3.2f, H + i * 3.2f, 32 + i * 1.6f - .1f); SolidBrush b(Color((BYTE)(11 * f), 0, 0, 0)); g.FillPath(&b, &p); }
      GraphicsPath p; redondo(p, M, M, W, H, 31.9f); BYTE a = (BYTE)std::max(3.f, 246 * f); g.SetCompositingMode(CompositingModeSourceCopy); { LinearGradientBrush b(PointF(0, M - 1), PointF(0, M + H + 1), Color(a, 32, 32, 35), Color(a, 10, 10, 12)); g.FillPath(&b, &p); } g.SetCompositingMode(CompositingModeSourceOver); if (vidrio) { /* luz arriba, canto brillante y un reflejo abajo */ LinearGradientBrush b(PointF(0, M - 1), PointF(0, M + H + 1), Color(86, 255, 255, 255), Color(14, 255, 255, 255)); Color cs[4] = {Color(92, 255, 255, 255), Color(30, 255, 255, 255), Color(8, 255, 255, 255), Color(34, 255, 255, 255)}; REAL ps[4] = {0, .42f, .7f, 1}; b.SetInterpolationColors(cs, ps, 4); g.FillPath(&b, &p); LinearGradientBrush bo(PointF(0, M - 1), PointF(0, M + H + 1), Color(210, 255, 255, 255), Color(60, 255, 255, 255)); Pen q(&bo, 1.4f); g.DrawPath(&q, &p); } else { Pen q(Color((BYTE)(14 + 24 * f), 255, 255, 255), 1); g.DrawPath(&q, &p); }
      auto& lf = Dac::letras(); FontFamily fam; int k = 0; bool propia = lf.GetFamilyCount() && lf.GetFamilies(1, &fam, &k) == Ok && k; FontFamily seg(L"Segoe UI"); auto texto = [&](const wstring& t, float x, float cy, float px, BYTE al) { GraphicsPath q(FillModeWinding); q.AddString(t.c_str(), -1, propia ? &fam : &seg, propia ? FontStyleRegular : FontStyleBold, px, PointF(0, 0), StringFormat::GenericTypographic()); RectF r; q.GetBounds(&r); Matrix m; m.Translate(x - r.X, cy - r.Y - r.Height / 2); q.Transform(&m); Pen so(Color((BYTE)(90 * (1 - f)), 0, 0, 0), 3); so.SetLineJoin(LineJoinRound); if (f < .9f) g.DrawPath(&so, &q); SolidBrush b(Color(al, 255, 255, 255)); g.FillPath(&b, &q); return r.Width; };
      if (l.empty()) texto(tx(L"Sin aparatos", L"No devices"), M + 30, M + H / 2, 17, 220);
      for (size_t i = 0; i < l.size(); i++) {
        auto& b = l[i]; float x = M + 10 + (ve ? 0 : PASO * i), y = M + (ve ? 9 + 52.f * i : 11), cx = x + 21, cy = y + 21; Color co = b.c || b.p > 30 ? Color(46, 224, 127) : b.p > 15 ? Color(255, 160, 47) : Color(255, 69, 87); RectF o(x + 2, y + 2, 38, 38); { Pen q(Color((BYTE)(26 + 50 * (1 - f)), f < .4f ? 0 : 255, f < .4f ? 0 : 255, f < .4f ? 0 : 255), 4); g.DrawEllipse(&q, o); }
        for (int j = 3; j >= 0; j--) { Pen q(Color(j ? 20 : 255, co.GetR(), co.GetG(), co.GetB()), 4.f + j * 2.4f); q.SetStartCap(LineCapRound); q.SetEndCap(LineCapRound); if (b.p >= 100) g.DrawEllipse(&q, o); else if (b.p > 0) g.DrawArc(&q, o, -90, b.p * 3.6f); }
        Pen t(Color(255, 255, 255), 1.7f); t.SetStartCap(LineCapRound); t.SetEndCap(LineCapRound); t.SetLineJoin(LineJoinRound);
        dibuja(g, t, b.t, cx, cy);
        float an = texto(std::to_wstring(b.p), x + 51, cy, 22, 255); texto(L"%", x + 53 + an, cy + 3, 12, 170);
        if (b.c) { PointF z[6] = {{cx + 17.5f, cy + 7}, {cx + 11, cy + 15.5f}, {cx + 15, cy + 15.5f}, {cx + 13, cy + 22}, {cx + 20, cy + 13}, {cx + 16, cy + 13}}; Pen so(Color(255, 14, 14, 16), 3); so.SetLineJoin(LineJoinRound); g.DrawPolygon(&so, z, 6); SolidBrush q(Color(255, 214, 72)); g.FillPolygon(&q, z, 6); }
      } g.Flush(FlushIntentionSync);
    }
    SIZE z{pw, ph}; POINT o{0, 0}; BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; UpdateLayeredWindow(w, s, nullptr, &z, d, &o, 0, &bf, ULW_ALPHA); SelectObject(d, ant); DeleteObject(hb); DeleteDC(d); ReleaseDC(0, s);
  }
};
