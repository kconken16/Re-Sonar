// Cables virtuales: reconocerlos, ponerles el nombre de cada canal y ocultar los que sobran.
// En Windows se ven como "Media (Re-Sonar Virtual Cable)".
#pragma once
#include "motor.h"

static const PROPERTYKEY kMarca = {{0xb3f8fa53, 0x0004, 0x438e, {0x90, 0x03, 0x51, 0xa4, 0x6e, 0x13, 0x9b, 0xfc}}, 6};   // lo que Windows muestra entre parentesis
// La marca lleva espacios al final, que no se ven, para saber de que driver es cada cable cuando ya tiene nuestro nombre
static const wchar_t* MARCA[3] = {L"Re-Sonar Virtual Cable", L"Re-Sonar Virtual Cable ", L"Re-Sonar Virtual Cable  "};
static const wchar_t* VIEJA[3] = {L"Bulla Virtual Cable", L"Bulla Virtual Cable ", L"Bulla Virtual Cable  "};   // antes de la 0.9.0
static const wchar_t* DRIVER[3] = {L"VB-Audio Voicemeeter VAIO", L"VB-Audio Virtual Cable", L"VB-Audio Hi-Fi Cable"};
static int grupoDe(const wstring& m) { if (m.find(L"VB-Audio Voicemeeter") != wstring::npos) return 0; for (int i = 1; i < 3; i++) if (m.find(DRIVER[i]) != wstring::npos) return i; for (int i = 0; i < 3; i++) if (m == MARCA[i] || m == VIEJA[i]) return i; return -1; }

struct Cable { wstring id, nombre, marca; bool in = false, activo = false; int g = 0; };
struct Cambio { wstring id, nombre, marca; bool ver = true; };   // nombre o marca vacios: no tocar
static wstring propiedad(IMMDevice* d, const PROPERTYKEY& k) {
  Com<IPropertyStore> s; wstring r; if (FAILED(d->OpenPropertyStore(STGM_READ, &s))) return r; PROPVARIANT p; PropVariantInit(&p);
  if (SUCCEEDED(s->GetValue(k, &p)) && p.vt == VT_LPWSTR && p.pwszVal) r = p.pwszVal; PropVariantClear(&p); return r;
}
static std::vector<Cable> inventario() {
  std::vector<Cable> r; Com<IMMDeviceEnumerator> en; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en))) return r;
  for (int f = 0; f < 2; f++) {
    Com<IMMDeviceCollection> col; if (FAILED(en->EnumAudioEndpoints(f ? eCapture : eRender, DEVICE_STATE_ACTIVE | DEVICE_STATE_DISABLED, &col))) continue; UINT n = 0; col->GetCount(&n);
    for (UINT i = 0; i < n; i++) {
      Com<IMMDevice> d; if (FAILED(col->Item(i, &d))) continue; Cable c; c.marca = propiedad(d.p, PKEY_DeviceInterface_FriendlyName); c.g = grupoDe(c.marca); if (c.g < 0) continue;
      LPWSTR s = nullptr; if (FAILED(d->GetId(&s))) continue; c.id = s; CoTaskMemFree(s); DWORD st = 0; d->GetState(&st); c.activo = st == DEVICE_STATE_ACTIVE; c.in = f; c.nombre = propiedad(d.p, PKEY_Device_DeviceDesc); r.push_back(c);
    }
  }
  std::sort(r.begin(), r.end(), [](const Cable& a, const Cable& b) { return a.id < b.id; }); return r;
}
// Lo que de verdad falta por cambiar
static std::vector<Cambio> diferencias(const std::vector<Cambio>& plan, const std::vector<Cable>& inv, bool marcas) {
  std::vector<Cambio> r; for (auto& c : plan) for (auto& x : inv) if (x.id == c.id) {
    Cambio k = c; if (k.nombre == x.nombre) k.nombre.clear(); if (!marcas || k.marca == x.marca) k.marca.clear(); if (k.ver != x.activo || !k.nombre.empty() || !k.marca.empty()) r.push_back(k); } return r;
}
static bool enRegistro(const wstring& id, const PROPERTYKEY& k, const wstring& v) {   // solo con administrador: el almacen de Windows no siempre deja cambiar la marca
  HANDLE t; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return false;
  for (const wchar_t* n : {L"SeRestorePrivilege", L"SeBackupPrivilege"}) { TOKEN_PRIVILEGES p{}; p.PrivilegeCount = 1; p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED; if (LookupPrivilegeValueW(0, n, &p.Privileges[0].Luid)) AdjustTokenPrivileges(t, FALSE, &p, 0, 0, 0); } CloseHandle(t);
  size_t i = id.rfind(L'{'); if (i == wstring::npos) return false; bool in = id.rfind(L"{0.0.1.", 0) == 0; wchar_t g[64]; StringFromGUID2(k.fmtid, g, 64); for (wchar_t* q = g; *q; q++) *q = towlower(*q);
  wstring ruta = wstring(L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\MMDevices\\Audio\\") + (in ? L"Capture\\" : L"Render\\") + id.substr(i) + L"\\Properties", valor = wstring(g) + L"," + std::to_wstring(k.pid);
  HKEY h; DWORD d = 0; if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, ruta.c_str(), 0, 0, REG_OPTION_BACKUP_RESTORE, KEY_SET_VALUE | KEY_WOW64_64KEY, 0, &h, &d)) return false; LONG r = RegSetValueExW(h, valor.c_str(), 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)(v.size() + 1) * 2); RegCloseKey(h); return r == 0;
}
static void aplicar(const std::vector<Cambio>& plan, bool admin) {
  static const CLSID CL = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}}; static const IID II = {0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};
  Com<IMMDeviceEnumerator> en; Com<IUnknown> pol; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) || FAILED(CoCreateInstance(CL, nullptr, CLSCTX_ALL, II, (void**)&pol))) { logf("nombres: Windows no da acceso"); return; }
  typedef HRESULT(STDMETHODCALLTYPE * Ver)(void*, PCWSTR, INT); typedef HRESULT(STDMETHODCALLTYPE * Pon)(void*, PCWSTR, BOOL, const PROPERTYKEY&, PROPVARIANT*); void** v = *(void***)pol.p;
  for (auto& c : plan) {
    Com<IMMDevice> d; if (FAILED(en->GetDevice(c.id.c_str(), &d)) || grupoDe(propiedad(d.p, PKEY_DeviceInterface_FriendlyName)) < 0) continue;   // solo cables nuestros
    DWORD st = 0; d->GetState(&st); HRESULT hv = S_OK, h[2] = {S_OK, S_OK}; wstring antes = propiedad(d.p, PKEY_Device_DeviceDesc); if (c.ver != (st == DEVICE_STATE_ACTIVE)) hv = ((Ver)v[14])(pol.p, c.id.c_str(), c.ver);
    for (int i = 0; i < 2; i++) {
      const wstring& t = i ? c.marca : c.nombre; if (t.empty()) continue; const PROPERTYKEY& k = i ? kMarca : PKEY_Device_DeviceDesc, &leer = i ? PKEY_DeviceInterface_FriendlyName : PKEY_Device_DeviceDesc; auto esta = [&] { return propiedad(d.p, leer) == t; };
      PROPVARIANT p; PropVariantInit(&p); p.vt = VT_LPWSTR; p.pwszVal = const_cast<LPWSTR>(t.c_str()); h[i] = ((Pon)v[12])(pol.p, c.id.c_str(), FALSE, k, &p);
      if (!esta()) { Com<IPropertyStore> s; h[i] = d->OpenPropertyStore(STGM_READWRITE, &s); if (SUCCEEDED(h[i])) { h[i] = s->SetValue(k, p); if (SUCCEEDED(h[i])) h[i] = s->Commit(); } }
      if (!esta() && admin) h[i] = enRegistro(c.id, k, t) ? S_FALSE : E_ACCESSDENIED;
    }
    logf("nombres%s: %s -> %s%s (%08lx %08lx %08lx)", admin ? " admin" : "", u8(antes).c_str(), c.nombre.empty() ? "igual" : u8(c.nombre).c_str(), c.ver ? "" : " oculto", hv, h[0], h[1]);
  }
}
// VB-CABLE trae un bufer de 7168 muestras (unos 70 ms de espera). Es el mismo valor que cambia su panel oficial; vale desde el proximo arranque.
// 2304 = 3 x 768: el minimo que pide VB-Audio (3 veces el bloque de Windows, 480) y margen. Si alguien ya puso uno menor, se respeta. Devuelve si cambio algo
static bool cableRapido() {
  bool cambio = false; const wchar_t* V = L"VBAudioCableWDM_Latency"; for (const wchar_t* k : {L"SOFTWARE\\VB-Audio\\Cable", L"SYSTEM\\CurrentControlSet\\Services\\VB-Cable"}) for (REGSAM vista : {KEY_WOW64_64KEY, KEY_WOW64_32KEY}) {
    HKEY h; if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, k, 0, 0, 0, KEY_QUERY_VALUE | KEY_SET_VALUE | vista, 0, &h, 0)) continue; DWORD x = 0, n = 4, t = 0; bool hay = !RegQueryValueExW(h, V, 0, &t, (BYTE*)&x, &n) && t == REG_DWORD;
    if (!hay || x > 2304 || x < 384) { x = 2304; if (!RegSetValueExW(h, V, 0, REG_DWORD, (const BYTE*)&x, 4)) cambio = true; } RegCloseKey(h); }
  logf("bufer del cable: %s", cambio ? "puesto a 2304, vale al reiniciar" : "ya estaba"); return cambio;
}
// Salida a 96 kHz y 24 bits si el aparato fisico lo admite. Devuelve lo que tenia antes para poder dejarlo igual
static int salidaHz(const wstring& id, int quiero) {
  static const CLSID CL = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}}; static const IID II = {0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};
  Com<IMMDeviceEnumerator> en; Com<IMMDevice> d; Com<IUnknown> pol; Com<IAudioClient> c; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) || FAILED(en->GetDevice(id.c_str(), &d)) || grupoDe(propiedad(d.p, PKEY_DeviceInterface_FriendlyName)) >= 0 || FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&c)) || FAILED(CoCreateInstance(CL, nullptr, CLSCTX_ALL, II, (void**)&pol))) return 0;
  typedef HRESULT(STDMETHODCALLTYPE * Lee)(void*, PCWSTR, INT, WAVEFORMATEX**); typedef HRESULT(STDMETHODCALLTYPE * Pone)(void*, PCWSTR, WAVEFORMATEX*, WAVEFORMATEX*); void** v = *(void***)pol.p; string n = u8(propiedad(d.p, PKEY_Device_FriendlyName));
  WAVEFORMATEX* f = nullptr; if (FAILED(((Lee)v[4])(pol.p, id.c_str(), FALSE, &f)) || !f) return 0; int hz = f->nSamplesPerSec, ca = f->nChannels; CoTaskMemFree(f); if (hz == quiero || ca != 2 || (quiero == 96000 && hz > 96000)) { logf("salida: %s ya estaba a %d Hz, %d canales", n.c_str(), hz, ca); return hz; }
  for (int k = 0; k < 3; k++) { int bits = k == 2 ? 16 : 24, cont = k == 0 ? 32 : bits; WAVEFORMATEXTENSIBLE w{}; w.Format = {WAVE_FORMAT_EXTENSIBLE, 2, (DWORD)quiero, (DWORD)(quiero * cont / 4), (WORD)(cont / 4), (WORD)cont, 22}; w.Samples.wValidBitsPerSample = (WORD)bits; w.dwChannelMask = 3; w.SubFormat = {1, 0, 0x10, {0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71}};
    if (c->IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE, &w.Format, nullptr) != S_OK) continue; WAVEFORMATEXTENSIBLE m = w; m.Format.wBitsPerSample = 32; m.Format.nBlockAlign = 8; m.Format.nAvgBytesPerSec = quiero * 8; m.Samples.wValidBitsPerSample = 32; m.SubFormat.Data1 = 3; HRESULT h = ((Pone)v[6])(pol.p, id.c_str(), &w.Format, &m.Format); logf("salida: %s de %d a %d Hz, %d bits (%08lx)", n.c_str(), hz, quiero, bits, h); if (SUCCEEDED(h)) return hz; }
  logf("salida: %s no admite %d Hz, sigue en %d", n.c_str(), quiero, hz); return hz;
}
// Los dos lados de un cable a 48 kHz y estereo: si no, cada uno convierte por su cuenta, tarda mas y algunas apps lo oyen a pedazos
static void formato48(const wstring& id) {
  static const CLSID CL = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}}; static const IID II = {0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};
  Com<IMMDeviceEnumerator> en; Com<IMMDevice> d; Com<IUnknown> pol; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) || FAILED(en->GetDevice(id.c_str(), &d)) || grupoDe(propiedad(d.p, PKEY_DeviceInterface_FriendlyName)) < 0 || FAILED(CoCreateInstance(CL, nullptr, CLSCTX_ALL, II, (void**)&pol))) return;
  typedef HRESULT(STDMETHODCALLTYPE * Lee)(void*, PCWSTR, INT, WAVEFORMATEX**); typedef HRESULT(STDMETHODCALLTYPE * Pone)(void*, PCWSTR, WAVEFORMATEX*, WAVEFORMATEX*); void** v = *(void***)pol.p; string n = u8(propiedad(d.p, PKEY_Device_DeviceDesc));
  WAVEFORMATEX* f = nullptr; HRESULT h = ((Lee)v[4])(pol.p, id.c_str(), FALSE, &f); if (FAILED(h) || !f) { logf("formato: %s no se pudo leer %08lx", n.c_str(), h); return; } int hz = f->nSamplesPerSec, ca = f->nChannels, bi = f->wBitsPerSample; CoTaskMemFree(f); if (hz == 48000 && ca == 2) { logf("formato: %s %d Hz, %d canales, %d bits", n.c_str(), hz, ca, bi); return; }
  auto hacer = [](int bits, bool fl) { WAVEFORMATEXTENSIBLE w{}; w.Format = {WAVE_FORMAT_EXTENSIBLE, 2, 48000, (DWORD)(48000 * bits / 4), (WORD)(bits / 4), (WORD)bits, 22}; w.Samples.wValidBitsPerSample = (WORD)bits; w.dwChannelMask = 3; w.SubFormat = {fl ? 3ul : 1ul, 0, 0x10, {0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71}}; return w; };
  for (int b : {bi == 16 ? 16 : 24, 16, 24}) { auto x = hacer(b, false), m = hacer(32, true); h = ((Pone)v[6])(pol.p, id.c_str(), &x.Format, &m.Format); if (SUCCEEDED(h)) break; }
  logf("formato: %s estaba a %d Hz, %d canales, %d bits; puesto a 48000 (%08lx)", n.c_str(), hz, ca, bi, h);
}
static json aJson(const std::vector<Cambio>& p) { json r = json::array(); for (auto& c : p) r.push_back({{"id", u8(c.id)}, {"n", u8(c.nombre)}, {"m", u8(c.marca)}, {"v", c.ver}}); return r; }
static std::vector<Cambio> deJson(const json& j) { std::vector<Cambio> r; if (j.is_array()) for (auto& x : j) if (x.is_object()) { Cambio c; c.id = u16(x.value("id", "")); c.nombre = u16(x.value("n", "")).substr(0, 64); c.marca = u16(x.value("m", "")); if (!c.marca.empty() && grupoDe(c.marca) < 0) c.marca.clear(); c.ver = x.value("v", true); r.push_back(c); } return r; }
static std::vector<Cambio> planOriginal() {
  std::vector<Cambio> r; int n[2] = {}; for (auto& x : inventario()) { Cambio c; c.id = x.id; c.marca = DRIVER[x.g]; if (!x.g) c.nombre = (x.in ? L"Voicemeeter Out " : L"Voicemeeter In ") + std::to_wstring(++n[x.in]); else if (x.nombre.find(L"16ch") == wstring::npos) c.nombre = wstring(x.g == 1 ? L"CABLE " : L"Hi-Fi Cable ") + (x.in ? L"Output" : L"Input"); r.push_back(c); } return r;
}
