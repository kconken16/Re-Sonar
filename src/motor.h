// Motor de audio: sesiones por app, dispositivos, rutas y niveles. Sin driver ni permisos de administrador.
#pragma once
#include <initguid.h>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>
#include <roapi.h>
#include <winstring.h>
#include <inspectable.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <memory>
#include <cmath>
#include <algorithm>
#include <nlohmann/json.hpp>
using json = nlohmann::json; using std::string; using std::wstring;

#ifndef __IAudioMeterInformation_INTERFACE_DEFINED__
MIDL_INTERFACE("C02216F6-8C67-4B5B-9D00-D008E73E0064") IAudioMeterInformation : public IUnknown { virtual HRESULT __stdcall GetPeakValue(float*) = 0; virtual HRESULT __stdcall GetMeteringChannelCount(UINT*) = 0; virtual HRESULT __stdcall GetChannelsPeakValues(UINT32, float*) = 0; virtual HRESULT __stdcall QueryHardwareSupport(DWORD*) = 0; };
__CRT_UUID_DECL(IAudioMeterInformation, 0xC02216F6, 0x8C67, 0x4B5B, 0x9D, 0x00, 0xD0, 0x08, 0xE7, 0x3E, 0x00, 0x64)
#endif
static bool Ing = false;   // el programa esta en ingles
static const wchar_t* tx(const wchar_t* es, const wchar_t* en) { return Ing ? en : es; }
template <class T> struct Com { T* p = nullptr; Com() {} Com(const Com& o) : p(o.p) { if (p) p->AddRef(); } Com(Com&& o) : p(o.p) { o.p = nullptr; } ~Com() { if (p) p->Release(); }
  Com& operator=(Com o) { std::swap(p, o.p); return *this; } T* operator->() const { return p; } T** operator&() { if (p) { p->Release(); p = nullptr; } return &p; } explicit operator bool() const { return p; } };
static string u8(const wstring& w) { if (w.empty()) return ""; int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), 0, 0, 0, 0); string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, 0, 0); return s; }
static wstring u16(const string& s) { if (s.empty()) return L""; int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0); wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w; }

static wstring Dir;   // %APPDATA%\Re-Sonar
static void logf(const char* f, ...) {
  char b[900]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); SYSTEMTIME t; GetLocalTime(&t);
  wstring p = Dir + L"\\registro.log"; WIN32_FILE_ATTRIBUTE_DATA d; if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) && d.nFileSizeLow > 400000) MoveFileExW(p.c_str(), (p + L".1").c_str(), MOVEFILE_REPLACE_EXISTING);
  if (FILE* h = _wfopen(p.c_str(), L"ab")) { fprintf(h, "%02d/%02d %02d:%02d:%02d  %s\r\n", t.wDay, t.wMonth, t.wHour, t.wMinute, t.wSecond, b); fclose(h); }
}
// Hasta la 0.8.1 el programa se llamaba Bulla: se traen sus ajustes una sola vez y los originales quedan donde estaban
static void copiarDatos(const wstring& de, const wstring& a) {
  WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((de + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return; CreateDirectoryW(a.c_str(), 0);
  do { wstring n = f.cFileName; if (n == L"." || n == L".." || n.rfind(L"web", 0) == 0 || n == L"registro.log" || n == L"WebView2Loader.dll") continue; if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) copiarDatos(de + L"\\" + n, a + L"\\" + n); else CopyFileW((de + L"\\" + n).c_str(), (a + L"\\" + n).c_str(), TRUE); } while (FindNextFileW(h, &f)); FindClose(h);
}
static bool mudar(const wstring& appdata) {
  auto hay = [](const wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }; wstring v = appdata + L"\\Bulla", n = appdata + L"\\Re-Sonar"; if (hay(n + L"\\config.json") || !hay(v + L"\\config.json")) return false;
  copiarDatos(v, n); HKEY a, b; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Bulla", 0, KEY_READ, &a)) { if (!RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", 0, 0, 0, KEY_ALL_ACCESS, 0, &b, 0)) { RegCopyTreeW(a, 0, b); RegCloseKey(b); } RegCloseKey(a); }
  bool ok = hay(n + L"\\config.json"); logf("ajustes traidos de Bulla: %d", ok); return ok;
}
static string b64(const BYTE* d, size_t n) { static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; string o; for (size_t i = 0; i < n; i += 3) { UINT v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0); o += T[v >> 18]; o += T[v >> 12 & 63]; o += i + 1 < n ? T[v >> 6 & 63] : '='; o += i + 2 < n ? T[v & 63] : '='; } return o; }

// Ruta de audio por app: la misma interfaz interna que usa la pagina "Mezclador de volumen" de Windows
struct PolicyConfig : IInspectable {
#define N_(n) virtual HRESULT __stdcall n() = 0;
  N_(a1) N_(a2) N_(a3) N_(a4) N_(a5) N_(a6) N_(a7) N_(a8) N_(a9) N_(a10) N_(a11) N_(a12) N_(a13) N_(a14) N_(a15) N_(a16) N_(a17) N_(a18) N_(a19)
  virtual HRESULT __stdcall Set(UINT pid, EDataFlow, ERole, HSTRING dev) = 0; virtual HRESULT __stdcall Get(UINT pid, EDataFlow, ERole, HSTRING* dev) = 0; virtual HRESULT __stdcall ClearAll() = 0;
};
struct SpatialStatics : IInspectable { virtual HRESULT __stdcall ForDevice(HSTRING, IUnknown**) = 0; };
struct SpatialConf : IInspectable { N_(a1) virtual HRESULT __stdcall Supported(boolean*) = 0; virtual HRESULT __stdcall FormatOk(HSTRING, boolean*) = 0; virtual HRESULT __stdcall Active(HSTRING*) = 0; virtual HRESULT __stdcall Default(HSTRING*) = 0; virtual HRESULT __stdcall SetDefault(HSTRING, IUnknown**) = 0; };
struct SpatialTypes : IInspectable { virtual HRESULT __stdcall Sonic(HSTRING*) = 0; virtual HRESULT __stdcall Atmos(HSTRING*) = 0; };
#undef N_
static const GUID IID_Policy21 = {0xab3d4648, 0xe242, 0x459f, {0xb0, 0x2f, 0x54, 0x1c, 0x70, 0x30, 0x63, 0x24}}, IID_Policy10 = {0x2a59116d, 0x6c4f, 0x45e0, {0xa7, 0x4f, 0x70, 0x7e, 0x3f, 0xef, 0x92, 0x58}},
  IID_SpStatics = {0x3ec37f7b, 0x936d, 0x4e04, {0x97, 0x28, 0x28, 0x27, 0xd9, 0xf7, 0x58, 0xc4}}, IID_SpConf = {0xee830034, 0x61cf, 0x5749, {0x9d, 0xa4, 0x10, 0xf0, 0xfe, 0x02, 0x81, 0x99}}, IID_SpTypes = {0xb3de8a47, 0x83ee, 0x4266, {0xa9, 0x45, 0xbe, 0xdf, 0x50, 0x7a, 0xfe, 0xed}};
struct HStr { HSTRING h = nullptr; HStr() {} HStr(const wstring& s) { WindowsCreateString(s.c_str(), (UINT)s.size(), &h); } ~HStr() { WindowsDeleteString(h); } wstring str() const { UINT n; auto p = WindowsGetStringRawBuffer(h, &n); return wstring(p, n); } };
template <class T> static Com<T> factory(const wchar_t* cls, const GUID& iid) { Com<T> r; HStr c(cls); RoGetActivationFactory(c.h, iid, (void**)&r); return r; }

struct Dev { wstring id, name; bool in, def; wstring desc, cable; bool vb = false, virt = false, dac = false; float g = 1, gm = 1, puesto = -1;   // g: volumen propio del DAC; gm: lo que General le baja a los otros aparatos; vb: cable nuestro; virt: no es un aparato real
  Com<IMMDevice> d; Com<IAudioEndpointVolume> vol; Com<IAudioMeterInformation> meter; Com<IAudioClient> keep; };
struct Ses { wstring key, dev; string exe; bool in; bool act = false; DWORD pid; Com<IAudioSessionControl2> c; Com<ISimpleAudioVolume> v; Com<IAudioMeterInformation> m; float set = -1; int mset = -1; bool seen; float base = -1, mio = -1; };
struct Chan { string id, n; float v = -1; bool mute = false; string dev; float ceder = 0; bool parejo = false; float env = 0, lev = 1, duck = 1, pk = 0; };

#ifdef PRUEBA
static std::map<string, float> PK;
#endif
struct Motor {
  Com<IMMDeviceEnumerator> en; Com<PolicyConfig> pol; std::map<wstring, Dev> devs; std::map<wstring, Ses> ses; std::map<string, json> info; std::vector<Chan> ch; std::map<string, string> ap, mp;
  std::map<string, wstring> cab; std::map<string, wstring> micv; std::set<string> usaMic; bool micSolo = true; string mic1;   // canal -> cable; micrófono físico -> cable de microfono
  string salida; ULONGLONG t0 = 0; int veces = 0;   // salida general elegida en el programa
  // GameDAC Gen 2 y Arctis Nova Pro dicen que tienen volumen propio pero no obedecen al de Windows: Re-Sonar lo aplica al sonido
  static bool esDac(const wstring& n, wstring ruta) { if (n.find(L"Arctis Nova Pro") != wstring::npos || n.find(L"GameDAC") != wstring::npos) return true; for (auto& c : ruta) c = towlower(c); if (ruta.find(L"vid_1038") == wstring::npos) return false; for (auto p : {L"pid_12cb", L"pid_12cd", L"pid_12fa", L"pid_12e0", L"pid_12e5", L"pid_225d"}) if (ruta.find(p) != wstring::npos) return true; return false; }
  static float curva(float v, bool mudo) { return mudo ? 0.f : v * v; }
  bool manda = true; std::map<string, float> bases; bool basesLeidas = false; string der = "discord";
  float mando(const wstring& id) const { auto i = devs.find(id); return i == devs.end() ? 1.f : i->second.g; }
  float deTodos(const wstring& id) const { auto i = devs.find(id); return i == devs.end() ? 1.f : i->second.gm; }
  // Un cambio diminuto se ignora, pero el silencio total no: si no, con el volumen muy bajo quedaba un hilo de sonido
  static bool cambia(float t, float cur, float paso) { return fabsf(t - cur) > paso || (t < .0001f && cur > .0001f); }
  // Hay aparatos que aceptan la orden de volumen y se quedan como estaban. A esos se les guarda aqui lo que pediste, y lo aplica Re-Sonar
  std::map<wstring, float> pedido; bool pedidoLeido = false;
  void leePedido() { if (pedidoLeido) return; pedidoLeido = true; string s; if (FILE* f = _wfopen((Dir + L"\\volumen.json").c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f))) s.append(b, k); fclose(f); } json j = json::parse(s, nullptr, false); if (j.is_object()) for (auto& i : j.items()) if (i.value().is_number()) pedido[u16(i.key())] = std::clamp(i.value().get<float>(), 0.f, 1.f); }
  void guardaPedido() { json j = json::object(); for (auto& p : pedido) j[u8(p.first)] = p.second; if (FILE* f = _wfopen((Dir + L"\\volumen.json").c_str(), L"wb")) { string s = j.dump(); fwrite(s.data(), 1, s.size(), f); fclose(f); } }
  bool propio(const Dev& d) { leePedido(); return d.dac || pedido.count(d.id); }
  float volDe(const Dev& d, BOOL* m = nullptr) { leePedido(); float v = 1; if (d.vol) { d.vol->GetMasterVolumeLevelScalar(&v); if (m) d.vol->GetMute(m); } auto i = pedido.find(d.id); return i == pedido.end() ? v : i->second; }
  float maestro() { for (auto& p : devs) { auto& d = p.second; if (d.in || !d.def || d.virt || !d.vol) continue; BOOL m = FALSE; float v = volDe(d, &m); return curva(v, m); } return 1.f; }
  void guardaBases() { json j = json::object(); for (auto& b : bases) j[b.first] = b.second; wstring p = Dir + L"\\general.json"; if (bases.empty()) { DeleteFileW(p.c_str()); return; } if (FILE* f = _wfopen(p.c_str(), L"wb")) { string s = j.dump(-1, ' ', false, json::error_handler_t::replace); fwrite(s.data(), 1, s.size(), f); fclose(f); } }
  void leeBases() { basesLeidas = true; string s; if (FILE* f = _wfopen((Dir + L"\\general.json").c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f))) s.append(b, k); fclose(f); } json j = json::parse(s, nullptr, false); if (j.is_object()) for (auto& i : j.items()) if (i.value().is_number()) bases[i.key()] = std::clamp(i.value().get<float>(), 0.f, 1.f); }
  // cur: volumen de ahora. mio: el ultimo que puso Re-Sonar. base: el que tenia la app
  static float baseDe(float base, float mio, float cur, float g) { return fabsf(cur - mio) < .012f ? base : g > .02f ? std::min(1.f, cur / g) : base; }
  void general(bool soltar = false) {   // apps sin canal, y lo que Re-Sonar mismo toca (canales, sonidos, pruebas)
    if (!basesLeidas) leeBases(); bool cambio = false;
    float todo = soltar ? 1.f : maestro();   // General manda sobre todos los canales, tambien los que salen por otro aparato
    for (auto& p : devs) { auto& d = p.second; if (d.in || d.virt) continue; if (propio(d)) { BOOL m = FALSE; float v = volDe(d, &m); d.g = soltar || !manda ? 1.f : curva(v, m); } else d.g = 1; d.gm = d.def ? 1.f : todo; float mia = d.g * d.gm; if (!propio(d) && fabsf(mia - d.puesto) < .0005f) continue; d.puesto = mia; Com<IAudioSessionManager> a; Com<ISimpleAudioVolume> s; if (d.d && SUCCEEDED(d.d->Activate(__uuidof(IAudioSessionManager), CLSCTX_ALL, nullptr, (void**)&a)) && SUCCEEDED(a->GetSimpleAudioVolume(nullptr, FALSE, &s))) { float q = 1; s->GetMasterVolume(&q); if (cambia(mia, q, .001f)) s->SetMasterVolume(mia, nullptr); } }
    for (auto& p : ses) { auto& s = p.second; if (s.in || !s.v) continue; Chan* c = chanOf(s.exe); if (c && c->v >= 0 && !soltar) { s.base = -1; if (bases.erase(s.exe)) cambio = true; continue; } float g = mando(s.dev); auto b = bases.find(s.exe); if (g > .999f && s.base < 0 && b == bases.end()) continue; if (c && c->v >= 0) continue; float cur = 1; s.v->GetMasterVolume(&cur);
      if (s.base < 0) s.base = b != bases.end() ? b->second : cur; else s.base = baseDe(s.base, s.mio, cur, g); float t = std::clamp(s.base * g, 0.f, 1.f); if (cambia(t, cur, .003f)) s.v->SetMasterVolume(t, nullptr); s.mio = t;
      if (g > .999f) { s.base = -1; if (bases.erase(s.exe)) cambio = true; } else if (b == bases.end() || fabsf(b->second - s.base) > .004f) { bases[s.exe] = s.base; cambio = true; } }
    if (cambio) guardaBases();
  }
  bool generalCambio() { bool r = false; float todo = maestro(); for (auto& p : devs) { auto& d = p.second; if (d.in || d.virt) continue; r |= fabsf((d.def ? 1.f : todo) - d.gm) > .0005f; if (!d.vol || !propio(d)) { r |= d.g < .9995f; continue; } BOOL m = FALSE; float v = volDe(d, &m); r |= fabsf((manda ? curva(v, m) : 1.f) - d.g) > .0005f; } return r; }
  float ruJ = 1, ruC = 1; float mix = 50; string balA = "trabajo", balB = "discord"; bool visible = false, dirty = true; ULONGLONG talk = 0; string lastState;

  void start() {
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en);
    pol = factory<PolicyConfig>(L"Windows.Media.Internal.AudioPolicyConfig", IID_Policy21); if (!pol) pol = factory<PolicyConfig>(L"Windows.Media.Internal.AudioPolicyConfig", IID_Policy10);
    logf("inicio: enumerador %d, rutas %d", (int)(bool)en, (int)(bool)pol); scan();
  }
  static wstring full(const wstring& id, bool in) { return L"\\\\?\\SWD#MMDEVAPI#" + id + (in ? L"#{2eef81be-33fa-4800-9670-1cd474972c3f}" : L"#{e6327cad-dcec-4949-ae8a-991e976a79d2}"); }
  static string exeOf(DWORD pid, wstring& path) {
    if (!pid) return "sistema"; HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return ""; wchar_t b[1024]; DWORD n = 1024; BOOL ok = QueryFullProcessImageNameW(h, 0, b, &n); CloseHandle(h); if (!ok) return "";
    path = b; wstring e = path.substr(path.find_last_of(L'\\') + 1); for (auto& c : e) c = towlower(c); if (e.size() > 4 && e.compare(e.size() - 4, 4, L".old") == 0) e.replace(e.size() - 4, 4, L".exe"); return u8(e);   // Discord se renombra a .old al actualizarse: sigue siendo el mismo
  }
  static string nameOf(const wstring& path, const string& exe) {
    DWORD z, n = GetFileVersionInfoSizeW(path.c_str(), &z); if (n) { std::vector<BYTE> b(n); if (GetFileVersionInfoW(path.c_str(), 0, n, b.data())) { struct L { WORD l, c; }* t; UINT k; if (VerQueryValueW(b.data(), L"\\VarFileInfo\\Translation", (void**)&t, &k) && k >= 4) { wchar_t q[80]; swprintf(q, 80, L"\\StringFileInfo\\%04x%04x\\FileDescription", t->l, t->c); wchar_t* s; if (VerQueryValueW(b.data(), q, (void**)&s, &k) && k > 1) { wstring r(s); if (r.size() && r.size() < 34) return u8(r); } } } }
    string r = exe.substr(0, exe.rfind('.')); if (r.size()) r[0] = toupper(r[0]); return r;
  }
  static string iconOf(const wstring& path) {
    SHFILEINFOW fi{}; if (!SHGetFileInfoW(path.c_str(), 0, &fi, sizeof fi, SHGFI_ICON | SHGFI_LARGEICON) || !fi.hIcon) return ""; string out;
    { Gdiplus::Bitmap ic(fi.hIcon); int w = ic.GetWidth(), h = ic.GetHeight(); Gdiplus::Bitmap bm(w, h, PixelFormat32bppARGB); ICONINFO ii{}; GetIconInfo(fi.hIcon, &ii);   // FromHICON pierde la transparencia: se copia a mano
      if (ii.hbmColor) { BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32}; std::vector<DWORD> px(w * h); HDC dc = GetDC(0); GetDIBits(dc, ii.hbmColor, 0, h, px.data(), &bi, DIB_RGB_COLORS); ReleaseDC(0, dc); bool al = false; for (DWORD p : px) if (p >> 24) { al = true; break; } for (int i = 0; i < w * h; i++) bm.SetPixel(i % w, i / w, Gdiplus::Color(al ? px[i] : px[i] | 0xFF000000)); }
      DeleteObject(ii.hbmColor); DeleteObject(ii.hbmMask); IStream* st = nullptr; CreateStreamOnHGlobal(nullptr, TRUE, &st); CLSID png; CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}", &png);
      if (st && bm.Save(st, &png, nullptr) == Gdiplus::Ok) { HGLOBAL g; GetHGlobalFromStream(st, &g); STATSTG s; st->Stat(&s, STATFLAG_NONAME); out = "data:image/png;base64," + b64((BYTE*)GlobalLock(g), s.cbSize.LowPart); GlobalUnlock(g); } if (st) st->Release(); }
    DestroyIcon(fi.hIcon); return out;
  }
  Chan* chan(const string& id) { for (auto& c : ch) if (c.id == id) return &c; return nullptr; }
  Chan* chanOf(const string& exe) { auto i = ap.find(exe); return i == ap.end() ? nullptr : chan(i->second); }

  // ---- lectura
  void scan() {
    if (!en) return; std::set<wstring> live; for (auto& s : ses) s.second.seen = false;
    for (int f = 0; f < 2; f++) {
      EDataFlow fl = f ? eCapture : eRender; Com<IMMDevice> df; wstring did; if (SUCCEEDED(en->GetDefaultAudioEndpoint(fl, eConsole, &df))) { LPWSTR s; if (SUCCEEDED(df->GetId(&s))) { did = s; CoTaskMemFree(s); } }
      Com<IMMDeviceCollection> col; if (FAILED(en->EnumAudioEndpoints(fl, DEVICE_STATE_ACTIVE, &col))) continue; UINT n = 0; col->GetCount(&n);
      for (UINT i = 0; i < n; i++) {
        Com<IMMDevice> d; if (FAILED(col->Item(i, &d))) continue; LPWSTR s; if (FAILED(d->GetId(&s))) continue; wstring id = s; CoTaskMemFree(s); live.insert(id);
        auto it = devs.find(id); if (it == devs.end()) {
          Dev v; v.id = id; v.in = f; v.d = d; Com<IPropertyStore> ps; if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ps))) { PROPVARIANT p; PropVariantInit(&p); if (SUCCEEDED(ps->GetValue(PKEY_Device_FriendlyName, &p)) && p.vt == VT_LPWSTR) v.name = p.pwszVal; PropVariantClear(&p); }
          { Com<IPropertyStore> p2; if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &p2))) { auto txt = [&](const PROPERTYKEY& k) { PROPVARIANT p; PropVariantInit(&p); wstring r; if (SUCCEEDED(p2->GetValue(k, &p)) && p.vt == VT_LPWSTR && p.pwszVal) r = p.pwszVal; PropVariantClear(&p); return r; }; v.desc = txt(PKEY_Device_DeviceDesc); v.cable = txt(PKEY_DeviceInterface_FriendlyName); v.vb = v.cable.find(L"VB-Audio") != wstring::npos || v.cable.find(L"Re-Sonar Virtual Cable") != wstring::npos || v.cable.find(L"Bulla Virtual Cable") != wstring::npos; v.virt = v.vb; for (auto w : {L"irtual", L"Steam Streaming", L"Voicemod", L"Voicemeeter", L"NVIDIA Broadcast"}) v.virt |= v.cable.find(w) != wstring::npos; static const PROPERTYKEY kRuta = {{0xb3f8fa53, 0x0004, 0x438e, {0x90, 0x03, 0x51, 0xa4, 0x6e, 0x13, 0x9b, 0xfc}}, 2}; v.dac = !v.in && !v.virt && esDac(v.name + L" " + v.cable, txt(kRuta)); if (v.dac) logf("dac: %s", u8(v.name).c_str()); } }
          d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)&v.vol); d->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, (void**)&v.meter); it = devs.emplace(id, std::move(v)).first; logf("dispositivo %s: %s", f ? "entrada" : "salida", u8(it->second.name).c_str());
        }
        it->second.def = id == did;
        Com<IAudioSessionManager2> mg; if (FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**)&mg))) continue; Com<IAudioSessionEnumerator> se; if (FAILED(mg->GetSessionEnumerator(&se))) continue; int k = 0; se->GetCount(&k);
        for (int j = 0; j < k; j++) {
          Com<IAudioSessionControl> c; if (FAILED(se->GetSession(j, &c))) continue; AudioSessionState st; if (FAILED(c->GetState(&st)) || st == AudioSessionStateExpired) continue; Com<IAudioSessionControl2> c2; if (FAILED(c->QueryInterface(__uuidof(IAudioSessionControl2), (void**)&c2))) continue;
          LPWSTR q; if (FAILED(c2->GetSessionInstanceIdentifier(&q))) continue; wstring key = q; CoTaskMemFree(q); auto o = ses.find(key); if (o != ses.end()) { o->second.seen = true; o->second.act = st == AudioSessionStateActive; continue; }
          DWORD pid = 0; c2->GetProcessId(&pid); if (c2->IsSystemSoundsSession() == S_OK) pid = 0; wstring path; string exe;
#ifdef PRUEBA
          { static int nn = 0; exe = nn++ ? "spotify.exe" : "softphone.exe"; }
#else
          if (pid == GetCurrentProcessId()) continue; exe = exeOf(pid, path);
#endif
          if (exe.empty() || exe.rfind("voicemeeter", 0) == 0 || exe == "audiodg.exe" || exe == "steelseriessonar.exe") continue;
          Ses x; x.key = key; x.dev = id; x.exe = exe; x.in = f; x.pid = pid; x.seen = true; x.act = st == AudioSessionStateActive; x.c = c2; c->QueryInterface(__uuidof(ISimpleAudioVolume), (void**)&x.v); c->QueryInterface(__uuidof(IAudioMeterInformation), (void**)&x.m);
          if (!info.count(exe)) info[exe] = {{"n", pid ? nameOf(path, exe) : "Sonidos de Windows"}, {"i", pid ? iconOf(path) : ""}}; ses.emplace(key, std::move(x)); logf("app %s (%s)", exe.c_str(), f ? "microfono" : "sonido"); dirty = true;
        }
      }
    }
    for (auto i = devs.begin(); i != devs.end();) if (!live.count(i->first)) { i = devs.erase(i); } else ++i;
    for (auto i = ses.begin(); i != ses.end();) if (!i->second.seen) i = ses.erase(i); else ++i;
    mantenerSalida();
    if (dirty) { routes(); apply(); dirty = false; }
  }
  bool ponSalida(const wstring& id) {   // salida principal de Windows
    static const CLSID CL = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}}; static const IID II = {0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};
    Com<IUnknown> pc; if (FAILED(CoCreateInstance(CL, nullptr, CLSCTX_ALL, II, (void**)&pc))) return false;
    typedef HRESULT(STDMETHODCALLTYPE * F)(void*, PCWSTR, ERole); F set = (F)(*(void***)pc.p)[13];
    HRESULT h = set(pc.p, id.c_str(), eConsole); set(pc.p, id.c_str(), eMultimedia); auto i = devs.find(id);
    logf("salida restablecida: %s (%08lx)", i != devs.end() ? u8(i->second.name).c_str() : "?", h);
    if (SUCCEEDED(h)) for (auto& p : devs) if (!p.second.in) p.second.def = p.first == id; return SUCCEEDED(h);
  }
  void mantenerSalida() {
    if (salida.empty()) return; auto i = devs.find(u16(salida)); if (i == devs.end() || i->second.in || i->second.virt || i->second.def) return;
    ULONGLONG now = GetTickCount64(); if (now - t0 > 30000) { t0 = now; veces = 0; }
    if (++veces > 5) { if (veces == 6) logf("salida: otro programa la cambia sin parar, se deja asi 30 s"); return; }
    ponSalida(i->first);
  }
  // Lo que se arregla con un clic. "fija": la salida elegida no es la de Windows. "cable": Windows manda todo a un cable y no se oye nada
  wstring buena; int van = 0;
  json salidaMal() {
    Dev* d = defOut(); if (d && !d->virt) buena = d->id; auto i = devs.find(u16(salida)); bool fija = !salida.empty() && i != devs.end() && !i->second.in && !i->second.virt && !i->second.def, cable = d && d->virt; if (!fija && !cable) { van = 0; return json(); } if (++van < 3) return json();
    return {{"k", cable ? "cable" : "fija"}, {"n", d ? u8(d->name) : ""}, {"a", fija ? u8(i->second.name) : buena.empty() ? "" : devs.count(buena) ? u8(devs[buena].name) : ""}}; }
  bool arreglaSalida() { veces = 0; auto i = devs.find(u16(salida)); if (i != devs.end() && !i->second.in && !i->second.virt) return ponSalida(i->first); if (devs.count(buena)) return ponSalida(buena); for (auto& d : devs) if (!d.second.in && !d.second.virt) return ponSalida(d.first); return false; }
  json state(bool icons) {
    json d = json::array(), a = json::object(); for (auto& p : devs) { auto& v = p.second; if (v.virt) continue; BOOL m = FALSE; float g = v.vol ? volDe(v, &m) : 0; d.push_back({{"id", u8(v.id)}, {"n", u8(v.name)}, {"in", v.in}, {"def", v.def}, {"v", (int)lroundf(g * 100)}, {"m", (bool)m}, {"dac", v.dac}}); }
    for (auto& p : ses) { auto& s = p.second; auto& o = a[s.exe]; if (o.is_null()) { o = {{"n", info[s.exe]["n"]}, {"out", false}, {"in", false}, {"v", 100}}; if (icons) o["i"] = info[s.exe]["i"]; } for (auto& k : cab) if (!s.in && k.second == s.dev) o["ch"] = k.first; if (s.in) { o["in"] = true; string md = u8(s.dev); for (auto& k : micv) if (k.second == s.dev) md = k.first; o["mic"] = md; } else { float g = 1; if (s.v) s.v->GetMasterVolume(&g); if (s.base >= 0) g = s.base; o["out"] = true; o["v"] = (int)lroundf(g * 100); } }
    json cj = json::object(); for (auto& k : cab) { auto i = devs.find(k.second); if (i != devs.end()) cj[k.first] = u8(i->second.desc); }
    return {{"t", "st"}, {"d", d}, {"a", a}, {"rutas", (bool)pol}, {"cab", cj}};
  }
  // ---- mando
  void rules(const json& c) {
    std::vector<Chan> old = std::move(ch); ch.clear();
    for (auto& j : c.value("ch", json::array())) { Chan k; k.id = j.value("id", ""); for (auto& o : old) if (o.id == k.id) k = o; k.v = j["v"].is_number() ? j["v"].get<float>() / 100 : -1; k.n = j.value("n", ""); if (k.n.empty()) k.n = "Canal"; k.mute = j.value("m", false); k.dev = j.value("dev", ""); k.ceder = j.value("ceder", false) ? j.value("cederV", 70) / 100.f : 0; k.parejo = j.value("parejo", false); if (!k.parejo) k.lev = 1; if (k.ceder <= 0) k.duck = 1; ch.push_back(k); }
    { const json q = c.value("dac", json::object()); der = q.is_object() && q.contains("der") && q["der"].is_string() ? q["der"].get<string>() : "discord"; }
    ap.clear(); mp.clear(); { const json o = c.value("opt", json::object()), q = c.value("mics", json::array()); micSolo = !(o.is_object() && o.contains("micauto") && o["micauto"] == false); mic1 = q.is_array() && !q.empty() && q[0].is_object() ? q[0].value("id", "") : ""; } const json jap = c.value("ap", json::object()), jmp = c.value("mp", json::object()); for (auto& i : jap.items()) if (i.value().is_string()) ap[i.key()] = i.value(); for (auto& i : jmp.items()) if (i.value().is_string()) mp[i.key()] = i.value(); if (c.contains("bal") && c["bal"].is_array() && c["bal"].size() == 2 && c["bal"][0].is_string() && c["bal"][1].is_string()) { balA = c["bal"][0]; balB = c["bal"][1]; } else if (!chan("trabajo") || !chan("discord")) { balA = ch.size() > 1 ? ch[0].id : ""; balB = ch.size() > 1 ? ch[1].id : ""; } else { balA = "trabajo"; balB = "discord"; } mix = c.value("mix", 50); if (c.value("salida", "") != salida) { salida = c.value("salida", ""); veces = 0; mantenerSalida(); } dirty = false; routes(); apply();
  }
  // la rueda del DAC: Discord de un lado, todo lo demas del otro
  float lado(const string& id) const { bool d = false; for (auto& c : ch) d |= c.id == der; return id == (d ? der : balB) ? ruC : id == "trabajo" ? 1.f : ruJ; }   /* trabajo no se toca */
  bool fundido = false;   // la barra de mezcla es el ChatMix del DAC: no se baja dos veces
  float bal(const string& id) const { return fundido ? 1.f : id == balA ? std::min(1.f, (100 - mix) / 50) : id == balB ? std::min(1.f, mix / 50) : 1.f; }
  void apply() {
    for (auto& p : ses) { auto& s = p.second; if (s.in || !s.v) continue; Chan* c = chanOf(s.exe); if (!c) continue;
      if (c->v >= 0) { float t = std::clamp(c->v * bal(c->id) * lado(c->id) * c->duck * c->lev * mando(s.dev) * deTodos(s.dev), 0.f, 1.f); if (cambia(t, s.set, .004f)) { s.v->SetMasterVolume(t, nullptr); s.set = t; } }
      if ((s.mset < 0 && c->mute) || (s.mset >= 0 && s.mset != (int)c->mute)) { s.v->SetMute(c->mute, nullptr); } s.mset = c->mute; }
  }
  // Se guarda que rutas puso el programa para poder devolverlas
  static bool mine(const string& k, int w) { HKEY h; if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Re-Sonar\\Rutas", 0, 0, 0, KEY_ALL_ACCESS, 0, &h, 0)) return false; wstring n = u16(k); bool r = RegQueryValueExW(h, n.c_str(), 0, 0, 0, 0) == 0; if (w == 1) { DWORD o = 1; RegSetValueExW(h, n.c_str(), 0, REG_DWORD, (BYTE*)&o, 4); } if (w == 2) RegDeleteValueW(h, n.c_str()); RegCloseKey(h); return r; }
  bool route(DWORD pid, bool in, const wstring& id) {
    if (!pol || !pid) return false; HStr h(id.empty() ? L"" : full(id, in)); HRESULT a = pol->Set(pid, in ? eCapture : eRender, eMultimedia, id.empty() ? nullptr : h.h), b = pol->Set(pid, in ? eCapture : eRender, eConsole, id.empty() ? nullptr : h.h); if (FAILED(a) || FAILED(b)) logf("ruta fallida pid %lu: %08lx %08lx", pid, a, b); return SUCCEEDED(a) && SUCCEEDED(b);
  }
  void routes() {
    std::map<string, DWORD> pids; std::set<string> have; for (auto& p : ses) if (p.second.pid && p.second.in) usaMic.insert(p.second.exe); for (auto& p : ses) if (p.second.pid) pids[p.second.exe] = p.second.pid;
    for (auto& p : pids) for (int in = 0; in < 2; in++) {
      string want; if (in) { auto i = mp.find(p.first); if (i != mp.end()) { want = i->second; auto v = micv.find(want); if (v != micv.end()) want = u8(v->second); } else if (micSolo && !micv.empty() && usaMic.count(p.first) && p.first.find("steelseries") == string::npos) { for (auto& d : devs) if (d.second.in && d.second.def) { auto v = micv.find(u8(d.first)); if (v != micv.end()) want = u8(v->second); } if (want.empty()) want = u8(micv.count(mic1) ? micv[mic1] : micv.begin()->second); } } else if (Chan* c = chanOf(p.first)) { auto x = cab.find(c->id); want = x != cab.end() ? u8(x->second) : c->dev; } string k = p.first + (in ? "|mic" : "|out"); bool ours = mine(k, 0); if (want.empty() && !ours) continue; wstring w = u16(want); if (!want.empty() && !devs.count(w)) continue; if (!in && cab.empty() && !want.empty() && devs[w].vb) { want.clear(); w.clear(); if (!ours) continue; }
      HStr cur; if (pol) pol->Get(p.second, in ? eCapture : eRender, eMultimedia, &cur.h); if (cur.str() == (w.empty() ? L"" : full(w, in))) { if (w.empty()) mine(k, 2); continue; }
      if (route(p.second, in, w)) { mine(k, want.empty() ? 2 : 1); logf("ruta %s -> %s", k.c_str(), want.empty() ? "predeterminado" : u8(devs[w].name).c_str()); }
    }
  }
  void resetRoutes() { if (pol) pol->ClearAll(); RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\Re-Sonar\\Rutas"); logf("rutas devueltas a Windows"); }
  Dev* dev(const wstring& id) { auto i = devs.find(id); return i == devs.end() ? nullptr : &i->second; }
  Dev* defOut() { for (auto& d : devs) if (!d.second.in && d.second.def) return &d.second; return nullptr; }
  void devVol(Dev* d, float v) {
    if (!d || !d->vol) return; v = std::clamp(v, 0.f, 1.f); HRESULT h = d->vol->SetMasterVolumeLevelScalar(v, nullptr); if (d->in || d->virt) return; leePedido(); float q = -1; d->vol->GetMasterVolumeLevelScalar(&q); bool mal = FAILED(h) || fabsf(q - v) > .04f, estaba = pedido.count(d->id);
    if (mal) { if (!estaba) logf("%s no obedece el volumen de Windows (pedi %d, quedo en %d): lo lleva Re-Sonar", u8(d->name).c_str(), (int)lroundf(v * 100), (int)lroundf(q * 100)); if (!estaba || pedido[d->id] != v) { pedido[d->id] = v; guardaPedido(); } } else if (estaba) { pedido.erase(d->id); guardaPedido(); }
  }
  void devMute(Dev* d, bool m) { if (d && d->vol) { d->vol->SetMute(m, nullptr); if (d->in) logf("%s: %s", u8(d->name).c_str(), m ? "silenciado" : "activo"); } }
  bool micsMuted(const std::vector<string>& ids) { bool any = false; for (auto& i : ids) if (Dev* d = dev(u16(i))) { BOOL m = FALSE; if (d->vol) d->vol->GetMute(&m); any = true; if (!m) return false; } return any; }
  // Windows solo mide un microfono si alguien lo escucha: se abre una escucha que se descarta
  void listen(bool on, const std::set<string>& ids) {
    for (auto& p : devs) { auto& d = p.second; if (!d.in) continue; bool w = on && ids.count(u8(d.id)); if (w && !d.keep) { Com<IAudioClient> c; WAVEFORMATEX* f = nullptr; if (SUCCEEDED(d.d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&c)) && SUCCEEDED(c->GetMixFormat(&f)) && SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, f, nullptr)) && SUCCEEDED(c->Start())) d.keep = c; if (f) CoTaskMemFree(f); } else if (!w && d.keep) { d.keep->Stop(); d.keep = Com<IAudioClient>(); } }
  }
  static void peak(IAudioMeterInformation* m, float& l, float& r) { UINT n = 0; l = r = 0; if (!m || FAILED(m->GetMeteringChannelCount(&n)) || !n) return; float v[16] = {}; if (FAILED(m->GetChannelsPeakValues(std::min(n, 16u), v))) return; l = v[0]; r = n > 1 ? v[1] : v[0]; }
  // 30 veces por segundo: niveles, bajar con la llamada y volumen parejo
  json tick(bool want) {
    std::map<string, std::pair<float, float>> lv; for (auto& c : ch) c.pk = 0;
    for (auto& p : ses) { auto& s = p.second; if (s.in) continue; float l, r; peak(s.m.p, l, r);
#ifdef PRUEBA
      l = r = PK[s.exe];
#endif
      auto& o = lv[s.exe]; o.first = std::max(o.first, l); o.second = std::max(o.second, r); if (Chan* c = chanOf(s.exe)) c->pk = std::max(c->pk, std::max(l, r)); }
    ULONGLONG now = GetTickCount64(); Chan* w = chan("trabajo"); if (w && !w->mute && w->pk > .012f) talk = now; bool on = now - talk < 900 && talk;
    for (auto& c : ch) { float t = c.ceder > 0 && on && c.id != "trabajo" ? 1 - c.ceder : 1; c.duck += (t - c.duck) * (t < c.duck ? .2f : .04f); if (fabsf(c.duck - t) < .01f) c.duck = t; if (false && c.pk > .01f) { c.env += (c.pk - c.env) * (c.pk > c.env ? .25f : .01f); float g = std::clamp(.38f / std::max(c.env, .01f), .3f, 1.f); c.lev += (g - c.lev) * (g < c.lev ? .2f : .015f); } }
    apply(); if (!want) return nullptr; auto R = [](float x) { return (int)lroundf(std::min(1.f, x) * 1000); };
    json a = json::object(), d = json::object(); for (auto& p : lv) if (p.second.first > .0005f || p.second.second > .0005f) a[p.first] = {R(p.second.first), R(p.second.second)};
    for (auto& p : devs) { auto& v = p.second; bool suya = false; if (!v.in && !v.def) for (auto& c : ch) suya |= !c.dev.empty() && u16(c.dev) == v.id; if (v.in ? !v.keep : !v.def && !suya) continue; float l, r; peak(v.meter.p, l, r); d[u8(v.id)] = {R(l), R(r)}; } return {{"t", "lv"}, {"a", a}, {"d", d}, {"k", on}};
  }
  // ---- sonido envolvente del propio Windows: Sonic (gratis) o Dolby Atmos si esta instalado
  json spatial(const wstring& id, int set) {   // set: -1 solo leer, 0 apagar, 1 Sonic, 2 Dolby
    json r = {{"t", "sp"}, {"dev", u8(id)}, {"ok", false}, {"cur", 0}, {"sonic", false}, {"dolby", false}}; auto st = factory<SpatialStatics>(L"Windows.Media.Audio.SpatialAudioDeviceConfiguration", IID_SpStatics); auto ty = factory<SpatialTypes>(L"Windows.Media.Audio.SpatialAudioFormatSubtype", IID_SpTypes); if (!st || !ty) return r;
    HStr dv(full(id, false)); Com<IUnknown> u; if (FAILED(st->ForDevice(dv.h, &u)) || !u) return r; Com<SpatialConf> c; if (FAILED(u->QueryInterface(IID_SpConf, (void**)&c))) return r; HStr so, at, cur; ty->Sonic(&so.h); ty->Atmos(&at.h); boolean ok = 0, a = 0, b = 0; c->Supported(&ok); c->FormatOk(so.h, &a); c->FormatOk(at.h, &b);
    if (set >= 0) { Com<IUnknown> op; HRESULT h = c->SetDefault(set == 1 ? so.h : set == 2 ? at.h : nullptr, &op); logf("envolvente %d: %08lx", set, h); }
    c->Default(&cur.h); wstring q = cur.str(); r["ok"] = (bool)ok; r["sonic"] = (bool)a; r["dolby"] = (bool)b; r["cur"] = q.empty() ? 0 : !_wcsicmp(q.c_str(), so.str().c_str()) ? 1 : !_wcsicmp(q.c_str(), at.str().c_str()) ? 2 : 0; return r;
  }
};
