// Lo minimo de WebView2, en el orden exacto de sus tablas
#pragma once
#include <windows.h>
#include <functional>
#define P_(n) virtual HRESULT __stdcall n() = 0;
struct WvSettings; struct WvCore; struct WvController; struct WvEnv;
struct WvSettings : IUnknown {
  P_(a1) virtual HRESULT __stdcall putScript(BOOL) = 0; P_(a2) virtual HRESULT __stdcall putMsg(BOOL) = 0; P_(a3) virtual HRESULT __stdcall putDialogs(BOOL) = 0; P_(a4) virtual HRESULT __stdcall putStatus(BOOL) = 0;
  P_(a5) virtual HRESULT __stdcall putDevTools(BOOL) = 0; P_(a6) virtual HRESULT __stdcall putMenus(BOOL) = 0; P_(a7) virtual HRESULT __stdcall putHost(BOOL) = 0; P_(a8) virtual HRESULT __stdcall putZoom(BOOL) = 0;
};
struct WvMsgArgs : IUnknown { P_(a1) virtual HRESULT __stdcall getJson(LPWSTR*) = 0; virtual HRESULT __stdcall getString(LPWSTR*) = 0; };
struct WvCore : IUnknown {
  virtual HRESULT __stdcall getSettings(WvSettings**) = 0; P_(b1) virtual HRESULT __stdcall Navigate(LPCWSTR) = 0; virtual HRESULT __stdcall NavigateToString(LPCWSTR) = 0;
  P_(c1) P_(c2) P_(c3) P_(c4) P_(c5) P_(c6) P_(c7) P_(c8) P_(c9) P_(c10) P_(c11) P_(c12) P_(c13) P_(c14) P_(c15) P_(c16) P_(c17) P_(c18) P_(c19) P_(c20) P_(c21) P_(c22)
  virtual HRESULT __stdcall ExecuteScript(LPCWSTR, IUnknown*) = 0; P_(d1) P_(d2) virtual HRESULT __stdcall PostJson(LPCWSTR) = 0; virtual HRESULT __stdcall PostString(LPCWSTR) = 0;
  virtual HRESULT __stdcall addMessage(IUnknown*, INT64*) = 0;
};
struct WvController : IUnknown {
  P_(a1) virtual HRESULT __stdcall putVisible(BOOL) = 0; P_(a2) virtual HRESULT __stdcall putBounds(RECT) = 0; P_(a3) P_(a4) P_(a5) P_(a6) P_(a7) virtual HRESULT __stdcall MoveFocus(int) = 0;
  P_(b1) P_(b2) P_(b3) P_(b4) P_(b5) P_(b6) P_(b7) P_(b8) P_(b9) P_(b10) virtual HRESULT __stdcall NotifyMoved() = 0; virtual HRESULT __stdcall Close() = 0; virtual HRESULT __stdcall getCore(WvCore**) = 0;
};
struct WvController2 : WvController { P_(e1) virtual HRESULT __stdcall putBack(DWORD) = 0; };   // COREWEBVIEW2_COLOR: A,R,G,B en bytes
struct WvEnv : IUnknown { virtual HRESULT __stdcall CreateController(HWND, IUnknown*) = 0; };
static const GUID IID_WvController2 = {0xc979903e, 0xd4ca, 0x4228, {0x92, 0xeb, 0x47, 0xee, 0x3f, 0xa9, 0x6e, 0xab}};
// Un solo tipo de respuesta: Invoke(a, b)
template <class A, class B> struct WvCall : IUnknown {
  LONG n = 1; std::function<void(A, B)> f; ~WvCall() {} WvCall(std::function<void(A, B)> g) : f(std::move(g)) {}
  HRESULT __stdcall QueryInterface(REFIID, void** o) override { *o = this; AddRef(); return S_OK; }
  ULONG __stdcall AddRef() override { return InterlockedIncrement(&n); }
  ULONG __stdcall Release() override { LONG k = InterlockedDecrement(&n); if (!k) delete this; return k; }
  virtual HRESULT __stdcall Invoke(A a, B b) { f(a, b); return S_OK; }
};
#undef P_
