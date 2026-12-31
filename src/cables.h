// Mezcla propia: cada canal es un cable virtual; Re-Sonar escucha lo que suena en el y lo lleva a la salida elegida.
// Los microfonos hacen el camino contrario: del aparato fisico al cable que ven Discord y las demas apps.
#pragma once
#include "nombres.h"
#include "efectos.h"
#include <avrt.h>
#include <atomic>
#include <thread>

// DeepFilterNet 3 (MIT/Apache, Hendrik Schroter): quita el ruido con una red neuronal, en esta PC. ruido.dll sale de la carpeta ruido/
struct IA : Limpiador {
  typedef void* (*Crear)(); typedef int (*Pasar)(void*, const float*, float*, float, float); typedef void (*Borrar)(void*);
  struct Api { Crear crear = nullptr; Pasar pasar = nullptr; Borrar borrar = nullptr; }; Api api; void* o = nullptr; std::vector<float> ent, sal; float y[480]; double gasto = 0; int n0 = 0; bool mala = false;
  static Api dll() { static Api a = [] { Api a; wchar_t b[1024]; GetModuleFileNameW(0, b, 1024); wstring p = b; p.resize(p.rfind(L'\\') + 1); p += L"ruido.dll"; HMODULE m = LoadLibraryExW(p.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH); if (m) { a.crear = (Crear)(void*)GetProcAddress(m, "ruido_crear"); a.pasar = (Pasar)(void*)GetProcAddress(m, "ruido_pasar"); a.borrar = (Borrar)(void*)GetProcAddress(m, "ruido_borrar"); } if (!a.borrar) a.crear = nullptr; return a; }(); return a; }
  bool abrir() { api = dll(); o = api.crear ? api.crear() : nullptr; logf("quitar ruido: %s", o ? "listo" : api.crear ? "no arranca" : "falta ruido.dll"); return o; }
  ~IA() { if (o) api.borrar(o); }
  void pasar(const float* x, float* out, int n, float lim, float extra) override {
    if (mala) { memcpy(out, x, n * 4); return; } ent.insert(ent.end(), x, x + n); size_t k = 0; LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f);
    for (; ent.size() - k >= 480; k += 480) { QueryPerformanceCounter(&a); int r = api.pasar(o, &ent[k], y, lim, extra); QueryPerformanceCounter(&b); if (r) { mala = true; logf("quitar ruido: error %d, se apaga", r); memcpy(y, &ent[k], sizeof y); } sal.insert(sal.end(), y, y + 480);
      gasto += (b.QuadPart - a.QuadPart) * 1000. / f.QuadPart; if (++n0 == 500) { logf("quitar ruido: %.1f ms por cada 10", gasto / n0); if (gasto / n0 > 8.5) { mala = true; logf("quitar ruido: esta PC no alcanza, se apaga"); } gasto = 0; n0 = 501; } if (n0 > 501) n0 = 501; }
    ent.erase(ent.begin(), ent.begin() + k); if ((int)sal.size() < n) sal.insert(sal.begin(), n - sal.size(), 0.f); memcpy(out, sal.data(), n * 4); sal.erase(sal.begin(), sal.begin() + n); }
};
static Fx leerFx(const json& j, bool mic) {
  Fx f; f.mic = mic; if (!j.is_object()) return f; auto num = [](const json& a, float d) { return a.is_number() ? a.get<float>() : d; }; const json eq = j.value("eq", json::array()), v = j.value("v", json::object()), t = j.value("tono", json::array()), pt = j.value("pts", json::array());
  for (size_t i = 0; i < 8 && i < eq.size(); i++) f.eq[i] = std::clamp(num(eq[i], 0), -12.f, 12.f); auto q = [&](const char* k) { return v.is_object() && v.contains(k) ? std::clamp(num(v[k], 0) / 100, 0.f, 1.f) : 0.f; };
  f.graves = q("graves"); f.rev = q("rev"); f.eco = q("eco"); f.voces = q("voces"); f.ancho = q("ancho"); f.parejo = q("parejo"); if (mic) { f.graves = f.ancho = 0; f.ruido = q("ruido"); f.tecl = q("tecl"); f.puerta = q("puerta"); f.eses = q("eses"); for (size_t i = 0; i < 2 && i < t.size(); i++) f.tono[i] = std::clamp(num(t[i], 0), -1.f, 1.f); }
  f.sala = j.contains("sala") ? (int)num(j["sala"], 0) : 0; if (!mic) { string m = j.contains("modo") && j["modo"].is_string() ? j["modo"].get<string>() : ""; f.modo = m == "3d" ? 1 : m == "8d" ? 2 : 0; } if (j.contains("vel")) f.vel = num(j["vel"], 35);
  for (size_t i = 0; i < 2 && i < pt.size(); i++) if (pt[i].is_object()) { const char* K[3] = {"a", "d", "h"}; for (int k = 0; k < 3; k++) if (pt[i].contains(K[k])) f.pt[i][k] = num(pt[i][K[k]], f.pt[i][k]); } return f;
}
// Espera exacta aunque el programa este escondido (el reloj normal de Windows salta de 15 en 15 ms)
struct Reloj { HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, 0x2, TIMER_ALL_ACCESS); ~Reloj() { if (t) CloseHandle(t); } void ms(int n) { LARGE_INTEGER d; d.QuadPart = -10000LL * n; if (t && SetWaitableTimerEx(t, &d, 0, nullptr, nullptr, nullptr, 0)) WaitForSingleObject(t, 100); else Sleep(n); } };
static string leerTodo(const wstring& p) { string s; if (FILE* f = _wfopen(p.c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f))) s.append(b, k); fclose(f); } return s; }
struct Puente {
  Efectos fx; bool usaFx = true, tieneIA = false; std::thread carga; std::atomic<float> nivel{0}, retraso{0}, vivo{0}, sale{0}, saL{0}, saR{0};
  struct Toque { std::shared_ptr<std::vector<float>> p; size_t i = 0; float v = 1; }; std::mutex mt; std::vector<Toque> toques; std::shared_ptr<std::vector<float>> cruda; size_t faltan = 0; ULONGLONG tCruda = 0; std::atomic<bool> hay{false};
  void tocar(std::shared_ptr<std::vector<float>> p, float v) { std::lock_guard<std::mutex> k(mt); toques.clear(); toques.push_back({p, 0, v}); hay = true; }
  void grabar(size_t n) { std::lock_guard<std::mutex> k(mt); cruda = std::make_shared<std::vector<float>>(); cruda->reserve(n * 2 + 4000); faltan = n; hay = true; }
  std::shared_ptr<std::vector<float>> grabado() { std::lock_guard<std::mutex> k(mt); if (!cruda || faltan) return nullptr; return std::move(cruda); }
  void antes(const std::vector<float>& o, size_t n) { if (!hay) return; std::lock_guard<std::mutex> k(mt); if (faltan) { size_t q = std::min(n, faltan); if (cruda->empty()) tCruda = GetTickCount64(); cruda->insert(cruda->end(), o.begin(), o.begin() + q * 2); faltan -= q; } if (!faltan && toques.empty()) hay = false; }
  void despues(std::vector<float>& o, size_t n) { if (!hay) return; std::lock_guard<std::mutex> k(mt); for (auto& t : toques) for (size_t i = 0; i < n * 2 && t.i < t.p->size(); i++) o[i] = std::clamp(o[i] + (*t.p)[t.i++] * t.v, -1.f, 1.f); toques.erase(std::remove_if(toques.begin(), toques.end(), [](const Toque& t) { return t.i >= t.p->size(); }), toques.end()); }
  void efectos(const Fx& f) { fx.pon(f); if ((f.ruido > 0 || f.tecl > 0) && !tieneIA) { tieneIA = true; if (carga.joinable()) carga.join(); carga = std::thread([this] { auto x = std::make_unique<IA>(); if (x->abrir()) fx.ponIA(std::move(x)); }); } }
  std::thread h; std::atomic<bool> fin{false}, caido{false}, suena{false}; std::atomic<long> error{0}; long visto = 0; wstring de, a; string quienSoy;
  ~Puente() { parar(); if (carga.joinable()) carga.join(); }
  float dbDicho = 0; void parar() { fin = true; if (h.joinable()) h.join(); de.clear(); a.clear(); suena = false; }
  void iniciar(const wstring& d, const wstring& s, bool eco, const char* quien) {
    if (caido && error != visto) { visto = error; logf("%s: puente caido %08lx", quien, visto); }
    if (d == de && s == a && !caido) return;
    if (d != de || s != a) visto = 0; parar(); if (d.empty() || s.empty()) return; quienSoy = quien; if (!eco && usaFx) { json v = json::parse(leerTodo(Dir + L"\\voz.json"), nullptr, false); if (v.is_object() && v.contains(u8(d)) && v[u8(d)].is_number()) fx.sv.sabido(v[u8(d)].get<float>()); } de = d; a = s; fin = false; caido = false; if (!visto) logf("%s: puente abierto", quien); h = std::thread([this, eco] { correr(eco); });
  }
  static bool esFloat(const WAVEFORMATEX* f) { return f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE && ((const WAVEFORMATEXTENSIBLE*)f)->SubFormat.Data1 == WAVE_FORMAT_IEEE_FLOAT); }
  static void estereo(const float* p, UINT32 n, int c, bool eco, std::vector<float>& o) {
    o.resize(n * 2);
    for (UINT32 i = 0; i < n; i++, p += c) {
      float l = p[0], r = c > 1 ? p[1] : p[0];
      if (eco && c >= 6) { l += .707f * p[2]; r += .707f * p[2]; for (int k = 4; k + 1 < c; k += 2) { l += .707f * p[k]; r += .707f * p[k + 1]; } }
      o[i * 2] = l; o[i * 2 + 1] = r;
    }
  }
  // Los relojes de dos aparatos nunca son iguales: se quitan o se repiten 2 ms fundiendo, sin chasquido
  static UINT32 encoge(std::vector<float>& o, UINT32 got, UINT32 corte) { UINT32 q = got - corte; for (UINT32 i = 0; i < q; i++) { float t = (float)i / q; for (int k = 0; k < 2; k++) o[i * 2 + k] = o[i * 2 + k] * (1 - t) + o[(i + corte) * 2 + k] * t; } return q; }
  static UINT32 estira(std::vector<float>& o, UINT32 got, UINT32 corte) { UINT32 q = got + corte; o.resize(q * 2); for (UINT32 i = q; i-- > corte;) { float t = i < got ? (float)(i - corte) / (got - corte) : 1; for (int k = 0; k < 2; k++) o[i * 2 + k] = (t < 1 ? o[i * 2 + k] * (1 - t) : 0) + o[(i - corte) * 2 + k] * t; } return q; }
  // General se aplica aqui, al sonido mismo. Antes iba por el volumen de sesion de Windows y habia PC donde la barra se movia y no pasaba nada.
  // Por eso los canales tienen su propia sesion: el volumen de la otra no los toca y no se baja dos veces
  std::atomic<float> gan{1}; float gAct = -1; static constexpr GUID SUYA = {0x7d1f0a52, 0x3c0e, 0x4b8b, {0x9a, 0x51, 0x2e, 0x5c, 0x0b, 0x77, 0xd4, 0x19}};
  static void volumen(std::vector<float>& o, UINT32 n, float& de, float a) { if (de < 0) de = a; if (de == 1 && a == 1) return; for (UINT32 i = 0; i < n; i++) { float g = de + (a - de) * (i + 1) / n; o[i * 2] *= g; o[i * 2 + 1] *= g; } de = a; }
  void correr(bool eco) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED); HRESULT hr = S_OK; WAVEFORMATEX* fi = nullptr;
    {
      Com<IMMDeviceEnumerator> en; Com<IMMDevice> di, ds; Com<IAudioClient> ci, cs; Com<IAudioCaptureClient> cap; Com<IAudioRenderClient> ren; UINT32 total = 0; WAVEFORMATEX fo{};
      auto ok = [&](HRESULT r) { if (SUCCEEDED(hr)) hr = r; return SUCCEEDED(hr); };
      bool listo = ok(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) && ok(en->GetDevice(de.c_str(), &di)) && ok(en->GetDevice(a.c_str(), &ds))
        && ok(di->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&ci)) && ok(ds->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&cs)) && ok(ci->GetMixFormat(&fi)) && ok(esFloat(fi) ? S_OK : AUDCLNT_E_UNSUPPORTED_FORMAT);
      if (listo) { fo.wFormatTag = WAVE_FORMAT_IEEE_FLOAT; fo.nChannels = 2; fo.nSamplesPerSec = fi->nSamplesPerSec; fo.wBitsPerSample = 32; fo.nBlockAlign = 8; fo.nAvgBytesPerSec = fo.nSamplesPerSec * 8; }
      if (listo && !eco) {   // microfonos siempre a 48 kHz: es lo que entiende la IA de ruido
        WAVEFORMATEX q = fo; q.nSamplesPerSec = 48000; q.nAvgBytesPerSec = 48000 * 8; if (SUCCEEDED(ci->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 2000000, 0, &q, nullptr))) { *fi = q; fo = q; } else { Com<IAudioClient> c2; if (ok(di->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&c2))) ci = c2; ok(ci->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 2000000, 0, fi, nullptr)); } }
      listo = listo && SUCCEEDED(hr) && (!eco || ok(ci->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 2000000, 0, fi, nullptr))) && ok(cs->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 2000000, 0, &fo, eco ? &SUYA : nullptr))
        && ok(ci->GetService(__uuidof(IAudioCaptureClient), (void**)&cap)) && ok(cs->GetService(__uuidof(IAudioRenderClient), (void**)&ren)) && ok(cs->GetBufferSize(&total)) && ok(ci->Start());
      if (listo) {
        DWORD tarea = 0; HANDLE pro = AvSetMmThreadCharacteristicsW(L"Pro Audio", &tarea); if (!pro) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); Reloj reloj; int cortes = 0, quita = 0, pone = 0, dicho = 0; ULONGLONG cuenta = GetTickCount64();
        const UINT32 ms = fo.nSamplesPerSec / 1000, corte = ms * 2; const UINT32 holgura = ms * (eco ? 25 : 12); UINT32 base = ms * 20, tope = base + holgura; bool anda = false, callado = false; ULONGLONG ultimo = GetTickCount64(); std::vector<float> o;
        auto poner = [&](const float* p, UINT32 n) { BYTE* b; if (ok(ren->GetBuffer(n, &b))) { if (p) memcpy(b, p, n * 8); ok(ren->ReleaseBuffer(n, p ? 0 : AUDCLNT_BUFFERFLAGS_SILENT)); } };
        while (!fin && SUCCEEDED(hr)) {
          reloj.ms(anda ? 3 : 8); UINT32 n = 0; if (GetTickCount64() - cuenta > 60000) { cuenta = GetTickCount64(); if (float d = 20 * log10f(std::max(fx.sv.sube, .01f)); !eco && fx.sv.sube > 1.05f && fabsf(d - dbDicho) > 3) dbDicho = d, logf("%s: voz baja, la subo %.0f dB", quienSoy.c_str(), 20 * log10f(fx.sv.sube)); if (cortes) logf("%s: %d cortes en un minuto, colchon %d ms", quienSoy.c_str(), cortes, (int)(base / ms)); if (int z = pone - quita; abs(z) > 1 && !dicho) dicho = 1, logf("%s: su reloj va %s que el del cable, lo ajusto (%d por minuto)", quienSoy.c_str(), z > 0 ? "mas lento" : "mas rapido", abs(z)); cortes = quita = pone = 0; }
          while (!fin && ok(cap->GetNextPacketSize(&n)) && n) {
            BYTE* in; DWORD fl = 0; UINT32 got = 0; if (!ok(cap->GetBuffer(&in, &got, &fl, nullptr, nullptr))) break; if (!got) { cap->ReleaseBuffer(0); break; }
            bool mudo = fl & AUDCLNT_BUFFERFLAGS_SILENT; if (mudo) o.assign(got * 2, 0.f); else estereo((const float*)in, got, fi->nChannels, eco, o); ok(cap->ReleaseBuffer(got));
            if (!mudo) { mudo = true; for (float x : o) if (x > 1e-6f || x < -1e-6f) { mudo = false; break; } }
            if (!mudo) ultimo = GetTickCount64(); if (hay && !eco) { mudo = false; ultimo = GetTickCount64(); } if (mudo && !anda) { nivel = 0; continue; }   // sin sonido no se abre la salida: la PC puede dormir
            if (!eco) { float x = 0; for (UINT32 i = 0; i < got * 2; i++) x = std::max(x, fabsf(o[i])); if (x > vivo) vivo = x; antes(o, got); } if (usaFx) fx.pasar(o.data(), (int)got, (float)fo.nSamplesPerSec); if (!eco) despues(o, got); { float x = 0, y = 0; for (UINT32 i = 0; i < got * 2; i += 2) { x = std::max(x, fabsf(o[i])); y = std::max(y, fabsf(o[i + 1])); } nivel = std::max(x, y); if (x > sale) sale = x; if (x > saL) saL = x; if (y > saR) saR = y; } UINT32 cola = 0; if (!ok(cs->GetCurrentPadding(&cola))) break;
            if (!anda) { if (cola) { ok(cs->Reset()); cola = 0; } }
            if (cola < ms * 2) { if (anda && ++cortes % 3 == 0 && base < ms * 60) { base += ms * 10; tope = base + holgura; } poner(nullptr, base); cola += base; }   // colchon para que no se corte
            if (cola > tope && got > corte * 2) got = encoge(o, got, corte), quita++;
            else if (anda && cola < base * 3 / 5 && got > corte * 2) got = estira(o, got, corte), pone++;   // el aparato va mas lento que el cable: sin esto el colchon se vaciaba y la voz se cortaba cada par de minutos
            retraso = retraso * .95f + .05f * ((float)cola / ms + 10); if (eco) volumen(o, got, gAct, gan); if (SUCCEEDED(hr) && got <= total - cola) poner(o.data(), got);
            if (!anda && SUCCEEDED(hr)) { ok(cs->Start()); anda = true; if (callado) callado = false, logf("%s: vuelve la senal", quienSoy.c_str()); }
          }
          if (anda && GetTickCount64() - ultimo > 5000) { cs->Stop(); anda = false; if (!eco && !callado) callado = true, logf("%s: sin senal, silenciado en el aparato", quienSoy.c_str()); }
          suena = anda;
        }
        ci->Stop(); cs->Stop(); if (pro) AvRevertMmThreadCharacteristics(pro);
      }
    }
    if (fi) CoTaskMemFree(fi); suena = false; if (FAILED(hr) && !fin) { error = hr; caido = true; }
    CoUninitialize();
  }
};

struct Cables {
  static const size_t MAXC = 4;   // canales de sonido
  std::map<string, Puente> canal; Puente mic[2], oirme[2]; json cfg; HANDLE ayuda = nullptr; ULONGLONG espera = 0; int vuelta = 0; bool leido = false; json mapa; wstring diadema; string firma, probada, conAdmin; std::vector<Cambio> plan; std::set<string> sono; std::set<wstring> conFormato; std::map<wstring, bool> con96; json antes96; bool alta = true;
  void calidad(Motor& m, const wstring& id) { if (id.empty() || !m.dev(id)) return; auto i = con96.find(id); if (i != con96.end() && i->second == alta) return; con96[id] = alta; if (!antes96.is_object()) { antes96 = leer(L"formato.json"); if (!antes96.is_object()) antes96 = json::object(); } string k = u8(id);
    if (alta) { int h = salidaHz(id, 96000); if (h && h < 96000 && !antes96.contains(k)) { antes96[k] = h; escribir(L"formato.json", antes96); } } else if (antes96.contains(k) && antes96[k].is_number()) { salidaHz(id, antes96[k].get<int>()); antes96.erase(k); escribir(L"formato.json", antes96); } }

  static wstring archivo(const wchar_t* n) { return Dir + L"\\" + n; }
  static json leer(const wchar_t* n) { string s; if (FILE* f = _wfopen(archivo(n).c_str(), L"rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, f))) s.append(b, k); fclose(f); } return json::parse(s, nullptr, false); }
  void recuerdaVoz() { json v = leer(L"voz.json"); if (!v.is_object()) v = json::object(); bool c = false; for (auto& x : mic) if (x.suena && x.fx.sv.sabe) { float s = roundf(x.fx.sv.sube * 100) / 100; string k = u8(x.de); if (!v.contains(k) || !v[k].is_number() || fabsf(v[k].get<float>() / s - 1) > .15f) { v[k] = s; c = true; } } if (c) escribir(L"voz.json", v); }
  static void escribir(const wchar_t* n, const json& j) { string s = j.dump(1, ' ', false, json::error_handler_t::replace); if (FILE* f = _wfopen(archivo(n).c_str(), L"wb")) { fwrite(s.data(), 1, s.size(), f); fclose(f); } }

  // Que cable le toca a cada canal (se recuerda) y como debe verse cada uno en Windows
  void planificar(Motor& m, const std::vector<std::pair<string, string>>& mics, const std::vector<Cable>& inv) {
    json ch = json::object(); std::set<wstring> usado; json viejo = mapa.value("ch", json::object()); size_t k = 0;
    for (auto& c : m.ch) if (k++ < MAXC) { wstring id = u16(viejo.value(c.id, "")); for (auto& x : inv) if (x.id == id && !x.in && !x.g && usado.insert(id).second) ch[c.id] = u8(id); }
    k = 0; for (auto& c : m.ch) if (k++ < MAXC && !ch.contains(c.id)) for (auto& x : inv) if (!x.in && !x.g && usado.insert(x.id).second) { ch[c.id] = u8(x.id); break; }
    wstring ent[2], sal[2]; for (int i = 0; i < 2; i++) for (auto& x : inv) if (x.g == i + 1 && x.nombre.find(L"16ch") == wstring::npos) { wstring& d = x.in ? sal[i] : ent[i]; if (d.empty()) d = x.id; }
    mapa["ch"] = ch; mapa["ent"] = {u8(ent[0]), u8(ent[1])}; mapa["sal"] = {u8(sal[0]), u8(sal[1])}; escribir(L"cables.json", mapa);
    plan.clear(); for (auto& x : inv) {
      Cambio c; c.id = x.id; c.marca = MARCA[x.g]; c.ver = false; for (auto& q : m.ch) if (ch.contains(q.id) && ch[q.id] == u8(x.id)) { c.nombre = u16(q.n); c.ver = true; }
      for (size_t i = 0; i < 2 && i < mics.size(); i++) { if (x.id == sal[i]) { c.nombre = u16(mics[i].second); c.ver = true; } if (x.id == ent[i]) { c.nombre = L"Interno " + u16(mics[i].second); c.ver = true; } }
      plan.push_back(c); }
  }
  // "Arreglar audio": suelta todo y se vuelve a armar en un par de segundos
  void rearmar(Motor& m) { for (auto& c : canal) c.second.parar(); for (auto& c : mic) c.parar(); for (auto& c : oirme) c.parar(); firma = probada = conAdmin = ""; espera = 0; sono.clear(); m.cab.clear(); m.micv.clear(); refrescar(m); logf("arreglar audio: todo de nuevo"); }
  void refrescar(Motor& m) { m.ses.clear(); m.devs.clear(); m.dirty = true; m.scan(); }
  // Nombres y cables al dia. Primero sin permisos; si Windows no deja, con la tarea que crea el instalador; y si no esta instalado, pidiendo permiso
  bool ordenar(Motor& m, const std::vector<std::pair<string, string>>& mics) {
    if (!leido) { leido = true; mapa = leer(L"cables.json"); if (!mapa.is_object()) mapa = json::object(); }
    if (ayuda) { if (WaitForSingleObject(ayuda, 0) != WAIT_OBJECT_0) return false; CloseHandle(ayuda); ayuda = nullptr; espera = GetTickCount64(); }
    if (espera) { if (GetTickCount64() < espera) return false; espera = 0; if (!diferencias(plan, inventario(), true).empty() && diferencias(plan, inventario(), false).empty()) { mapa["sinmarca"] = true; escribir(L"cables.json", mapa); logf("nombres: Windows no deja cambiar el texto entre parentesis"); } refrescar(m); }
    string f; for (auto& c : m.ch) f += c.id + "=" + c.n + "|"; for (auto& x : mics) f += x.first + "=" + x.second + "|"; int n = 0; for (auto& d : m.devs) n += d.second.vb; f += std::to_string(n);
    if (f != firma) { firma = f; return true; } if (f == probada) return true; probada = f;   // un segundo sin cambios: ya termino de escribir el nombre
    auto inv = inventario(); if (inv.empty()) { logf("cables: no hay ninguno instalado"); return true; } planificar(m, mics, inv); bool marcas = !mapa.value("sinmarca", false); auto d = diferencias(plan, inv, marcas); if (d.empty()) return true;
    aplicar(d, false); refrescar(m); d = diferencias(plan, inventario(), marcas); if (d.empty()) return true;
    string q = aJson(d).dump(-1, ' ', false, json::error_handler_t::replace); if (q == conAdmin) return true; conAdmin = q; escribir(L"nombres.json", aJson(d));
    if (tarea()) { espera = GetTickCount64() + 3000; return false; }
    wchar_t b[1024]; GetModuleFileNameW(0, b, 1024); SHELLEXECUTEINFOW x{}; x.cbSize = sizeof x; x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; x.lpVerb = L"runas"; x.lpFile = b; x.lpParameters = L"--nombres"; x.nShow = SW_HIDE;
    if (ShellExecuteExW(&x)) { ayuda = x.hProcess; return false; } logf("nombres: permiso no concedido"); return true;
  }
  static bool tarea() {
    wchar_t s[MAX_PATH]; GetSystemDirectoryW(s, MAX_PATH); wstring e = wstring(s) + L"\\schtasks.exe", c = L"\"" + e + L"\" /run /tn \"Re-Sonar nombres\""; STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION p{};
    if (!CreateProcessW(e.c_str(), &c[0], 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si, &p)) return false; DWORD r = 1; if (WaitForSingleObject(p.hProcess, 5000) == WAIT_OBJECT_0) GetExitCodeProcess(p.hProcess, &r); CloseHandle(p.hThread); CloseHandle(p.hProcess); return r == 0;
  }
  // El perfil del audifono por el que sale el canal se suma a su ecualizador
  std::map<string, wstring> salDe;
  static void audifono(const json& c, const wstring& dev, Fx& f) {
    const json a = c.value("aud", json()); if (!a.is_object() || !a.contains("p") || !a["p"].is_array()) return; string id = a.contains("pre") && a["pre"].is_string() ? a["pre"].get<string>() : "", k = u8(dev); if (a.contains("dev") && a["dev"].is_object() && a["dev"].contains(k) && a["dev"][k].is_string()) id = a["dev"][k].get<string>(); if (id.empty()) return;
    for (auto& p : a["p"]) if (p.is_object() && p.value("id", "") == id && p.contains("eq") && p["eq"].is_array()) for (size_t i = 0; i < 8 && i < p["eq"].size(); i++) if (p["eq"][i].is_number()) f.eq[i] = std::clamp(f.eq[i] + std::clamp(p["eq"][i].get<float>(), -12.f, 12.f), -18.f, 18.f);
  }
  // Lo que se mueve en la ventana llega aqui al momento
  json forz[2];   // efecto puesto con una tecla: manda sobre el del microfono, pero la limpieza no baja
  json fxMic(size_t i, const json& m) const { json f = m.value("fx", json()); if (!forz[i].is_object()) return f; json g = forz[i]; auto num = [](const json& a, const char* k) { return a.is_object() && a.contains("v") && a["v"].is_object() && a["v"].contains(k) && a["v"][k].is_number() ? a["v"][k].get<float>() : 0.f; }; if (!g.contains("v") || !g["v"].is_object()) g["v"] = json::object(); g["v"]["ruido"] = std::max(num(f, "ruido"), num(g, "ruido")); return g; }
  void forzar(size_t i, const json& f) { forz[i] = f; const json m = cfg.is_object() ? cfg.value("mics", json::array()) : json::array(); if (i < m.size() && m[i].is_object()) mic[i].efectos(leerFx(fxMic(i, m[i]), true)); }
  void efectos(const json& c) {
    cfg = c; const json a = c.value("ch", json::array()), m = c.value("mics", json::array()); for (auto& x : a) if (x.is_object()) { auto i = canal.find(x.value("id", "")); if (i != canal.end()) { Fx f = leerFx(x.value("fx", json()), false); auto d = salDe.find(i->first); audifono(c, d != salDe.end() ? d->second : diadema, f); i->second.efectos(f); } }
    for (size_t i = 0; i < 2 && i < m.size(); i++) if (m[i].is_object()) mic[i].efectos(leerFx(fxMic(i, m[i]), true));
  }
  // Una vez por segundo
  void paso(Motor& m, const std::vector<std::pair<string, string>>& mics) {
    if (++vuelta < 2 || !ordenar(m, mics) || !mapa.contains("ch")) return;
    for (const char* k : {"ent", "sal", "ch"}) for (auto& x : mapa[k]) if (x.is_string() && !x.get<string>().empty()) { wstring id = u16(x.get<string>()); if (m.dev(id) && conFormato.insert(id).second) formato48(id); }
    auto fisico = [&](const wstring& id) { Dev* d = m.dev(id); return d && !d->in && !d->virt; }; auto pleno = [&](Dev* d) { m.devVol(d, 1); if (d->vol) d->vol->SetMute(FALSE, nullptr); };
    wstring s = u16(m.salida); if (!fisico(s)) { s.clear(); if (fisico(diadema)) s = diadema; for (auto& p : m.devs) if (p.second.def && fisico(p.first)) s = p.first; if (s.empty()) for (auto& p : m.devs) if (fisico(p.first)) { s = p.first; break; } } diadema = s;
    std::map<string, wstring> cab, mm, sd; for (auto& c : m.ch) sd[c.id] = fisico(u16(c.dev)) ? u16(c.dev) : diadema; for (auto& x : sd) calidad(m, x.second); if (sd != salDe) { salDe = sd; if (cfg.is_object()) efectos(cfg); } for (auto& c : m.ch) { wstring id = u16(mapa["ch"].value(c.id, "")); Dev* d = m.dev(id); if (!d) continue; cab[c.id] = id; bool nuevo = !canal.count(c.id); auto& p = canal[c.id]; if (nuevo && cfg.is_object()) efectos(cfg); if (p.de != id) pleno(d); p.iniciar(id, fisico(u16(c.dev)) ? u16(c.dev) : diadema, true, c.n.c_str()); if (p.suena && sono.insert(c.id).second) logf("%s: pasa sonido", c.n.c_str()); }
    for (auto i = canal.begin(); i != canal.end();) if (!cab.count(i->first)) i = canal.erase(i); else ++i;
    for (size_t i = 0; i < 2; i++) {
      Dev *f = i < mics.size() ? m.dev(u16(mics[i].first)) : nullptr, *e = m.dev(u16(mapa["ent"][i].get<string>())), *v = m.dev(u16(mapa["sal"][i].get<string>())); bool va = f && f->in && !f->virt && e && v;
      if (va) { mm[u8(f->id)] = v->id; if (mic[i].de != f->id) { pleno(e); pleno(v); } } mic[i].iniciar(va ? f->id : L"", va ? e->id : L"", false, va ? mics[i].second.c_str() : ""); { const json mj = cfg.is_object() ? cfg.value("mics", json::array()) : json::array(); bool oir = va && i < mj.size() && mj[i].is_object() && mj[i].contains("oir") && mj[i]["oir"] == true; oirme[i].usaFx = false; oirme[i].iniciar(oir ? v->id : L"", oir ? diadema : L"", false, "escucharme"); } if (va && mic[i].suena && sono.insert("mic" + std::to_string(i)).second) logf("%s: pasa sonido", mics[i].second.c_str());
    }
    if (cab != m.cab || mm != m.micv) { m.cab = cab; m.micv = mm; m.dirty = true; logf("cables: %d canales, %d microfonos, salida %s", (int)cab.size(), (int)mm.size(), m.dev(diadema) ? u8(m.dev(diadema)->name).c_str() : "ninguna"); }
  }
  // Al salir, el sonido de las apps vuelve a Windows
  void parar(Motor& m) { bool habia = !m.cab.empty() || !m.micv.empty(); m.cab.clear(); m.micv.clear(); if (habia) m.resetRoutes(); for (auto& c : canal) c.second.fin = true; for (auto& c : mic) c.fin = true; canal.clear(); for (auto& c : mic) c.parar(); for (auto& c : oirme) c.parar(); }
};
