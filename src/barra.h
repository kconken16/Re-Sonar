// Add-ons en la barra de arriba de la ventana: una tira transparente pegada al titulo. Un clic los enciende o los apaga
#pragma once
#include "pildora.h"
#include <dwmapi.h>
struct Barra {
  HWND w = nullptr, duena = nullptr; bool bat = false, menu = false; int sobre = -1, dpi = 96, an = 0, al = 0; std::vector<Bateria::Item> l; std::function<void(int)> orden;   // 0 bateria, 1 menu, 2 ir a Add-ons
  int zona(int x) const { return x < 0 || x >= an ? -1 : x < MulDiv(ancho0(), dpi, 96) ? 0 : 1; } int ancho0() const { return l.empty() ? 34 : 12 + 46 * (int)std::min<size_t>(l.size(), 3); }
  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    Barra* p = (Barra*)GetWindowLongPtrW(h, GWLP_USERDATA); if (!p) return DefWindowProcW(h, m, a, b);
    switch (m) { case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_LBUTTONUP: { int z = p->zona(GET_X_LPARAM(b)); if (z >= 0) p->orden(z); return 0; } case WM_RBUTTONUP: p->orden(2); return 0;
      case WM_MOUSEMOVE: { int z = p->zona(GET_X_LPARAM(b)); if (z != p->sobre) { p->sobre = z; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); p->pintar(); } return 0; } case WM_MOUSELEAVE: p->sobre = -1; p->pintar(); return 0; } return DefWindowProcW(h, m, a, b); }
  void crear(HINSTANCE hi, HWND d) { if (w) return; duena = d; WNDCLASSW c{}; c.hInstance = hi; c.lpfnWndProc = proc; c.lpszClassName = L"ReSonarB"; c.hCursor = LoadCursor(0, IDC_HAND); RegisterClassW(&c); w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"ReSonarB", L"Re-Sonar", WS_POPUP, 0, 0, 10, 10, d, 0, hi, 0); SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)this); }
  void cerrar() { if (w) { HWND h = w; w = nullptr; SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } }
  void sitio(bool ver) {
    if (!w) return; if (!ver || !IsWindowVisible(duena) || IsIconic(duena)) { if (IsWindowVisible(w)) ShowWindow(w, SW_HIDE); return; }
    RECT r; if (FAILED(DwmGetWindowAttribute(duena, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r))) GetWindowRect(duena, &r); int d = GetDpiForWindow(duena), h = GetSystemMetricsForDpi(SM_CYCAPTION, d) + GetSystemMetricsForDpi(SM_CYSIZEFRAME, d) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, d);
    if (d != dpi || h != al || !an) { dpi = d; al = h; pintar(); } static int td = 0, tw = 0; if (td != d) { td = d; NONCLIENTMETRICSW n{}; n.cbSize = sizeof n; SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof n, &n, 0, d); HDC g = GetDC(0); HFONT f = CreateFontIndirectW(&n.lfCaptionFont); HGDIOBJ o = SelectObject(g, f); SIZE t{}; GetTextExtentPoint32W(g, L"Re-Sonar", 8, &t); SelectObject(g, o); DeleteObject(f); ReleaseDC(0, g); tw = t.cx; }
    int x = r.left + MulDiv(50, d, 96) + tw; if (x + an > r.right - MulDiv(150, d, 96)) { ShowWindow(w, SW_HIDE); return; } SetWindowPos(w, 0, x, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW); }
  void pintar() {
    if (!w || !al) return; using namespace Gdiplus; float e = dpi / 96.f; int w0 = ancho0(), W = w0 + 34; an = (int)ceilf(W * e); int H = al; BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), an, -H, 1, 32, BI_RGB}; void* bits = nullptr; HDC s = GetDC(0), d = CreateCompatibleDC(s); HBITMAP hb = CreateDIBSection(s, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ ant = SelectObject(d, hb);
    if (bits) { Bitmap bm(an, H, an * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&bm); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.Clear(Color(1, 0, 0, 0)); g.ScaleTransform(e, e); float h = H / e, cy = h / 2; auto fondo = [&](float x, float a, bool on, bool so) { if (!on && !so) return; GraphicsPath p; Pildora::redondo(p, x + 1, cy - 11, a - 2, 22, 7); SolidBrush b(on ? Color(so ? 70 : 44, 46, 224, 127) : Color(32, 255, 255, 255)); g.FillPath(&b, &p); };
      fondo(0, (float)w0, bat, sobre == 0); fondo((float)w0, 34, menu, sobre == 1); auto pluma = [&](bool on) { return on ? Color(255, 46, 224, 127) : Color(255, 175, 175, 182); };
      if (l.empty()) { Pen t(pluma(bat), 1.5f); GraphicsPath p; Pildora::redondo(p, 9, cy - 4.5f, 14, 9, 2.2f); g.DrawPath(&t, &p); g.DrawLine(&t, 25.f, cy - 1.5f, 25.f, cy + 1.5f); SolidBrush b(pluma(bat)); g.FillRectangle(&b, 11.f, cy - 2.5f, 6.f, 5.f); }
      for (size_t i = 0; i < l.size() && i < 3; i++) { float x = 8 + 46.f * i; Pen t(Color(255, 225, 225, 230), 1.4f); t.SetStartCap(LineCapRound); t.SetEndCap(LineCapRound); t.SetLineJoin(LineJoinRound); auto st = g.Save(); g.TranslateTransform(x + 7, cy); g.ScaleTransform(.8f, .8f); Pildora::dibuja(g, t, l[i].t, 0, 0); g.Restore(st); auto& b = l[i]; Color co = b.c || b.p > 30 ? Color(255, 46, 224, 127) : b.p > 15 ? Color(255, 255, 160, 47) : Color(255, 255, 69, 87); Pildora::letrero(g, std::to_wstring(b.p), x + 18, cy, 12, co); }
      { Pen t(pluma(menu), 1.8f); t.SetStartCap(LineCapRound); t.SetEndCap(LineCapRound); float x = w0 + 17.f; for (int k = -1; k < 2; k++) { g.DrawLine(&t, x + k * 5, cy - 6, x + k * 5, cy + 6); float y = cy + (k == 0 ? 2.5f : -2.f); g.DrawLine(&t, x + k * 5 - 1.6f, y, x + k * 5 + 1.6f, y); } } g.Flush(FlushIntentionSync); }
    SIZE z{an, H}; POINT o{0, 0}; BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; UpdateLayeredWindow(w, s, nullptr, &z, d, &o, 0, &bf, ULW_ALPHA); SelectObject(d, ant); DeleteObject(hb); DeleteDC(d); ReleaseDC(0, s); }
};
