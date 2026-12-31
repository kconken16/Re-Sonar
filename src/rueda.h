// GameDAC Gen 2 y Arctis Nova Pro: rueda (ChatMix) y ajustes propios del aparato: sidetone, microfono, ganancia, pantalla.
// Protocolo documentado por OpenChatMix, arctis-omni-linux, nova-chatmix y Arctis-Sound-Manager. 06 = se lo mandamos, 07 = nos avisa
#pragma once
#include "dac.h"

struct Rueda {
  // Ordenes comprobadas por otros proyectos en el GameDAC con cable. No mandar ninguna fuera de esta lista: el aparato se traba con las que no conoce.
  enum : BYTE { LEE = 0x20, GAN = 0x27, MIC = 0x37, LAT = 0x39, TRAS = 0x43, MEZ = 0x49, LEEP = 0x80, APAG = 0x83, BRI = 0x85, ICO = 0x8D };
  std::atomic<bool> fin{false}, mix{false}, usa{false}, hay{false}, gg{false}; std::atomic<int> vol{-1}, juego{100}, chat{100}, cam{0}; std::atomic<ULONGLONG> tVol{0}, tMix{0}; std::thread h;
  std::atomic<int> lat{-1}, mic{-1}, gan{-1}, tras{-1}, bri{-1}, apag{-1}, modo{-1};   // -1: el DAC no lo ha dicho
  std::atomic<int> baseJ{-1}, baseC{-1};   // donde dejo la rueda la vez pasada: el DAC lo recuerda, pero no se baja un canal sin que la gires hoy
  std::atomic<float> pos{0};   // -100: todo hacia lo demas; 100: todo hacia el canal elegido
  void ponMix(float x) { pos = x = std::clamp(x, -100.f, 100.f); juego = (int)lroundf(x > 0 ? 100 - x : 100); chat = (int)lroundf(x < 0 ? 100 + x : 100); cam++; }
  // La barra de la pantalla y la rueda mueven lo mismo. El DAC no se entera del mouse, asi que al girar se sigue desde donde estaba la barra, en proporcion, y siempre se llega a las dos puntas
  void gira(int j, int c) { int de = baseJ < 0 ? 1000 : baseC - baseJ, a = c - j; baseJ = j; baseC = c; if (de == 1000) return ponMix((float)a); if (a == de) return; float u = (pos + 100) / 2, d = (de + 100) / 2.f, h = (a + 100) / 2.f; u = h > d ? u + (100 - u) * (h - d) / std::max(1.f, 100 - d) : u * h / std::max(1.f, d); ponMix(u * 2 - 100); }
  void centra() { ponMix(0); logf("dac: ChatMix al centro"); }
  std::mutex mq; std::vector<std::vector<BYTE>> cola; bool resp = false;
  void arrancar() { h = std::thread([this] { correr(); }); }
  void parar() { fin = true; if (h.joinable()) h.join(); }
  static int aPor(int at) { return (int)lroundf(100.f * (56 - std::clamp(at, 0, 56)) / 56); }
  struct Aj { const char* k; BYTE op; int a, b; std::atomic<int> Rueda::*v; };
  static const std::array<Aj, 6>& lista() { static const std::array<Aj, 6> L = {{{"lat", LAT, 0, 3, &Rueda::lat}, {"mic", MIC, 1, 10, &Rueda::mic}, {"gan", GAN, 1, 2, &Rueda::gan}, {"tras", TRAS, 1, 2, &Rueda::tras}, {"bri", BRI, 1, 10, &Rueda::bri}, {"apag", APAG, 0, 6, &Rueda::apag}}}; return L; }
  void pone(std::atomic<int>& x, int v, int a, int b) { if (v >= a && v <= b && x != v) { x = v; cam++; } }
  void encola(std::vector<BYTE> d) { std::lock_guard<std::mutex> k(mq); for (auto i = cola.begin(); i != cola.end(); ++i) if ((*i)[1] == d[1]) { cola.erase(i); break; } cola.push_back(std::move(d)); }
  // Desde la interfaz. Despues de mandar se vuelve a leer: lo que se ve es lo que el DAC dice que tiene
  void pon(const string& k, int v) { if (!hay) return; for (auto& x : lista()) if (k == x.k && v >= x.a && v <= x.b) { encola({6, x.op, (BYTE)v}); encola({6, x.op == BRI || x.op == APAG ? (BYTE)LEEP : (BYTE)LEE}); this->*x.v = v; cam++; logf("dac: %s %d", x.k, v); } }
  json estado() { return {{"t", "dacs"}, {"hay", (bool)hay}, {"gg", (bool)gg}, {"lat", (int)lat}, {"mic", (int)mic}, {"gan", (int)gan}, {"tras", (int)tras}, {"bri", (int)bri}, {"apag", (int)apag}, {"modo", (int)modo}, {"vol", (int)vol}, {"j", (int)juego}, {"c", (int)chat}}; }
  bool pendiente(BYTE op) { std::lock_guard<std::mutex> k(mq); for (auto& c : cola) if (c[1] == op) return true; return false; }
  bool entender(const BYTE* b, int n) {
    if (n < 4) return false; ULONGLONG t = GetTickCount64(); if (b[0] == 7) resp = true;   // si avisa es que esta vivo
    if (b[0] == 7 && b[1] == 0x25) { vol = aPor(b[2]); modo = 0; tVol = t; Dac::gira = t; cam++; return true; }
    if (b[0] == 7 && b[1] == 0x45) { if (b[2] > 100 || b[3] > 100) return false; gira(b[2], b[3]); modo = 1; tMix = t; Dac::gira = t; cam++; return true; }
    if (b[0] == 7) { for (auto& x : lista()) if (b[1] == x.op) { pone(this->*x.v, b[2], x.a, x.b); return true; } return false; }
    if (b[0] == 6 && b[1] == LEE && n >= 19) {
      resp = true; if (b[3] <= 56 && vol != aPor(b[3])) { vol = aPor(b[3]); cam++; } if (!pendiente(GAN)) pone(gan, b[4], 1, 2); if (!pendiente(MIC)) pone(mic, b[17], 1, 10); if (!pendiente(LAT)) pone(lat, b[18], 0, 3);
      if (n >= 22) { if (!pendiente(TRAS)) pone(tras, b[19], 1, 2); if (mix && b[20] <= 100 && b[21] <= 100 && std::max(b[20], b[21]) == 100 && b[19] >= 1 && b[19] <= 2 && (baseJ != b[20] || baseC != b[21])) { bool ini = baseJ < 0; if (!ini) gira(b[20], b[21]); else baseJ = b[20], baseC = b[21]; if (!ini) {} else if (std::min(b[20], b[21]) < 100) logf("dac: el ChatMix estaba en %d/%d, empiezo al centro", b[20], b[21]); } } return true;
    }
    if (b[0] == 6 && b[1] == LEEP) { if (!pendiente(APAG)) pone(apag, b[2], 0, 6); if (!pendiente(BRI)) pone(bri, b[3], 1, 10); return true; } return false;
  }
  struct Lado { HANDLE f = INVALID_HANDLE_VALUE; OVERLAPPED o{}; BYTE b[256]{}; bool espera = false, manda = false; int in = 0, out = 0; };
  static bool escribe(Lado& l, const std::vector<BYTE>& d) { std::vector<BYTE> r(std::max(l.out, 64)); std::copy(d.begin(), d.end(), r.begin()); OVERLAPPED o{}; o.hEvent = CreateEventW(0, TRUE, FALSE, 0); DWORD n = 0; bool ok = WriteFile(l.f, r.data(), (DWORD)l.out, &n, &o) || (GetLastError() == ERROR_IO_PENDING && WaitForSingleObject(o.hEvent, 300) == WAIT_OBJECT_0 && GetOverlappedResult(l.f, &o, &n, FALSE)); if (!ok) CancelIoEx(l.f, &o), GetOverlappedResult(l.f, &o, &n, TRUE); CloseHandle(o.hEvent); return ok; }
  // Las ordenes van por la misma via que la pantalla (FFC0); los avisos pueden llegar por cualquiera
  static bool manda(std::vector<std::unique_ptr<Lado>>& v, const std::vector<BYTE>& d) { if (d.size() > 1 && d[1] != LEE && d[1] != LEEP) Dac::repasar(4000); std::lock_guard<std::mutex> cerrojo(Dac::usb); for (auto& l : v) if (l->manda) return escribe(*l, d); return false; }
  static void abrir(std::vector<std::unique_ptr<Lado>>& v) {
    GUID g; HidD_GetHidGuid(&g); HDEVINFO d = SetupDiGetClassDevsW(&g, 0, 0, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE); if (d == INVALID_HANDLE_VALUE) return; SP_DEVICE_INTERFACE_DATA i{}; i.cbSize = sizeof i;
    for (DWORD k = 0; SetupDiEnumDeviceInterfaces(d, 0, &g, k, &i); k++) {
      DWORD n = 0; SetupDiGetDeviceInterfaceDetailW(d, &i, 0, 0, &n, 0); if (!n) continue; std::vector<BYTE> b(n + 8); auto* q = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)b.data(); q->cbSize = sizeof *q; if (!SetupDiGetDeviceInterfaceDetailW(d, &i, q, n, 0, 0)) continue; wstring p = q->DevicePath; for (auto& c : p) c = towlower(c);
      if (p.find(L"mi_04") == wstring::npos || !Motor::esDac(L"", p)) continue;
      auto l = std::make_unique<Lado>(); l->f = CreateFileW(q->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, 0); if (l->f == INVALID_HANDLE_VALUE) continue;
      HIDP_CAPS c{}; PHIDP_PREPARSED_DATA pd; if (HidD_GetPreparsedData(l->f, &pd)) { HidP_GetCaps(pd, &c); HidD_FreePreparsedData(pd); } l->in = c.InputReportByteLength >= 5 && c.InputReportByteLength <= 256 ? c.InputReportByteLength : 0; l->out = c.OutputReportByteLength; l->manda = c.UsagePage == 0xFFC0 && l->out >= 5;
      if (c.UsagePage < 0xFF00 || (!l->in && !l->manda)) { CloseHandle(l->f); continue; } l->o.hEvent = CreateEventW(0, TRUE, FALSE, 0); v.push_back(std::move(l));
    }
    SetupDiDestroyDeviceInfoList(d); bool via = false; for (auto& l : v) via |= l->manda; if (!via) for (auto& l : v) if (l->out >= 5) { l->manda = true; break; }
  }
  static void cerrar(std::vector<std::unique_ptr<Lado>>& v) { for (auto& l : v) { DWORD n; if (l->espera) { CancelIoEx(l->f, &l->o); GetOverlappedResult(l->f, &l->o, &n, TRUE); } CloseHandle(l->f); CloseHandle(l->o.hEvent); } v.clear(); }
  void olvida() { bool c = hay; hay = false; juego = chat = 100; pos = 0; baseJ = baseC = -1; vol = lat = mic = gan = tras = bri = apag = modo = -1; { std::lock_guard<std::mutex> k(mq); cola.clear(); } if (c) cam++; }
  void correr() {
    std::vector<std::unique_ptr<Lado>> v; bool puesto = false, falto = false; ULONGLONG busca = 0, tGG = 0, tEsc = 0, listo = 0, tLee = 0, antes = GetTickCount64(), tRes = 0; int visto = 0, intentos = 0, avisos = 0, fallas = 0; bool mudoD = true;
    while (!fin) {
      ULONGLONG t = GetTickCount64(); if (t >= tGG) { tGG = t + 2000; bool g = Dac::hayGG(); if (g != gg) { gg = g; cam++; } }
      if (!usa || gg) { if (!v.empty()) { cerrar(v); logf("dac: lo suelto%s", gg ? ", SteelSeries GG esta abierto" : ""); } puesto = false; olvida(); for (int i = 0; i < 10 && !fin; i++) Sleep(100); continue; }
      if (v.empty()) {
        if (t < busca) { Sleep(100); continue; } busca = t + 3000; abrir(v); if (v.empty()) { falto = true; continue; }
        listo = t + (falto ? 5000 : 0);   // recien enchufado tarda en arrancar
        hay = true; cam++; puesto = false; visto = intentos = avisos = 0; resp = false; mudoD = true; tLee = 0; tRes = t; logf("dac: conectado (%d vias)", (int)v.size());
      }
      if (t >= listo) {
        if (puesto != mix) { puesto = mix; if (puesto) { encola({6, ICO, 1}); encola({6, MEZ, 1}); } else { encola({6, MEZ, 0}); encola({6, ICO, 0}); juego = chat = 100; pos = 0; baseJ = baseC = -1; modo = -1; cam++; } logf("dac: ChatMix %s", puesto ? "activado" : "apagado"); }
        // El DAC puede despertar despues que Re-Sonar, o reiniciarse solo. Se le pregunta siempre: si deja de contestar y vuelve, se activa el ChatMix otra vez.
        // La misma respuesta trae la posicion de la rueda, asi que un aviso perdido se corrige en segundos
        if (t - antes > 5000) { mudoD = true; resp = false; tLee = 0; intentos = 0; tRes = t; logf("dac: la PC estuvo dormida, lo reviso"); }
        if (resp) { tRes = t; fallas = 0; if (mudoD) { mudoD = false; if (mix) { encola({6, ICO, 1}); encola({6, MEZ, 1}); } if (intentos > 1) logf("dac: ya contesta%s", mix ? ", ChatMix puesto" : ""); } intentos = 0; resp = false; }
        // Una respuesta perdida no es una desconexion: hacen falta cuatro seguidas
        if (t >= tLee) { if (mudoD) intentos++; else if (t - tRes > 21000 && ++fallas >= 4) { mudoD = true; intentos = 1; logf("dac: dejo de contestar"); } tLee = t + (mudoD ? intentos < 5 ? 2000 : 8000 : 20000); encola({6, LEE}); if (mudoD) encola({6, LEEP}); if (mudoD && intentos == 5) logf("dac: no contesta, sigo intentando"); }
        if (t - tEsc >= 60) { std::vector<BYTE> d; { std::lock_guard<std::mutex> k(mq); if (!cola.empty()) { d = cola.front(); cola.erase(cola.begin()); } } if (!d.empty()) { { Dac::pausa = GetTickCount64() + 170; Sleep(40); } bool ok = manda(v, d); tEsc = GetTickCount64(); if (!ok) logf("dac: orden %02x rechazada", d[1]); } }
      }
      antes = t; bool mal = false; std::vector<HANDLE> e; for (auto& l : v) if (l->in) { if (!l->espera) { ResetEvent(l->o.hEvent); if (ReadFile(l->f, l->b, l->in, 0, &l->o) || GetLastError() == ERROR_IO_PENDING) l->espera = true; else mal = true; } e.push_back(l->o.hEvent); }
      if (e.empty()) Sleep(25);
      else if (!mal && WaitForMultipleObjects((DWORD)e.size(), e.data(), FALSE, 25) != WAIT_FAILED) for (auto& l : v) if (l->espera && WaitForSingleObject(l->o.hEvent, 0) == WAIT_OBJECT_0) {
        DWORD n = 0; l->espera = false; if (!GetOverlappedResult(l->f, &l->o, &n, FALSE)) { mal = true; continue; } if (n && l->b[0] == 7) Dac::repasar(3000); entender(l->b, (int)n);
        if (visto < 14 || (n && l->b[0] == 7 && avisos < 30)) { visto++; if (l->b[0] == 7) avisos++; string s; char q[4]; for (DWORD i = 0; i < std::min<DWORD>(n, 26); i++) { sprintf(q, "%02x ", l->b[i]); s += q; } logf("dac dice: %s", s.c_str()); }
      }
      if (mal) { logf("dac: se desconecto"); cerrar(v); olvida(); falto = true; busca = GetTickCount64() + 2000; }
    }
    if (puesto && !v.empty()) { manda(v, {6, MEZ, 0}); Sleep(60); manda(v, {6, ICO, 0}); } cerrar(v);
  }
};
