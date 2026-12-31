// Pantalla del GameDAC Gen 2 y de las bases Arctis Nova Pro: 128 x 64 puntos, un color, por USB (HID). Implementacion propia.
#pragma once
#include "pixeles.h"
#include "motor.h"
#include <asyncinfo.h>
#include <array>
#include <tlhelp32.h>
extern "C" {
#include <hidsdi.h>
}
#include <setupapi.h>
#include <atomic>
#include <mutex>
#include <functional>
#include <thread>

static std::vector<BYTE> deB64(const string& s) { std::vector<BYTE> o; o.reserve(s.size() * 3 / 4); UINT v = 0; int n = 0; for (unsigned char c : s) { int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 71 : c >= '0' && c <= '9' ? c + 4 : c == '+' ? 62 : c == '/' ? 63 : -1; if (d < 0) continue; v = v << 6 | d; if ((n += 6) >= 8) { n -= 8; o.push_back((BYTE)(v >> n)); } } return o; }

// Que suena en Windows (Spotify, YouTube...), por los controles multimedia del sistema
struct Cancion {
  struct Man : IInspectable { virtual HRESULT __stdcall Current(IInspectable**) = 0; }; struct Est : IInspectable { virtual HRESULT __stdcall Request(IInspectable**) = 0; };
  struct Ses3 : IInspectable { virtual HRESULT __stdcall App(HSTRING*) = 0; virtual HRESULT __stdcall Props(IInspectable**) = 0; virtual HRESULT __stdcall Time(IInspectable**) = 0; virtual HRESULT __stdcall Info(IInspectable**) = 0; };
  struct Pro : IInspectable { virtual HRESULT __stdcall Title(HSTRING*) = 0; virtual HRESULT __stdcall Sub(HSTRING*) = 0; virtual HRESULT __stdcall AlbumArtist(HSTRING*) = 0; virtual HRESULT __stdcall Artist(HSTRING*) = 0; };
  struct Tim : IInspectable { virtual HRESULT __stdcall Start(INT64*) = 0; virtual HRESULT __stdcall End(INT64*) = 0; virtual HRESULT __stdcall MinS(INT64*) = 0; virtual HRESULT __stdcall MaxS(INT64*) = 0; virtual HRESULT __stdcall Pos(INT64*) = 0; virtual HRESULT __stdcall Last(INT64*) = 0; };
  struct Inf : IInspectable { virtual HRESULT __stdcall Controls(IInspectable**) = 0; virtual HRESULT __stdcall Status(int*) = 0; }; struct Op : IInspectable { virtual HRESULT __stdcall putDone(void*) = 0; virtual HRESULT __stdcall getDone(void**) = 0; virtual HRESULT __stdcall Results(IInspectable**) = 0; };
  Com<Man> man; bool roto = false; wstring titulo, artista; double pos = 0, dura = 0; bool suena = false;
  static Com<IInspectable> espera(IInspectable* op) { Com<IInspectable> r; if (!op) return r; Com<IAsyncInfo> a; if (FAILED(op->QueryInterface(__uuidof(IAsyncInfo), (void**)&a))) return r; AsyncStatus s = (AsyncStatus)0; for (int i = 0; i < 100 && SUCCEEDED(a->get_Status(&s)) && s == 0; i++) Sleep(10); if (s == 1) ((Op*)op)->Results(&r); return r; }
  void leer() {
    static const GUID gE = {0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}}, gM = {0xcace8eac, 0xe86e, 0x504a, {0xab, 0x31, 0x5f, 0xf8, 0xff, 0x1b, 0xce, 0x49}}, gS = {0x7148c835, 0x9b14, 0x5ae2, {0xab, 0x85, 0xdc, 0x9b, 0x1c, 0x14, 0xe1, 0xa8}}, gP = {0x68856cf6, 0xadb4, 0x54b2, {0xac, 0x16, 0x05, 0x83, 0x79, 0x07, 0xac, 0xb6}}, gT = {0xede34136, 0x6f25, 0x588d, {0x8e, 0xcf, 0xea, 0x5b, 0x67, 0x35, 0xaa, 0xa5}}, gI = {0x94b4b6cf, 0xe8ba, 0x51ad, {0x87, 0xa7, 0xc1, 0x0a, 0xde, 0x10, 0x61, 0x27}};
    if (roto) return; if (!man) { auto e = factory<Est>(L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager", gE); Com<IInspectable> op; if (e) e->Request(&op); auto r = espera(op.p); if (!r || FAILED(r->QueryInterface(gM, (void**)&man))) { roto = true; logf("cancion: Windows no la da"); return; } }
    Com<IInspectable> u; Com<Ses3> s; if (FAILED(man->Current(&u)) || !u || FAILED(u->QueryInterface(gS, (void**)&s))) { titulo.clear(); artista.clear(); suena = false; return; }
    Com<IInspectable> op; s->Props(&op); if (auto r = espera(op.p)) { Com<Pro> p; if (SUCCEEDED(r->QueryInterface(gP, (void**)&p))) { HStr a, b; p->Title(&a.h); p->Artist(&b.h); titulo = a.str(); artista = b.str(); } }
    Com<IInspectable> i, t; int st = 0; s->Info(&i); if (i) { Com<Inf> q; if (SUCCEEDED(i->QueryInterface(gI, (void**)&q))) q->Status(&st); } suena = st == 4; s->Time(&t);
    if (t) { Com<Tim> q; if (SUCCEEDED(t->QueryInterface(gT, (void**)&q))) { INT64 a = 0, e = 0, p = 0, l = 0; q->Start(&a); q->End(&e); q->Pos(&p); q->Last(&l); FILETIME f; GetSystemTimeAsFileTime(&f); INT64 now = (INT64)f.dwHighDateTime << 32 | f.dwLowDateTime; if (suena && l > 0 && now > l) p += now - l; dura = (e - a) / 1e7; pos = std::clamp((p - a) / 1e7, 0., std::max(dura, 0.)); } }
  }
};

struct Datos { struct Barra { string ic; int v; float n; bool m; string id; }; std::vector<Barra> b; struct Bat { string ic; int p; }; std::vector<Bat> bat; bool mudo = false; float mic = 0, gen = 0; int juego = -1, chat = -1, vol = -1; };
typedef std::array<BYTE, 1024> Cuadro;   // 1 bit por punto, por filas, bit alto a la izquierda

struct Dac {
  static inline std::mutex usb;   // ni un dibujo a medias ni una orden en medio de un dibujo: por ahi se trababa el aparato
  static inline std::atomic<ULONGLONG> gira{0};   // ultima vez que se movio la rueda
  // El DAC tambien dibuja por su cuenta, encima de lo nuestro: el icono de Sonar al activar el ChatMix, "USB-1" y "96kHz/24bit" cuando empieza a entrar sonido, su volumen al girar la rueda.
  // No hay forma de impedirselo ni avisa cuando lo hace: se vuelve a mandar el cuadro entero, seguido durante unos segundos tras cada una de esas cosas y dos veces por segundo siempre
  static inline std::atomic<ULONGLONG> repasa{0};
  static void repasar(ULONGLONG ms) { ULONGLONG h = GetTickCount64() + ms; if (h > repasa) repasa = h; }
  static bool toca(bool puesto, bool cambia, ULONGLONG now, ULONGLONG ult, ULONGLONG gira, ULONGLONG repasa) { ULONGLONG p = now - ult; return !puesto || (cambia && p >= (now - gira < 1500 ? 110u : 45u)) || p >= (now < repasa ? 150u : 500u); }
  // Contra el quemado: la imagen recorre 35 sitios, un punto cada 45 segundos, sin salirse de la pantalla
  static void orbita(ULONGLONG now, int& dx, int& dy) { int k = (int)(now / 45000 % 70); if (k > 34) k = 69 - k; int f = k / 7, c = k % 7; dx = (f & 1 ? 6 - c : c) - 3; dy = f - 2; }
  struct Caja { int x0 = 128, y0 = 64, x1 = -1, y1 = -1; void mide(const Cuadro& c) { for (int y = 0; y < 64; y++) for (int b = 0; b < 16; b++) if (BYTE v = c[y * 16 + b]) { y0 = std::min(y0, y); y1 = std::max(y1, y); for (int i = 0; i < 8; i++) if (v >> (7 - i) & 1) { x0 = std::min(x0, b * 8 + i); x1 = std::max(x1, b * 8 + i); } } } void cabe(int& dx, int& dy, int m) const { if (x1 < 0) return; dx = std::clamp(dx, -std::max(m, x0), std::max(m, 127 - x1)); dy = std::clamp(dy, -std::max(m, y0), std::max(m, 63 - y1)); } };
  // Y cada 5 minutos una franja de 10 puntos la cruza al reves en poco mas de un segundo: descansa lo encendido y trabaja lo apagado
  static bool barrido(ULONGLONG now, Cuadro& c) { ULONGLONG k = now % 300000; if (k > 1200) return false; int x = (int)(k * 138 / 1200) - 10; for (int X = std::max(0, x); X < std::min(128, x + 10); X++) for (int y = 0; y < 64; y++) c[y * 16 + X / 8] ^= 128 >> (X % 8); return true; }
  static inline std::atomic<ULONGLONG> pausa{0};   // mientras se le pregunta algo al aparato la pantalla espera: si no, la respuesta llega mezclada con el dibujo
  std::mutex m; Datos dat; json cfg = json::object(), iconos = json::object(); std::vector<Cuadro> img; std::vector<int> dur; std::atomic<bool> fin{false}, viva{false}, ver{false}; std::atomic<int> estado{0}; std::map<string, Cuadro> previa; std::thread h;   // estado: 0 no hay, 1 bien, 2 GG abierto
  static const char* const* nombresP() { static const char* N[] = {"mezcla", "micro", "cancion", "vis", "todo", "chatmix", "radar", "vu", "pc", "estrellas", "hora", "bateria", "texto", "imagen", nullptr}; return N; }
  static wstring ruta(const wchar_t* n) { return Dir + L"\\" + n; }
  void arrancar() {
    if (img.empty()) { std::lock_guard<std::mutex> k(m); leerG(rutaG(actual, L".bin"), img, dur); }
    string s; if (FILE* f = _wfopen(ruta(L"iconos.json").c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f))) s.append(b, k); fclose(f); iconos = json::parse(s, nullptr, false); if (!iconos.is_object()) iconos = json::object(); }
    h = std::thread([this] { correr(); });
  }
  void parar() { fin = true; if (h.joinable()) h.join(); }
  void ajustes(const json& c) { std::lock_guard<std::mutex> k(m); cfg = c.is_object() && c.contains("dac") && c["dac"].is_object() ? c["dac"] : json::object(); string q = cfg.contains("img") && cfg["img"].is_string() ? cfg["img"].get<string>() : ""; if (q != actual) { actual = q; leerG(rutaG(actual, L".bin"), img, dur); } }
  bool usa() { std::lock_guard<std::mutex> k(m); return ver || (cfg.value("on", false) && estado); }
  void ponIconos(const json& j) { std::lock_guard<std::mutex> k(m); iconos = j; string s = j.dump(); if (FILE* f = _wfopen(ruta(L"iconos.json").c_str(), L"wb")) { fwrite(s.data(), 1, s.size(), f); fclose(f); } }
  // La ventana manda los cuadros ya convertidos, por partes
  // Cada imagen guardada tiene su archivo: dac/<id>.bin con los cuadros listos y dac/<id>.src con el original
  string actual; std::vector<Cuadro> nImg; std::vector<int> nDur;
  static wstring rutaG(const string& id, const wchar_t* ext) { wstring s; for (char c : id.substr(0, 40)) if (isalnum((unsigned char)c)) s += c; return s.empty() ? ruta(L"dac.bin") : Dir + L"\\dac\\" + s + ext; }
  static bool leerG(const wstring& p, std::vector<Cuadro>& a, std::vector<int>& d) { a.clear(); d.clear(); FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return false; UINT n = 0; bool ok = fread(&n, 4, 1, f) == 1 && n <= 1200; if (ok) { a.resize(n); d.resize(n); ok = fread(d.data(), 4, n, f) == n && fread(a.data(), 1024, n, f) == n; } fclose(f); if (!ok) { a.clear(); d.clear(); } for (int& x : d) x = std::clamp(x, 10, 60000); return ok; }
  void ponImagen(const json& j) {
    auto d = deB64(j.value("datos", "")); std::vector<int> t; for (auto& x : j["d"]) if (x.is_number()) t.push_back(std::clamp(x.get<int>(), 10, 60000)); size_t n = std::min(t.size(), d.size() / 1024); if (j.value("ini", true)) { nImg.clear(); nDur.clear(); }
    for (size_t i = 0; i < n && nImg.size() < 1200; i++) { Cuadro c; memcpy(c.data(), &d[i * 1024], 1024); nImg.push_back(c); nDur.push_back(t[i]); }
    if (!j.value("fin", true)) return; string id = j.value("id", ""); CreateDirectoryW((Dir + L"\\dac").c_str(), 0);
    if (FILE* f = _wfopen(rutaG(id, L".bin").c_str(), L"wb")) { UINT q = (UINT)nImg.size(); fwrite(&q, 4, 1, f); fwrite(nDur.data(), 4, q, f); fwrite(nImg.data(), 1024, q, f); fclose(f); } logf("pantalla: %d cuadros", (int)nImg.size());
    std::lock_guard<std::mutex> k(m); if (id == actual) { img.swap(nImg); dur.swap(nDur); } nImg.clear(); nDur.clear();
  }
  void guardaSrc(const json& j) { auto b = deB64(j.value("b", "")); string id = j.value("id", ""); if (id.empty()) return; CreateDirectoryW((Dir + L"\\dac").c_str(), 0); if (FILE* f = _wfopen(rutaG(id, L".src").c_str(), j.value("ini", true) ? L"wb" : L"ab")) { fwrite(b.data(), 1, b.size(), f); fclose(f); } }
  static void quitaG(const string& id) { if (id.empty()) return; DeleteFileW(rutaG(id, L".bin").c_str()); DeleteFileW(rutaG(id, L".src").c_str()); }
  static void leeSrc(const string& id, const std::function<void(const json&)>& pon) { FILE* f = id.empty() ? nullptr : _wfopen(rutaG(id, L".src").c_str(), L"rb"); if (!f) { pon({{"t", "galsrc"}, {"id", id}, {"no", true}}); return; } std::vector<BYTE> b(393216); size_t n; bool ini = true; while ((n = fread(b.data(), 1, b.size(), f))) { pon({{"t", "galsrc"}, {"id", id}, {"ini", ini}, {"b", b64(b.data(), n)}}); ini = false; } fclose(f); pon({{"t", "galsrc"}, {"id", id}, {"fin", true}}); }
  json estadoJson() { std::lock_guard<std::mutex> k(m); json p = json::object(); for (auto& x : previa) p[x.first] = b64(x.second.data(), 1024); return {{"t", "dacf"}, {"est", (int)estado}, {"p", p}, {"img", (int)img.size()}}; }

  // ---- aparato
  HANDLE hid = INVALID_HANDLE_VALUE; int largoF = 1024, largoS = 64; BYTE rid = 6; std::set<wstring> vistos; ULONGLONG ult = 0;
  void cerrar() { if (hid != INVALID_HANDLE_VALUE) CloseHandle(hid); hid = INVALID_HANDLE_VALUE; }
  bool abrir() {
    GUID g; HidD_GetHidGuid(&g); HDEVINFO d = SetupDiGetClassDevsW(&g, 0, 0, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE); if (d == INVALID_HANDLE_VALUE) return false; SP_DEVICE_INTERFACE_DATA i{}; i.cbSize = sizeof i;
    for (DWORD k = 0; hid == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(d, 0, &g, k, &i); k++) {
      DWORD n = 0; SetupDiGetDeviceInterfaceDetailW(d, &i, 0, 0, &n, 0); if (!n) continue; std::vector<BYTE> b(n + 8); auto* q = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)b.data(); q->cbSize = sizeof *q; if (!SetupDiGetDeviceInterfaceDetailW(d, &i, q, n, 0, 0)) continue; wstring p = q->DevicePath; for (auto& c : p) c = towlower(c);
      if (p.find(L"vid_1038") == wstring::npos) continue; HANDLE f = INVALID_HANDLE_VALUE; for (DWORD q2 : {(DWORD)(GENERIC_READ | GENERIC_WRITE), (DWORD)GENERIC_WRITE, (DWORD)0}) if (f == INVALID_HANDLE_VALUE) f = CreateFileW(q->DevicePath, q2, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
      DWORD er = f == INVALID_HANDLE_VALUE ? GetLastError() : 0; HIDP_CAPS c{}; BYTE id = 6; bool bien = false; PHIDP_PREPARSED_DATA pd; if (f != INVALID_HANDLE_VALUE && HidD_GetPreparsedData(f, &pd)) { if (HidP_GetCaps(pd, &c) == HIDP_STATUS_SUCCESS) { bien = c.UsagePage == 0xFFC0 && c.FeatureReportByteLength >= 518; USHORT m = 1; HIDP_VALUE_CAPS vc[8]{}; m = 8; if (c.NumberFeatureValueCaps && HidP_GetValueCaps(HidP_Feature, vc, &m, pd) == HIDP_STATUS_SUCCESS && m && vc[0].ReportID) id = vc[0].ReportID; } HidD_FreePreparsedData(pd); }
      if (vistos.insert(p).second) logf("pantalla: %s uso %04x:%04x entrada %d salida %d especial %d id %d error %lu", u8(p).substr(8, 40).c_str(), c.UsagePage, c.Usage, c.InputReportByteLength, c.OutputReportByteLength, c.FeatureReportByteLength, id, er);
      if (bien) { hid = f; rid = id; largoF = std::max<int>(1024, c.FeatureReportByteLength); largoS = c.OutputReportByteLength; logf("pantalla: conectada (%d, %d)", largoF, largoS); } else if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    } SetupDiDestroyDeviceInfoList(d); return hid != INVALID_HANDLE_VALUE;
  }
  bool enviar(const Cuadro& c) { std::lock_guard<std::mutex> cerrojo(usb);
    std::vector<BYTE> r(largoF); for (int mitad = 0; mitad < 2; mitad++) { std::fill(r.begin(), r.end(), 0); r[0] = rid; r[1] = 0x93; r[2] = (BYTE)(mitad * 64); r[4] = 64; r[5] = 64; for (int x = 0; x < 64; x++) for (int y = 0; y < 64; y++) { int X = x + mitad * 64; if (c[y * 16 + X / 8] >> (7 - X % 8) & 1) r[6 + x * 8 + y / 8] |= 1 << (y % 8); }
      bool ok = false; for (int i = 0; i < 6 && !ok; i++) { ok = HidD_SetFeature(hid, r.data(), largoF); if (!ok) Sleep(i * i + 1); } if (!ok) return false; } return true;
  }
  void devolver() { if (hid == INVALID_HANDLE_VALUE) return; std::vector<BYTE> r(std::max(largoS, 64)); r[0] = rid; r[1] = 0x95; DWORD n; WriteFile(hid, r.data(), (DWORD)largoS, &n, 0); }   // la pantalla vuelve al menu de SteelSeries

  // ---- dibujo
  static Gdiplus::PrivateFontCollection& letras() { static Gdiplus::PrivateFontCollection c; static bool una = [] { HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(12), RT_RCDATA); if (r) c.AddMemoryFont(LockResource(LoadResource(0, r)), SizeofResource(0, r)); return true; }(); (void)una; return c; }
  struct Pincel { Gdiplus::Graphics& g; Gdiplus::SolidBrush si{Gdiplus::Color(255, 255, 255)}, no{Gdiplus::Color(0, 0, 0)}; bool inv = false; Gdiplus::Brush* tinta() { return inv ? &no : &si; }
    std::unique_ptr<Gdiplus::Font> letra(float px) { auto& c = letras(); Gdiplus::FontFamily f; int n = 0; if (c.GetFamilyCount() && c.GetFamilies(1, &f, &n) == Gdiplus::Ok && n) return std::make_unique<Gdiplus::Font>(&f, px, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel); return std::make_unique<Gdiplus::Font>(L"Segoe UI", px, Gdiplus::FontStyleBold, Gdiplus::UnitPixel); }
    // Donde cae el medio de una mayuscula, medido en la propia letra
    float centro(float px) { static thread_local std::map<float, float> v; auto i = v.find(px); if (i != v.end()) return i->second; auto& c = letras(); Gdiplus::FontFamily f, s(L"Segoe UI"); int n = 0; bool p = c.GetFamilyCount() && c.GetFamilies(1, &f, &n) == Gdiplus::Ok && n; Gdiplus::GraphicsPath q; q.AddString(L"H", 1, p ? &f : &s, p ? Gdiplus::FontStyleRegular : Gdiplus::FontStyleBold, px, Gdiplus::PointF(0, 0), Gdiplus::StringFormat::GenericTypographic()); Gdiplus::RectF r; q.GetBounds(&r); return v[px] = r.Height > 1 ? r.Y + r.Height / 2 : px * .8f; }
    // Hasta 13 puntos: letras hechas pixel a pixel. Reducir una letra normal a 1 bit la deja rota
    static const unsigned char* pix(const wstring& s, float px, int& h) { if (px > 13) return nullptr; for (wchar_t c : s) if (c < 32 || c > 255) return nullptr; h = px > 10.5f ? 13 : 10; return px > 10.5f ? PIXB : PIXA; }
    float ancho(const wstring& s, float px) { int h; if (pix(s, px, h)) return 6.f * s.size() - 1; auto f = letra(px); Gdiplus::RectF r; g.MeasureString(s.c_str(), -1, f.get(), Gdiplus::PointF(0, 0), Gdiplus::StringFormat::GenericTypographic(), &r); return r.Width; }
    void texto(const wstring& s, float x, float y, float px, int al = 0) {
      int h; if (auto* t = pix(s, px, h)) { int X = (int)roundf(x - ancho(s, px) * al / 2), Y = (int)roundf(y) - (h == 13 ? 6 : 4); for (wchar_t c : s) { for (int j = 0; j < h; j++) for (int i = 0; i < 6; i++) if (t[(c - 32) * h + j] >> (5 - i) & 1) caja(X + i, Y + j, 1, 1); X += 6; } return; }
      auto f = letra(px); float w = al ? ancho(s, px) : 0; g.DrawString(s.c_str(), -1, f.get(), Gdiplus::PointF(roundf(x - w * al / 2), roundf(y - centro(px))), Gdiplus::StringFormat::GenericTypographic(), tinta()); }
    void caja(int x, int y, int w, int h) { if (w > 0 && h > 0) g.FillRectangle(tinta(), x, y, w, h); } void marco(int x, int y, int w, int h) { caja(x, y, w, 1); caja(x, y + h - 1, w, 1); caja(x, y, 1, h); caja(x + w - 1, y, 1, h); } };
  static float nivelDb(float p) { return p <= 0 ? 0 : std::clamp((20 * log10f(p) + 60) / 60, 0.f, 1.f); }
  void icono(Pincel& p, const json& ic, const string& n, int z, int x, int y) { string k = n + ":" + std::to_string(z); if (!ic.contains(k) || !ic[k].is_string()) return; auto b = deB64(ic[k]); int f = (z + 7) / 8; if ((int)b.size() < f * z) return; for (int j = 0; j < z; j++) for (int i = 0; i < z; i++) if (b[j * f + i / 8] >> (7 - i % 8) & 1) p.caja(x + i, y + j, 1, 1); }
  Cuadro dibujar(const string& id, const Datos& d, const json& c, const json& ic, const Cancion& s, double t, int dx, int dy) {
    static thread_local Gdiplus::Bitmap bm(128, 64, PixelFormat32bppRGB); Cuadro o{};
    if (id == "imagen") { std::lock_guard<std::mutex> k(m); if (!img.empty()) { long total = 0; for (int x : dur) total += x; long q = total > 0 ? (long)fmod(t * 1000, total) : 0; size_t i = 0; while (i + 1 < img.size() && q >= dur[i]) q -= dur[i++]; o = img[i]; } if (img.empty()) { Gdiplus::Graphics g(&bm); g.Clear(Gdiplus::Color(0, 0, 0)); g.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit); Pincel p{g}; p.texto(tx(L"Sube una imagen", L"Upload an image"), 64, 32, 14, 1); goto leer; } return mover(o, dx, dy); }
    {
      Gdiplus::Graphics g(&bm); g.Clear(Gdiplus::Color(0, 0, 0)); g.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit); Pincel p{g};
      if (id == "mezcla") { int n = std::max(1, (int)d.b.size()); for (int i = 0; i < (int)d.b.size(); i++) { auto& b = d.b[i]; int x = 128 * (2 * i + 1) / (2 * n), a = 32 * b.v / 100, l = std::min(a, (int)(32 * nivelDb(b.n))); icono(p, ic, b.ic, 14, x - 7, 0); p.marco(x - 7, 17, 14, 36); /* tramado: hasta donde llega el volumen. macizo: lo que suena ahora mismo */ for (int y = 0; y < a; y++) for (int k = (y & 1) * 2; k < 10; k += 4) if (!b.m) p.caja(x - 5 + k, 50 - y, 1, 1); if (a > 1) p.caja(x - 5, 51 - a, 10, 1); if (l > 0 && !b.m) p.caja(x - 5, 51 - l, 10, l); p.texto(b.m ? L"X" : std::to_wstring(b.v), (float)x, 58, 10, 1); } }
      else if (id == "micro") { if (d.mudo) { p.caja(0, 0, 128, 64); p.inv = true; } icono(p, ic, d.mudo ? "micx" : "mic", 40, 8, 12); p.texto(d.mudo ? tx(L"MUDO", L"MUTED") : tx(L"AL AIRE", L"LIVE"), 54, 24, 19); float a = nivelDb(d.mic); for (int i = 0; i < 13; i++) p.caja(54 + i * 5, 40, 3, !d.mudo && i / 13.f < a ? 12 : 2); }
      else if (id == "cancion") { if (s.titulo.empty()) p.texto(tx(L"Nada sonando", L"Nothing playing"), 64, 32, 16, 1); else { float w = p.ancho(s.titulo, 17); if (w <= 118) p.texto(s.titulo, 6, 13, 17); else { w += 30; float x = 6 - fmodf((float)t * 22, w); p.texto(s.titulo, x, 13, 17); p.texto(s.titulo, x + w, 13, 17); } p.texto(s.artista, 6, 32, 12); if (s.dura > 0) { p.marco(5, 43, 118, 6); p.caja(7, 45, (int)(114 * s.pos / s.dura), 2); auto mm = [](double q) { wchar_t b[16]; swprintf(b, 16, L"%d:%02d", (int)q / 60, (int)q % 60); return wstring(b); }; p.texto(mm(s.pos), 6, 57, 10); p.texto(mm(s.dura), 123, 57, 10, 2); } } }
      else if (id == "vis") { float a = nivelDb(d.gen); for (int i = 0; i < 21; i++) { int h = std::max(3, (int)(62 * a * (.25f + .75f * fabsf(sinf((float)t * 3.1f + i * 1.3f) * cosf((float)t * 1.7f + i * .6f))))); for (int y = 0; y < h; y += 4) p.caja(1 + i * 6, 62 - y, 5, 3); } }
      else if (id == "hora") { SYSTEMTIME q; GetLocalTime(&q); wchar_t b[80]; swprintf(b, 80, L"%d:%02d", q.wHour % 12 ? q.wHour % 12 : 12, q.wMinute); p.texto(b, 64, 24, 42, 1); GetDateFormatEx(tx(L"es-ES", L"en-US"), 0, &q, tx(L"dddd, d MMM", L"dddd, MMM d"), b, 80, 0); p.texto(b, 64, 55, 12, 1); }
      else if (id == "bateria") { int n = std::min<int>(3, (int)d.bat.size()); if (!n) p.texto(tx(L"Sin aparatos", L"No devices"), 64, 32, 15, 1); for (int i = 0; i < n; i++) { int y = 64 * (2 * i + 1) / (2 * n); icono(p, ic, d.bat[i].ic, 18, 1, y - 9); p.marco(24, y - 8, 59, 16); p.caja(83, y - 3, 3, 6); p.caja(27, y - 5, 53 * d.bat[i].p / 100, 10); p.texto(std::to_wstring(d.bat[i].p) + L"%", 127, (float)y, 15, 2); } }
      else if (id == "todo") { SYSTEMTIME q; GetLocalTime(&q); wchar_t b[16]; swprintf(b, 16, L"%d:%02d", q.wHour % 12 ? q.wHour % 12 : 12, q.wMinute); p.texto(b, 3, 15, 27); auto fila = [&](const char* i, float n, int y) { icono(p, ic, i, 14, 76, y - 7); p.marco(93, y - 4, 33, 9); p.caja(95, y - 2, (int)(29 * nivelDb(n)), 5); }; fila("dia", d.gen, 8); fila(d.mudo ? "micx" : "mic", d.mudo ? 0 : d.mic, 25);
        p.caja(0, 36, 128, 1); if (s.titulo.empty()) p.texto(tx(L"Nada sonando", L"Nothing playing"), 64, 50, 12, 1); else { wstring w = s.titulo + (s.artista.empty() ? L"" : L" - " + s.artista); float a = p.ancho(w, 12); if (a <= 124) p.texto(w, 64, 46, 12, 1); else { a += 24; float x = 2 - fmodf((float)t * 22, a); p.texto(w, x, 46, 12); p.texto(w, x + a, 46, 12); } if (s.dura > 0) { p.marco(2, 57, 124, 5); p.caja(3, 58, (int)(122 * s.pos / s.dura), 3); } } }
      else if (id == "chatmix") { if (d.juego < 0) { p.texto(L"CHATMIX", 64, 22, 21, 1); p.texto(tx(L"Gira la rueda", L"Turn the wheel"), 64, 45, 12, 1); } else { icono(p, ic, "pad", 24, 6, 3); icono(p, ic, "chat", 24, 98, 3); p.texto(std::to_wstring(d.juego), 36, 15, 12); p.texto(std::to_wstring(d.chat), 93, 15, 12, 2); int q = 64 + (d.chat - d.juego) * 56 / 100; p.marco(2, 36, 124, 13); if (q < 64) p.caja(q, 38, 64 - q, 9); else p.caja(64, 38, q - 64, 9); p.caja(63, 32, 2, 21); p.caja(q - 2, 32, 5, 21); p.texto(q < 62 ? tx(L"JUEGO", L"GAME") : q > 66 ? L"CHAT" : tx(L"IGUAL", L"EVEN"), 64, 58, 10, 1); } }
      else if (id == "radar") { Gdiplus::Pen l(Gdiplus::Color(255, 255, 255), 1); for (int r : {30, 15}) g.DrawEllipse(&l, 32 - r, 32 - r, r * 2, r * 2); float a = (float)fmod(t * 1.5, 6.2832); for (int k = 0; k < 14; k++) { float z = a - k * .045f; for (int r = k ? 3 + k % 3 : 0; r < 30; r += k ? 2 + k / 4 : 1) p.caja((int)(32 + cosf(z) * r), (int)(32 + sinf(z) * r), 1, 1); }
        int n = std::min<int>(6, (int)d.b.size()); for (int i = 0; i < n; i++) { float z = i * 2.4f + .7f, r = 11 + (i * 7) % 15, e = fmodf(a - fmodf(z, 6.2832f) + 6.2832f, 6.2832f), v = nivelDb(d.b[i].n); int c1 = !d.b[i].m && v > .03f && e < 4 ? (e < 1.2f ? 3 : 2) : 0; if (c1) g.FillEllipse(&p.si, (int)(32 + cosf(z) * r) - c1, (int)(32 + sinf(z) * r) - c1, c1 * 2, c1 * 2); int y = 64 * (2 * i + 1) / (2 * n); if (n <= 4) icono(p, ic, d.b[i].ic, 14, 70, y - 7); p.marco(88, y - 3, 38, 7); p.caja(90, y - 1, (int)(34 * v), 3); } }
      else if (id == "vu") { static thread_local float ag[2] = {}; float me[2] = {nivelDb(d.gen), d.mudo ? 0 : nivelDb(d.mic)}; g.SetSmoothingMode(Gdiplus::SmoothingModeNone); for (int i = 0; i < 2; i++) { ag[i] += (me[i] - ag[i]) * (me[i] > ag[i] ? .45f : .12f); int x = 32 + i * 64; Gdiplus::Pen l(Gdiplus::Color(255, 255, 255), 1); p.marco(x - 31, 1, 62, 62); for (int k = 0; k <= 8; k++) { float z = (-140 + k * 12.5f) * .0174533f, r = k > 5 ? 34 : 37; g.DrawLine(&l, x + cosf(z) * r, 52 + sinf(z) * r, x + cosf(z) * 41, 52 + sinf(z) * 41); } g.DrawArc(&l, x - 41, 11, 82, 82, -140, 100); float z = (-140 + 100 * ag[i]) * .0174533f; Gdiplus::Pen gr(Gdiplus::Color(255, 255, 255), 2); g.DrawLine(&gr, (float)x, 52.f, x + cosf(z) * 33, 52 + sinf(z) * 33); p.inv = true; p.caja(x - 24, 48, 48, 13); p.inv = false; p.texto(i ? L"MIC" : tx(L"SONIDO", L"SOUND"), (float)x, 55, 10, 1); } }
      else if (id == "pc") { static thread_local double tm = -9; static thread_local int cpu = 0, ram = 0; static thread_local ULONGLONG a0 = 0, a1 = 0; if (t - tm > 1 || t < tm) { tm = t; FILETIME i, k, u; if (GetSystemTimes(&i, &k, &u)) { auto q = [](FILETIME f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }; ULONGLONG n = q(i), m2 = q(k) + q(u); if (m2 > a1 && a1) cpu = std::clamp((int)(100 - 100 * (n - a0) / (m2 - a1)), 0, 100); a0 = n; a1 = m2; } MEMORYSTATUSEX e{}; e.dwLength = sizeof e; if (GlobalMemoryStatusEx(&e)) ram = (int)e.dwMemoryLoad; }
        for (int i = 0; i < 2; i++) { int v = i ? ram : cpu, y = i * 33; p.texto(i ? L"RAM" : L"CPU", 2, (float)y + 8, 12); p.texto(std::to_wstring(v) + L"%", 126, (float)y + 8, 12, 2); p.marco(1, y + 16, 126, 11); p.caja(3, y + 18, 122 * v / 100, 7); } }
      else if (id == "estrellas") { static thread_local double ta = 0; static thread_local float f = 0; f += (float)std::clamp(t - ta, 0., .1) * (.12f + nivelDb(d.gen) * .9f); ta = t; for (int i = 0; i < 60; i++) { float z = 1 - fmodf(f + i * .6180f, 1.f), an = i * 2.39996f, r = 6 + (i * 37 % 29); float x = 64 + cosf(an) * r / (z + .04f), y = 32 + sinf(an) * r * .7f / (z + .04f); int q = z < .25f ? 3 : z < .5f ? 2 : 1; p.caja((int)x, (int)y, q, q); } }
      else if (id == "texto") { wstring w = u16(c.value("texto", "RE-SONAR")); float z = 46; while (z > 10 && p.ancho(w, z) > 122) z--; p.texto(w, 64, 32, z, 1); }
    }
  leer:
    Gdiplus::BitmapData q; Gdiplus::Rect r(0, 0, 128, 64); if (bm.LockBits(&r, Gdiplus::ImageLockModeRead, PixelFormat32bppRGB, &q) == Gdiplus::Ok) { for (int y = 0; y < 64; y++) { auto* f = (DWORD*)((BYTE*)q.Scan0 + y * q.Stride); for (int x = 0; x < 128; x++) if ((f[x] & 255) > 118) o[y * 16 + x / 8] |= 128 >> (x % 8); } bm.UnlockBits(&q); }
    return mover(o, dx, dy);
  }
  // Al girar la rueda se ve por un momento lo que cambia
  std::atomic<ULONGLONG> avT{0}; std::atomic<int> avA{0}, avB{0}; std::atomic<bool> avMix{false};
  void avisoR(bool mix, int a, int b) { avMix = mix; avA = a; avB = b; avT = GetTickCount64() + 2200; }
  Cuadro rotulo() {
    static thread_local Gdiplus::Bitmap bm(128, 64, PixelFormat32bppRGB); { Gdiplus::Graphics g(&bm); g.Clear(Gdiplus::Color(0, 0, 0)); g.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit); Pincel p{g}; int a = avA, b = avB;
      if (avMix) {   // titulo, mando a la izquierda, burbuja a la derecha, barra tramada y un triangulo que marca hacia donde va
        static const char* const MANDO[9] = {"..##.....##..", ".####...####.", "#############", "##.#######.##", "#...#####.#.#", "##.#######.##", "#############", "####.....####", ".##.......##."}; static const char* const BURB[9] = {".###########.", "#############", "###.##.##.###", "###.##.##.###", "#############", ".###########.", "..###........", "..##.........", "..#.........."};
        p.texto(L"CHATMIX", 64, 13, 21, 1); for (int y = 0; y < 9; y++) for (int x = 0; x < 13; x++) { if (MANDO[y][x] == '#') p.caja(4 + x, 28 + y, 1, 1); if (BURB[y][x] == '#') p.caja(111 + x, 28 + y, 1, 1); }
        for (int y = 0; y < 9; y++) { int l = 12 - y, r = 116 + y; for (int x = l; x < r; x++) if ((x + y) & 1) p.caja(x, 46 + y, 1, 1); } int q = 64 + (std::min(b, 100) - std::min(a, 100)) * 48 / 100; p.inv = true; for (int y = 0; y < 15; y++) p.caja(q - y - 2, 41 + y, y * 2 + 5, 1); p.inv = false; for (int y = 0; y < 13; y++) p.caja(q - y, 42 + y, y * 2 + 1, 1); }
      else { p.texto(tx(L"Volumen", L"Volume"), 4, 12, 15); p.texto(std::to_wstring(a), 124, 13, 22, 2); p.marco(4, 32, 120, 18); p.caja(7, 35, 114 * std::clamp(a, 0, 100) / 100, 12); } }
    Cuadro o{}; Gdiplus::BitmapData q; Gdiplus::Rect r(0, 0, 128, 64); if (bm.LockBits(&r, Gdiplus::ImageLockModeRead, PixelFormat32bppRGB, &q) == Gdiplus::Ok) { for (int y = 0; y < 64; y++) { auto* f = (DWORD*)((BYTE*)q.Scan0 + y * q.Stride); for (int x = 0; x < 128; x++) if ((f[x] & 255) > 118) o[y * 16 + x / 8] |= 128 >> (x % 8); } bm.UnlockBits(&q); } return o;
  }
  static Cuadro mover(const Cuadro& c, int dx, int dy) { if (!dx && !dy) return c; Cuadro o{}; for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) { int a = x - dx, b = y - dy; if (a >= 0 && a < 128 && b >= 0 && b < 64 && c[b * 16 + a / 8] >> (7 - a % 8) & 1) o[y * 16 + x / 8] |= 128 >> (x % 8); } return o; }
  static bool hayGG() { bool r = false; HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W p{}; p.dwSize = sizeof p; if (s != INVALID_HANDLE_VALUE) { if (Process32FirstW(s, &p)) do r |= !_wcsicmp(p.szExeFile, L"SteelSeriesGG.exe") || !_wcsicmp(p.szExeFile, L"SteelSeriesEngine.exe"); while (Process32NextW(s, &p)); CloseHandle(s); } return r; }
  void correr() {
    RoInitialize(RO_INIT_MULTITHREADED); Cancion can; Cuadro ultimo{}; bool puesto = false; ULONGLONG busca = 0, tCan = 0, tPrev = 0, t0 = GetTickCount64(); Caja caja; string cajaDe;
    while (!fin) {
      ULONGLONG now = GetTickCount64(); if (now < pausa) { Sleep(6); continue; } double t = (now - t0) / 1000.; json c, ic; Datos d; { std::lock_guard<std::mutex> k(m); c = cfg; ic = iconos; d = dat; } bool on = c.value("on", false), v = ver;
      if ((on || v) && (now >= busca)) { busca = now + 3000; if (hid == INVALID_HANDLE_VALUE) abrir(); estado = hid == INVALID_HANDLE_VALUE ? 0 : hayGG() ? 2 : 1; }
      bool ajena = estado == 2;   // con SteelSeries GG abierto manda GG: dos programas dibujando a la vez dejaban la pantalla revuelta
      if (!on && !v) { if (puesto) { devolver(); puesto = false; } cerrar(); estado = 0; busca = 0; Sleep(150); continue; }
      string id = c.value("cur", "mezcla"); std::vector<string> ro; if (c.value("rotar", false) && c.contains("rota") && c["rota"].is_array()) for (auto& x : c["rota"]) if (x.is_string()) ro.push_back(x); if (ro.size() > 1 && !v) id = ro[(size_t)(t / std::clamp(c.value("cada", 8), 3, 600)) % ro.size()];
      bool pideCan = id == "cancion" || v; for (auto& x : ro) pideCan |= x == "cancion"; if (pideCan && now - tCan > 1000) { tCan = now; can.leer(); } else if (can.suena && can.dura > 0) can.pos = std::min(can.dura, can.pos + .033);
      LASTINPUTINFO li{sizeof li}; GetLastInputInfo(&li); bool ido = c.value("apaga", true) && GetTickCount() - li.dwTime > 300000 && d.gen < .001f; bool cuida = c.value("mueve", true), barre = false;
      Cuadro f{}; if (!ido) f = dibujar(id, d, c, ic, can, t, 0, 0); if (now < avT) f = rotulo(); else if (cuida && !ido) { if (cajaDe != id) { cajaDe = id; caja = Caja(); } caja.mide(f); int dx, dy; orbita(now, dx, dy); caja.cabe(dx, dy, id == "imagen" ? 2 : 1); f = mover(f, dx, dy); barre = barrido(now, f); }
      if (on && !ajena && hid != INVALID_HANDLE_VALUE) { if (toca(puesto, f != ultimo, now, ult, gira, repasa)) {   /* con la rueda en marcha el aparato tiene mas que hacer: menos dibujos */ if (enviar(f)) { if (!puesto) { logf("pantalla: dibujando %s", id.c_str()); repasar(8000); } puesto = true; ultimo = f; ult = now; } else { logf("pantalla: se desconecto (%lu)", GetLastError()); cerrar(); puesto = false; estado = 0; busca = now + 2000; } } } else if (puesto && hid != INVALID_HANDLE_VALUE) { if (ajena) logf("pantalla: la suelto, SteelSeries GG esta abierto"); devolver(); puesto = false; }
      if (v) { bool todas = now - tPrev > 250; if (todas) tPrev = now; std::map<string, Cuadro> p; for (auto n = nombresP(); *n; n++) if (todas || id == *n) p[*n] = id == *n ? f : dibujar(*n, d, c, ic, can, t, 0, 0); std::lock_guard<std::mutex> k(m); for (auto& x : p) previa[x.first] = x.second; }
      bool quieta = id == "hora" || id == "texto" || ido || (id == "imagen" && img.size() < 2); Sleep(barre || now < repasa ? 33 : quieta && !v ? 200 : 33);
    }
    if (puesto) devolver(); cerrar(); RoUninitialize();
  }
};
