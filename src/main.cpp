// Re-Sonar: ventana, menu junto al reloj y puente con la interfaz
#include "motor.h"
#include "cables.h"
#include "dac.h"
#include "rueda.h"
#include "apertura.h"
#include "pildora.h"
#include "barra.h"
#include "act.h"
#define VER "0.9.10"
#include <windowsx.h>
#include "sonido.h"
#include <psapi.h>
#include "wv2.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <shlobj.h>
#define APP L"Re-Sonar"
#define WM_TRAY (WM_APP + 1)
#define WM_SHOWME (WM_APP + 2)
#define WM_DESTAPA (WM_APP + 9)
#define WM_DESLIZA (WM_APP + 11)
enum { T_LV = 1, T_SCAN, T_FREE, T_SAVE, T_TEC };
static HINSTANCE HI; static Motor M; static Cables Cab; static Dac Pan; static Rueda Rue; static Bateria Bat; static Pildora Pil; static bool FM = false, Moviendo = false; static Barra Bar; static Nueva Act; static json Mal; static float MOp = 1; static Extras Ex; static json Cfg = json::object(); static UINT TaskbarMsg; static HWND Host; static HICON IcoOn, IcoOff; static bool TrayMuted = false, Quit = false, Nuevo = false;
struct View { HWND w = nullptr; WvController* c = nullptr; WvCore* v = nullptr; bool ready = false, busy = false, show = false, mini = false; ULONGLONG hid = 0, pide = 0, oye = 0; int intentos = 0; std::set<string> icons; };
static View Main, Mini; static WvEnv* Env = nullptr; static bool EnvBusy = false;

static wstring file(const wchar_t* n) { return Dir + L"\\" + n; }
static string readAll(const wstring& p) { string s; if (FILE* f = _wfopen(p.c_str(), L"rb")) { char b[8192]; size_t n; while ((n = fread(b, 1, sizeof b, f))) s.append(b, n); fclose(f); } return s; }
static void saveCfg() { wstring t = file(L"config.tmp"); string s = Cfg.dump(1, ' ', false, json::error_handler_t::replace); if (FILE* f = _wfopen(t.c_str(), L"wb")) { bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); ok = !fclose(f) && ok; if (ok) MoveFileExW(t.c_str(), file(L"config.json").c_str(), MOVEFILE_REPLACE_EXISTING); } }
static bool opt(const char* k, bool d) { auto o = Cfg.find("opt"); return o != Cfg.end() && o->is_object() && o->contains(k) && (*o)[k].is_boolean() ? (*o)[k].get<bool>() : d; }
static std::vector<string> micIds() { std::vector<string> r; for (auto& m : Cfg.value("mics", json::array())) if (m.is_object()) r.push_back(m.value("id", "")); return r; }
static std::vector<std::pair<string, string>> micNames() { std::vector<std::pair<string, string>> r; const json a = Cfg.value("mics", json::array()); for (auto& m : a) if (m.is_object()) { string n = m.value("n", ""); r.push_back({m.value("id", ""), n.empty() ? "Micrófono " + std::to_string(r.size() + 1) : n}); } return r; }
static void post(View& v, const json& j) { if (v.ready && v.v) v.v->PostJson(u16(j.dump(-1, ' ', false, json::error_handler_t::replace)).c_str()); }
static json estadoM(bool ic) { json j = M.state(ic); if (!Mal.is_null()) j["mal"] = Mal; return j; }
static void postState(View& v) { if (!v.ready) return; json j = estadoM(true); for (auto& i : j["a"].items()) if (!v.icons.insert(i.key()).second) i.value().erase("i"); post(v, j); }
static void autostart(bool on) { HKEY h; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &h)) return; if (on) { wchar_t b[1024]; GetModuleFileNameW(0, b, 1024); wstring c = L"\"" + wstring(b) + L"\" --bandeja"; RegSetValueExW(h, APP, 0, REG_SZ, (BYTE*)c.c_str(), (DWORD)(c.size() + 1) * 2); } else RegDeleteValueW(h, APP); RegCloseKey(h); }
static void tray(DWORD op) { NOTIFYICONDATAW n{}; n.cbSize = sizeof n; n.hWnd = Host; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; n.uCallbackMessage = WM_TRAY; n.hIcon = TrayMuted ? IcoOff : IcoOn; wcscpy(n.szTip, TrayMuted ? tx(L"Re-Sonar: micrófonos silenciados", L"Re-Sonar: microphones muted") : L"Re-Sonar"); Shell_NotifyIconW(op, &n); }
// Windows esconde los iconos nuevos junto al reloj. Se pone a la vista una sola vez: si luego lo escondes, se respeta
static void aLaVista() {
  static int n = 0; if (n < 0 || ++n % 5) return; if (n > 60) { n = -1; return; } DWORD ya = 0, z = 4; if (!RegGetValueW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Vista", RRF_RT_REG_DWORD, 0, &ya, &z) && ya) { n = -1; return; }
  wchar_t yo[MAX_PATH]; GetModuleFileNameW(0, yo, MAX_PATH); wstring c = yo; size_t p = c.rfind(L'\\'), q = p == wstring::npos || !p ? p : c.rfind(L'\\', p - 1); c = q == wstring::npos ? c : c.substr(q); HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\NotifyIconSettings", 0, KEY_READ, &k)) { n = -1; return; } bool hecho = false; wchar_t s[80]; DWORD l = 80;
  for (DWORD i = 0; !RegEnumKeyExW(k, i, s, &l, 0, 0, 0, 0); i++, l = 80) { wchar_t e[600]; DWORD t = sizeof e; if (RegGetValueW(k, s, L"ExecutablePath", RRF_RT_REG_SZ, 0, e, &t)) continue; wstring x = e; if (x.size() < c.size() || _wcsicmp(x.c_str() + x.size() - c.size(), c.c_str())) continue; HKEY h; if (!RegOpenKeyExW(k, s, 0, KEY_SET_VALUE, &h)) { DWORD u = 1; hecho |= !RegSetValueExW(h, L"IsPromoted", 0, REG_DWORD, (BYTE*)&u, 4); RegCloseKey(h); } } RegCloseKey(k);
  if (hecho) { n = -1; DWORD u = 1; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Vista", REG_DWORD, &u, 4); tray(NIM_DELETE); tray(NIM_ADD); logf("icono: a la vista junto al reloj"); } }
static void globo(const wstring& t, const wstring& x) { NOTIFYICONDATAW n{}; n.cbSize = sizeof n; n.hWnd = Host; n.uID = 1; n.uFlags = NIF_INFO; n.dwInfoFlags = NIIF_WARNING | NIIF_NOSOUND; wcsncpy(n.szInfoTitle, t.c_str(), 63); wcsncpy(n.szInfo, x.c_str(), 255); Shell_NotifyIconW(NIM_MODIFY, &n); }
static void trayState() { bool m = M.micsMuted(micIds()); if (m != TrayMuted) { TrayMuted = m; tray(NIM_MODIFY); } }
static void muteMics(int on) { auto ids = micIds(); bool m = on < 0 ? !M.micsMuted(ids) : on; for (auto& i : ids) M.devMute(M.dev(u16(i)), m); trayState(); postState(Main); postState(Mini); }
// Con los "efectos de transparencia" de Windows apagados no hay vidrio: entonces se aclara la ventana entera
static bool vidrioWin() { DWORD v = 1, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency", RRF_RT_REG_DWORD, 0, &v, &n); return v != 0; }
static bool Cristal = false;
static void aclarar(HWND w, float op) {
  if (!w) return; LONG_PTR s = GetWindowLongPtrW(w, GWL_EXSTYLE); bool ya = s & WS_EX_LAYERED, q = op < .995f && !vidrioWin(); if (q) { if (!ya) SetWindowLongPtrW(w, GWL_EXSTYLE, s | WS_EX_LAYERED); SetLayeredWindowAttributes(w, 0, (BYTE)(255 * op), LWA_ALPHA); } else if (ya) { SetWindowLongPtrW(w, GWL_EXSTYLE, s & ~WS_EX_LAYERED); RedrawWindow(w, 0, 0, RDW_ERASE | RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN); }
}
static void look(HWND w) {   // barra oscura y, en Cristal, el fondo desenfocado de Windows 11
  string t = "Grafito"; if (Cfg.contains("opt") && Cfg["opt"].is_object()) t = Cfg["opt"].value("tema", t); Cristal = t == "Cristal"; BOOL d = TRUE; DwmSetWindowAttribute(w, 20, &d, 4); COLORREF c = t == "OLED" ? 0 : t == "Cristal" ? 0xFFFFFFFF : RGB(5, 5, 5); DwmSetWindowAttribute(w, 35, &c, 4);
  int back = t == "Cristal" ? 3 : 1; DwmSetWindowAttribute(w, 38, &back, 4); MARGINS m = t == "Cristal" ? MARGINS{-1, -1, -1, -1} : MARGINS{0, 0, 0, 0}; DwmExtendFrameIntoClientArea(w, &m); InvalidateRect(w, 0, TRUE); aclarar(w, t == "Cristal" ? .86f : 1);
}
// Deja en el registro donde quedo General y la rueda del DAC, cuando dejan de moverse
static void apuntaVol() {
  static int g = -1, r = -1, pg = -1, pr = -1; static wstring id; Dev* d = M.defOut(); int a = -1; if (d && d->vol) { BOOL m = FALSE; float v = M.volDe(*d, &m); a = m ? 0 : (int)lroundf(v * 100); }
  if (a == pg && a >= 0 && (a != g || d->id != id)) { g = a; id = d->id; float w = 0; d->vol->GetMasterVolumeLevelScalar(&w); string s; for (auto& c : Cab.canal) { char b[80]; snprintf(b, sizeof b, " %.2f%s", (float)c.second.gan, c.second.suena ? "*" : ""); s += b; } logf("general: %d %% en %s (Windows dice %d, canales%s)", a, u8(d->name).c_str(), (int)lroundf(w * 100), s.c_str()); } pg = a;
  int q = Rue.hay ? (int)Rue.vol : -1; if (q == pr && q >= 0 && q != r) { r = q; logf("dac: rueda al %d %%", q); } pr = q;
}
static void ponVol(Dev* d, float v) { M.devVol(d, v / 100); if (d && M.generalCambio()) { M.general(); M.apply(); } }
// ---- atajos: los de Ajustes los reserva Windows; los de voz se leen sin quitarle la tecla al juego
static UINT teclaVk(const string& s) { size_t i = s.rfind('+'); string k = i == string::npos || i + 1 == s.size() ? s : s.substr(i + 1); if (k.size() == 1 && isalnum((unsigned char)k[0])) return toupper(k[0]); if (k.size() > 1 && k[0] == 'F' && isdigit((unsigned char)k[1])) return VK_F1 + std::clamp(atoi(k.c_str() + 1), 1, 24) - 1; static const std::map<string, UINT> E = {{"↑", VK_UP}, {"↓", VK_DOWN}, {"←", VK_LEFT}, {"→", VK_RIGHT}, {"Espacio", VK_SPACE}}; auto e = E.find(k); return e == E.end() ? 0 : e->second; }
static const char* const TK[4] = {"mics", "menu", "sub", "baj"};
static string AvisoTk;
static void hotkey() {
  if (!Host) return; static string antes; const json o = Cfg.value("opt", json::object()), t = o.is_object() ? o.value("tk", json::object()) : json::object(), kv = o.is_object() ? o.value("tkv", json::object()) : json::object(); string f = t.dump() + kv.dump(); if (f == antes) return; antes = f; if (!t.is_object()) return;
  for (int i = 0; i < 4; i++) { UnregisterHotKey(Host, i + 1); if (!t.contains(TK[i]) || !t[TK[i]].is_string()) continue; string s = t[TK[i]]; UINT k = kv.is_object() && kv.contains(TK[i]) && kv[TK[i]].is_number_unsigned() ? kv[TK[i]].get<UINT>() : teclaVk(s); if (!k) continue;
    UINT m = (s.find("Ctrl+") != string::npos ? MOD_CONTROL : 0) | (s.find("Alt+") != string::npos ? MOD_ALT : 0) | (s.find("Shift+") != string::npos ? MOD_SHIFT : 0) | (i < 2 ? MOD_NOREPEAT : 0); if (RegisterHotKey(Host, i + 1, m, k)) continue;
    // ocupado: se le agrega una tecla hasta encontrar uno libre y se ensena el nuevo
    string ult = s.substr(s.rfind('+') == string::npos ? 0 : s.rfind('+') + 1), nu; for (UINT x : {MOD_CONTROL | MOD_ALT | MOD_SHIFT, MOD_CONTROL | MOD_SHIFT, MOD_ALT | MOD_SHIFT, MOD_CONTROL | MOD_ALT}) if (x != (m & 7) && RegisterHotKey(Host, i + 1, x | (m & MOD_NOREPEAT), k)) { nu = string(x & MOD_CONTROL ? "Ctrl+" : "") + (x & MOD_ALT ? "Alt+" : "") + (x & MOD_SHIFT ? "Shift+" : "") + ult; break; }
    logf("%s ocupado por otro programa%s%s", s.c_str(), nu.empty() ? "" : ", ahora ", nu.c_str()); if (nu.empty()) { post(Main, {{"t", "aviso"}, {"x", s + " ya lo usa otro programa"}}); continue; }
    Cfg["opt"]["tk"][TK[i]] = nu; antes = Cfg["opt"]["tk"].dump() + kv.dump(); SetTimer(Host, T_SAVE, 400, 0); AvisoTk += (AvisoTk.empty() ? "" : ". ") + s + " lo usa otro programa: ahora es " + nu; }
  if (!AvisoTk.empty() && Main.ready) { post(Main, {{"t", "cfg"}, {"c", Cfg}}); post(Main, {{"t", "aviso"}, {"x", AvisoTk}}); AvisoTk.clear(); }
}
struct Atajo { UINT k = 0; bool c = false, a = false, s = false, hold = true, abajo = false, on = false; size_t mic = 0; json fx; string plan; }; static std::vector<Atajo> Ata; static string AtaTxt;
static void vozAhora() {   // el ultimo que se activo es el que suena
  static string puesto[2]; for (size_t i = 0; i < 2; i++) { const Atajo* q = nullptr; for (auto& x : Ata) if (x.on && x.mic == i) q = &x; string p = q ? q->plan : ""; if (p == puesto[i]) continue; puesto[i] = p; Cab.forzar(i, q ? q->fx : json()); auto ids = micIds(); for (View* v : {&Main, &Mini}) post(*v, {{"t", "voz"}, {"mic", i < ids.size() ? ids[i] : ""}, {"plan", p}}); }
}
static void leerAtajos() {
  const json a = Cfg.value("ata", json::array()); auto ids = micIds(); string f = a.dump(-1, ' ', false, json::error_handler_t::replace); for (auto& i : ids) f += i; if (f == AtaTxt) return; AtaTxt = f; Ata.clear();
  if (a.is_array()) for (auto& x : a) if (x.is_object() && x.contains("vk") && x["vk"].is_number_integer() && x.contains("fx")) { Atajo q; q.k = x["vk"]; q.c = x.value("c", false); q.a = x.value("a", false); q.s = x.value("s", false); q.hold = x.value("modo", "hold") != "toggle"; q.fx = x["fx"]; q.plan = x.value("plan", "efecto"); string m = x.value("mic", ""); bool va = false; for (size_t i = 0; i < ids.size() && i < 2; i++) if (ids[i] == m) { q.mic = i; va = true; } if (va && q.k > 0 && q.k < 256) Ata.push_back(q); }
  vozAhora(); if (Ata.empty()) KillTimer(Host, T_TEC); else SetTimer(Host, T_TEC, 15, 0);
}
static void mirarAtajos() {
  auto ab = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; }; bool c = ab(VK_CONTROL), a = ab(VK_MENU), s = ab(VK_SHIFT), cambio = false;
  for (auto& x : Ata) { bool d = ab(x.k) && (!x.c || c) && (!x.a || a) && (!x.s || s); if (d == x.abajo) continue; x.abajo = d; bool on = x.hold ? d : d ? !x.on : x.on; if (on && !x.on) for (auto& y : Ata) if (&y != &x && y.mic == x.mic) y.on = false; if (on != x.on) { x.on = on; cambio = true; } } if (cambio) vozAhora();
}
// Versiones nuevas: al abrir, al volver a la ventana y cada media hora. Se anuncia una vez por version, aunque el programa este escondido
static void globo(const wstring& t, const wstring& x);
static void buscaSola() {
  static ULONGLONG t0 = GetTickCount64(); static bool veia = false; static string dicho; ULONGLONG q = GetTickCount64(), u = Act.ta; bool ve = Main.show && !IsIconic(Main.w), vuelve = ve && !veia; veia = ve; if (!opt("actauto", true)) return;
  if ((!u && q - t0 > 12000) || (u && (q - u > 1800000 || (Act.fallo && q - u > 300000) || (vuelve && q - u > 600000)))) Act.buscar(true);
  if (Act.est == Nueva::HAY) { string v; { std::lock_guard<std::mutex> k(Act.m); v = Act.ver.substr(0, Act.ver.find('-')); } if (v != dicho) { dicho = v; if (!ve) globo(L"Re-Sonar " + u16(v), tx(L"Sali\u00f3 una versi\u00f3n nueva. Toca aqu\u00ed para ver qu\u00e9 trae.", L"A new version is out. Click here to see what's new.")); } }
}
// Rueda del DAC: que hace y a quien se lo cuenta
// Con el sonido en otro aparato, el volumen del DAC queda libre: su rueda puede mover el balance de la mezcla o General. Apagado de fabrica.
// Se mueve en proporcion a lo que falta: nunca salta de golpe y llega a los dos extremos
static float porRueda(float cur, int de, int a) { return std::clamp(a > de ? cur + (100 - cur) * (a - de) / std::max(1, 100 - de) : cur * a / std::max(1, de), 0.f, 100.f); }
static bool saleDac() { Dev* d = M.defOut(); if (d && d->dac) return true; for (auto& c : M.ch) if (!c.dev.empty()) { Dev* q = M.dev(u16(c.dev)); if (q && q->dac) return true; } return false; }
// Los audifonos van enchufados al DAC, o son otros y el DAC solo hace de pantalla y rueda. Sin elegir, se mira por donde sale el sonido
static bool conCable() { const json d = Cfg.value("dac", json::object()); string u = d.is_object() && d.contains("uso") && d["uso"].is_string() ? d["uso"].get<string>() : ""; return u == "cable" || (u != "suelto" && saleDac()); }
// La rueda en volumen mueve General. Si General sale por el DAC, el propio aparato ya cambia el sonido y aqui solo se ensena; si sale por otros audifonos, se le cambia el volumen a ellos
static bool unida() { return opt("unir", true); }
static int techo() { const json o = Cfg.value("opt", json::object()); return o.is_object() && o.contains("lim") && o["lim"].is_number() ? o["lim"].get<int>() : 100; }
static int girar(int de, int a) {   // devuelve lo que hay que ensenar en la pantalla del DAC
  static float ac = -1; Dev* d = M.defOut(); if (!unida() || !d || !d->vol) return a; float g = M.volDe(*d) * 100; if (d->dac) return (int)lroundf(g * a / 100);
  if (fabsf(ac - g) > 1) ac = g; if (de >= 0 && de != a) { ac = std::min(porRueda(ac, de, a), std::max((float)techo(), g)); ponVol(d, roundf(ac)); for (View* w : {&Main, &Mini}) post(*w, {{"t", "gv"}, {"id", u8(d->id)}, {"v", (int)lroundf(ac)}}); } return (int)lroundf(ac); }
static void paso_rueda() {
  static ULONGLONG tv = 0, tm = 0; static int cam = -1; static unsigned n = 0; const json d = Cfg.value("dac", json::object()); static int cabA = -1; bool cab = conCable(); if (cab != cabA) { cabA = cab; cam = -1; logf("dac: audifonos %s", cab ? "enchufados al DAC" : "sueltos"); } Rue.mix = !d.is_object() || d.value("rueda", true);   /* encendido en los dos modos: apagarlo y prenderlo en cada cambio trababa el DAC */ static int volA = -1; Rue.usa = true;
  if (++n % 3 == 0) { if (M.generalCambio()) { M.general(); M.apply(); } }
  static wstring porDac; wstring van; for (auto& p : Cab.canal) { wstring a = p.second.a; p.second.gan = M.mando(a) * M.deTodos(a); if (Dev* x = a.empty() ? nullptr : M.dev(a); x && x->dac) van += a; } if (van != porDac) { porDac = van; Dac::repasar(6000); }   // empieza a entrarle sonido: el DAC ensena USB-1 y 96kHz/24bit
  bool on = Rue.mix && Rue.hay; if (on != M.fundido) { M.fundido = on; M.apply(); } float j = on ? Rue.juego / 100.f : 1, c = on ? Rue.chat / 100.f : 1; if (j != M.ruJ || c != M.ruC) { M.ruJ = j; M.ruC = c; M.apply(); }
  { static int jA = 100, cA = 100; int jj = Rue.juego, cc = Rue.chat; bool mov = jj != jA || cc != cA; jA = jj; cA = cc; if (tm != Rue.tMix || (mov && GetTickCount64() - Dac::gira < 1500)) { tm = Rue.tMix; Pan.avisoR(true, jj, cc); } } { int a = Rue.hay ? (int)Rue.vol : -1; bool aviso = tv != Rue.tVol; tv = Rue.tVol; if (a >= 0 && (aviso || (volA >= 0 && a != volA))) { int q = girar(volA, a); if (aviso || GetTickCount64() - Dac::gira < 1500) Pan.avisoR(false, q, 0); } volA = a; }
  if (int q = Rue.cam; q != cam) { cam = q; json e = Rue.estado(); e["uso"] = cab ? "cable" : "suelto"; post(Main, e); post(Mini, e); }
}
static void listen() { std::set<string> s; for (auto& i : micIds()) s.insert(i); M.listen((Main.show || Mini.show) && opt("oirNivel", true), s); }
static json flo(const char* k, json def) { return Cfg.contains("flo") && Cfg["flo"].is_object() && Cfg["flo"].contains(k) && Cfg["flo"][k].type() == def.type() ? Cfg["flo"][k] : def; }
static json& sitios() { static json j; if (!j.is_object()) { j = Cables::leer(L"flotantes.json"); if (!j.is_object()) j = json::object(); } return j; }
static void sitio(const char* k, HWND w) { RECT r; if (!w || !GetWindowRect(w, &r)) return; sitios()[k] = {r.left, r.top}; Cables::escribir(L"flotantes.json", sitios()); }
static bool sitio(const char* k, POINT& p) { auto& j = sitios(); if (!j.contains(k) || !j[k].is_array() || j[k].size() != 2 || !j[k][0].is_number_integer() || !j[k][1].is_number_integer()) return false; p = {j[k][0].get<int>(), j[k][1].get<int>()}; return true; }
static void flotar(); static void ponFlo(const char*, bool); static void rapido();
static bool fijo(const char* k) { return Cfg.contains("flo") && Cfg["flo"].is_object() && Cfg["flo"].contains("fijo") && Cfg["flo"]["fijo"].is_object() && Cfg["flo"]["fijo"].value(k, false); }
static void ponIdioma() { bool e = Cfg.contains("opt") && Cfg["opt"].is_object() && Cfg["opt"].contains("idioma") && Cfg["opt"]["idioma"] == "en"; if (e == Ing) return; Ing = e; if (Host) tray(NIM_MODIFY); Pil.pintar(); }
static void applyCfg(View* from) { ponIdioma(); M.rules(Cfg); Cab.alta = opt("hz96", true); leerAtajos(); Cab.efectos(Cfg); Pan.ajustes(Cfg); flotar(); listen(); trayState(); SetTimer(Host, T_SAVE, 400, 0); for (View* v : {&Main, &Mini}) if (v != from) post(*v, {{"t", "cfg"}, {"c", Cfg}}); }
// El vidrio solo se ve en una ventana activa. El menu flotante nunca lo es, asi que se le dice a Windows que lo pinte igual
static void vivo() { if (!Mini.w || !Mini.show) return; int b = 3; DwmSetWindowAttribute(Mini.w, 38, &b, 4); DefWindowProcW(Mini.w, WM_NCACTIVATE, TRUE, -1); }
static void open(View&); static void hide(View&); static void apertura(bool otra);

static json elMic(int i) { const json a = Cfg.value("mics", json::array()); return a.is_array() && (int)a.size() > i && a[i].is_object() ? a[i] : json::object(); }
static json estado() {
  static ULONGLONG antes = 0, cpu0 = 0; FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); auto q = [](FILETIME f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }; ULONGLONG c = q(k) + q(u), now = GetTickCount64(); SYSTEM_INFO s; GetSystemInfo(&s); double p = antes && now > antes ? (c - cpu0) / 100. / (now - antes) / s.dwNumberOfProcessors : 0; cpu0 = c; antes = now;
  PROCESS_MEMORY_COUNTERS_EX m{}; GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&m, sizeof m); float ls = 0, lm = 0; json r = json::object(); auto pon = [&](const string& id, Puente& x, bool cable) { r[id] = !cable ? "Sin cable" : x.caido ? "Fallando" : "Bien"; };
  for (auto& x : M.ch) { auto i = Cab.canal.find(x.id); if (i == Cab.canal.end()) { r["ch:" + x.id] = "Sin cable"; continue; } pon("ch:" + x.id, i->second, !i->second.de.empty()); if (i->second.suena) ls = std::max(ls, (float)i->second.retraso); }
  auto n = micNames(); for (size_t i = 0; i < n.size() && i < 2; i++) { pon("mic:" + n[i].first, Cab.mic[i], !Cab.mic[i].de.empty()); if (Cab.mic[i].suena) lm = std::max(lm, (float)Cab.mic[i].retraso + (Cab.mic[i].tieneIA ? 16 : 0)); }
  return {{"t", "estado"}, {"son", (int)ls}, {"mic", (int)lm}, {"cpu", round(p * 10) / 10}, {"mem", (int)(m.PrivateUsage >> 20)}, {"r", r}};
}
// Cada cuadro: lo que la pantalla del DAC necesita saber, y los avisos que dejan los hilos
static std::vector<Bateria::Item> lasBat(); static void bateriaBaja(const std::vector<Bateria::Item>&); static void barra();
static void alDia() {
  Ex.paso(Cab, elMic(Ex.cm)); std::vector<json> c; { std::lock_guard<std::mutex> k(Ex.m); c.swap(Ex.cola); } for (auto& j : c) post(Main.show ? Main : Mini, j);
  static int bv = 0; if (bv != Bat.cambio) { bv = Bat.cambio; { auto l = lasBat(); bateriaBaja(l); Pil.l = l; } Pil.pintar(); barra(); json b = Bat.estado(); post(Main, b); post(Mini, b); }
  if (!Pan.usa()) return; Datos d; for (auto& x : lasBat()) d.bat.push_back({x.t, x.p}); if (Rue.hay) { if (Rue.mix) { d.juego = Rue.juego; d.chat = Rue.chat; } d.vol = Rue.vol; } const json a = Cfg.value("ch", json::array()); for (auto& x : M.ch) { string ic = "note"; for (auto& q : a) if (q.is_object() && q.value("id", "") == x.id) ic = q.value("ic", "note"); auto pu = Cab.canal.find(x.id); float ni = pu != Cab.canal.end() && !pu->second.de.empty() ? (pu->second.suena ? pu->second.nivel.load() : 0) : x.pk * std::max(0.f, x.v < 0 ? 1 : x.v); d.b.push_back({ic, x.v < 0 ? 100 : (int)lroundf(x.v * 100), ni, x.mute}); d.gen = std::max(d.gen, ni); }
  auto n = micNames(); d.mudo = M.micsMuted(micIds()); if (!n.empty()) if (Dev* q = M.dev(u16(n[0].first))) { float g = 0; if (q->vol) q->vol->GetMasterVolumeLevelScalar(&g); d.mic = Cab.mic[0].nivel; d.b.push_back({"mic", (int)lroundf(g * 100), d.mic, d.mudo}); }
  if (Dev* q = M.defOut()) { float l, r; Motor::peak(q->meter.p, l, r); d.gen = std::max({d.gen, l, r}); } { std::lock_guard<std::mutex> k(Pan.m); Pan.dat = d; }
  static int f = 0; if (Pan.ver && Main.show && ++f % 2 == 0) post(Main, Pan.estadoJson());
}
static void onMsg(View& v, const json& j) {
  string t = j.value("t", "");
  v.oye = GetTickCount64(); if (t == "pong") { v.intentos = 0; return; }
  if (t == "listo") { v.ready = true; v.pide = v.oye; v.icons.clear(); if (Act.est) post(v, Act.estado()); post(v, {{"t", "cfg"}, {"c", Cfg}, {"nuevo", Nuevo}}); postState(v); post(v, Bat.estado()); post(v, Rue.estado()); post(v, {{"t", "vidrio"}, {"v", vidrioWin()}, {"ver", VER}}); if (!AvisoTk.empty() && !v.mini) { post(v, {{"t", "aviso"}, {"x", AvisoTk}}); AvisoTk.clear(); } }
  else if (t == "cfg") { if (j["c"].is_object()) { string a = Cfg.contains("opt") ? Cfg["opt"].dump() : ""; Cfg = j["c"]; string b = Cfg.contains("opt") ? Cfg["opt"].dump() : ""; applyCfg(&v); if (a != b) { autostart(opt("win", false)); hotkey(); if (Main.w) { look(Main.w); SetWindowPos(Main.w, opt("encima", false) ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } } } }
  else if (t == "dev") { Dev* d = M.dev(u16(j.value("id", ""))); if (!d) d = j.value("id", "") == "" ? M.defOut() : nullptr; if (j.contains("v")) ponVol(d, j["v"].get<float>()); if (j.contains("m")) { M.devMute(d, j["m"].get<bool>()); trayState(); } postState(&v == &Main ? Mini : Main); }
  else if (t == "mics") muteMics(j.value("m", false));
  else if (t == "sp") post(v, M.spatial(u16(j.value("id", "")), j.value("set", -1)));
  else if (t == "rutas0") { M.resetRoutes(); M.scan(); postState(v); }
  else if (t == "win") { string u = j.value("u", ""); if (u == "color") ShellExecuteW(0, L"open", L"ms-settings:colors", 0, 0, SW_SHOW); if (u == "sonido") ShellExecuteW(0, L"open", L"ms-settings:sound", 0, 0, SW_SHOW); if (u == "dolby") ShellExecuteW(0, L"open", L"ms-windows-store://pdp/?productid=9N0866FS04W8", 0, 0, SW_SHOW); if (u == "kofi") ShellExecuteW(0, L"open", L"https://ko-fi.com/keconken", 0, 0, SW_SHOW); if (u == "github") ShellExecuteW(0, L"open", L"https://github.com/kconken16/Re-Sonar", 0, 0, SW_SHOW); if (u == "carpeta") ShellExecuteW(0, L"open", Dir.c_str(), 0, 0, SW_SHOW); }
  else if (t == "abrir") open(Main);
  else if (t == "rapido") rapido();
  else if (t == "alto" && v.mini && v.w) { UINT dpi = GetDpiForWindow(v.w); RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); int w = MulDiv(400, dpi, 96), h = std::min<int>(MulDiv(j.value("h", 480), dpi, 96), a.bottom - a.top - 24); POINT p; if (FM && sitio("menu", p)) { HMONITOR q = MonitorFromPoint({p.x + 40, p.y + 20}, MONITOR_DEFAULTTONEAREST); MONITORINFO i{}; i.cbSize = sizeof i; GetMonitorInfoW(q, &i); p.x = std::clamp<LONG>(p.x, i.rcWork.left, std::max(i.rcWork.left, i.rcWork.right - w)); p.y = std::clamp<LONG>(p.y, i.rcWork.top, std::max(i.rcWork.top, i.rcWork.bottom - h)); SetWindowPos(v.w, HWND_TOPMOST, p.x, p.y, w, h, SWP_NOACTIVATE); return; } SetWindowPos(v.w, HWND_TOPMOST, a.right - w - 12, a.bottom - h - 12, w, h, SWP_NOACTIVATE); }
  else if (t == "arrastra" && v.mini && FM && v.w && !fijo("menu")) PostMessageW(Host, WM_DESLIZA, 0, 0);
  else if (t == "arregla1") { M.arreglaSalida(); Mal = json(); M.van = 0; postState(Main); postState(Mini); }
  else if (t == "calibra") Ex.medirVoz(Cab, j.value("i", 0));
  else if (t == "sube") { if (Dev* d = M.dev(u16(j.value("id", "")))) if (d->in && d->vol) { float a = 0, lo = 0, hi = 0, st = 0; if (SUCCEEDED(d->vol->GetMasterVolumeLevel(&a)) && SUCCEEDED(d->vol->GetVolumeRange(&lo, &hi, &st))) { float n = std::clamp(a + (float)j.value("db", 0.), lo, hi); d->vol->SetMasterVolumeLevel(n, nullptr); float g = 0; d->vol->GetMasterVolumeLevelScalar(&g); if (g < .1f) d->vol->SetMasterVolumeLevelScalar(.1f, nullptr); logf("calibrar: %s de %.1f a %.1f dB", u8(d->name).c_str(), a, n); } postState(Main); } }
  else if (t == "act") { string a = j.value("a", ""); if (a == "busca") Act.buscar(); if (a == "baja") Act.bajar(); if (a == "estado") post(v, Act.estado()); if (a == "instala" && Act.est == Nueva::LISTA) { saveCfg(); ShellExecuteW(0, L"open", Act.exe.c_str(), Ing ? L"--actualiza en" : L"--actualiza es", 0, SW_SHOW); } }
  else if (t == "apertura") apertura(true);
  else if (t == "dacmix") { if (j.contains("x") && j["x"].is_number()) Rue.ponMix(j["x"].get<float>()); else Rue.centra(); }
  else if (t == "dacset") Rue.pon(j.value("k", ""), j.value("v", -1));
  else if (t == "dacver") Pan.ver = j.value("on", false);
  else if (t == "dacico") Pan.ponIconos(j.value("i", json::object()));
  else if (t == "dacimg") Pan.ponImagen(j);
  else if (t == "galpon") Pan.guardaSrc(j);
  else if (t == "gallee") Dac::leeSrc(j.value("id", ""), [&](const json& x) { post(v, x); });
  else if (t == "galquita") Dac::quitaG(j.value("id", ""));
  else if (t == "padpon") Ex.padPon(j);
  else if (t == "padquita") Ex.padQuita(j.value("id", ""));
  else if (t == "padtoca") Ex.padToca(Cab, j.value("id", ""), j.value("yo", true), .8f);
  else if (t == "prueba") { string a = j.value("a", ""); if (a == "graba") { int i = j.value("i", 0); auto q = M.micv.find(elMic(i).value("id", "")); Ex.graba(Cab, i, q == M.micv.end() ? L"" : q->second); } if (a == "guarda") Ex.guardar(); if (a == "para") Ex.prueba.parar(); if (a == "bucle") { if (j.value("on", false)) { Ex.prueba.parar(); Ex.fxB = ""; Ex.bucle.tocar(Ex.cruda, Cab.diadema, leerFx(elMic(Ex.cm).value("fx", json()), true)); } else Ex.bucle.parar(); } if (a == "oir") Ex.procesa(elMic(Ex.cm), j.value("k", "a")[0], Cab.diadema); }
  else if (t == "arregla") { Cab.rearmar(M); post(v, {{"t", "aviso"}, {"x", "Reconectando los cables…"}}); }
  else if (t == "estado") post(v, estado());
  else if (t == "error") logf("interfaz: %s", j.value("x", "").substr(0, 500).c_str());
}
static void fit(View& v) { if (v.c) { RECT r; GetClientRect(v.w, &r); v.c->putBounds(r); } }
static void drop(View& v) { if (v.v) { v.v->Release(); v.v = nullptr; } if (v.c) { v.c->Close(); v.c->Release(); v.c = nullptr; } v.ready = false; }
static void noWeb() { static bool ya = false; if (ya) return; ya = true; MessageBoxW(0, L"Falta el componente WebView2 de Microsoft, que suele venir con Windows 11.\n\nInstálalo desde: https://go.microsoft.com/fwlink/p/?LinkId=2124703", APP, MB_ICONINFORMATION); }
static wstring html() { static wstring h; if (h.empty()) { HRSRC r = FindResourceW(HI, MAKEINTRESOURCEW(10), RT_RCDATA); h = u16(string((char*)LockResource(LoadResource(HI, r)), SizeofResource(HI, r))); } return h; }
static int Gen = 0;   // las respuestas de un intento viejo se descartan
static void attach(View& v);
// Si la interfaz no carga o deja de contestar, se tira y se vuelve a crear
static void rehacer(View& v) { logf("interfaz: %s no contesta, se vuelve a cargar (%d)", v.mini ? "menu" : "ventana", ++v.intentos); Gen++; for (View* q : {&Main, &Mini}) { if (q->v) { q->v->Release(); q->v = nullptr; } if (q->c) { q->c->Close(); q->c->Release(); q->c = nullptr; } q->ready = q->busy = false; q->oye = q->pide = 0; } if (Env) { Env->Release(); Env = nullptr; } EnvBusy = false; for (View* q : {&Main, &Mini}) if (q->w && q->show) attach(*q); }
static void latido(View& v) {
  if (!v.show || !v.w || IsIconic(v.w) || v.intentos >= 6) { v.pide = 0; return; } ULONGLONG t = GetTickCount64();
  if (!v.ready) { if (!v.c && !v.busy && !EnvBusy) attach(v); if (!v.pide) v.pide = t; else if (t - v.pide > 9000) rehacer(v); return; }
  if (v.oye < v.pide) { if (t - v.pide > 6000) rehacer(v); return; } if (t - v.pide > 5000) { v.pide = t; post(v, {{"t", "ping"}}); }
}
static void attach(View& v) {
  if (v.c || v.busy || !v.w) return; v.busy = true;
  if (!Env) { if (EnvBusy) { v.busy = false; return; } EnvBusy = true; static decltype(&CreateEventW) dummy; (void)dummy;
    SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS", L"--disable-features=TSFImeSupport,StylusHandwritingWin");   // sin el servicio de escritura de Windows (ctfmon.exe), que en algunas PC falla y saca una ventana de error; se sigue escribiendo igual
    typedef HRESULT(__stdcall * Fn)(LPCWSTR, LPCWSTR, IUnknown*, IUnknown*); static Fn fn = nullptr; if (!fn) { wstring p = file(L"WebView2Loader.dll"); HRSRC r = FindResourceW(HI, MAKEINTRESOURCEW(11), RT_RCDATA); if (FILE* f = _wfopen(p.c_str(), L"wb")) { fwrite(LockResource(LoadResource(HI, r)), 1, SizeofResource(HI, r), f); fclose(f); } if (HMODULE m = LoadLibraryExW(p.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH)) fn = (Fn)(void*)GetProcAddress(m, "CreateCoreWebView2EnvironmentWithOptions"); }
    int ge = Gen; auto* cb = new WvCall<HRESULT, WvEnv*>([ge](HRESULT h, WvEnv* e) { if (ge != Gen) return; EnvBusy = false; Main.busy = Mini.busy = false; if (FAILED(h) || !e) { logf("WebView2: entorno %08lx", h); noWeb(); return; } Env = e; e->AddRef(); if (Main.w && Main.show) attach(Main); if (Mini.w && Mini.show) attach(Mini); });
    HRESULT h = fn ? fn(nullptr, file(L"web").c_str(), nullptr, cb) : E_FAIL; cb->Release(); if (FAILED(h)) { EnvBusy = false; v.busy = false; logf("WebView2 no arranca: %08lx", h); noWeb(); } return; }
  View* pv = &v; int ge = Gen; auto* cb = new WvCall<HRESULT, WvController*>([pv, ge](HRESULT h, WvController* c) {
    if (ge != Gen) { if (c) c->Close(); return; } View& v = *pv; v.busy = false; v.pide = 0; if (FAILED(h) || !c) { logf("WebView2: ventana %08lx", h); return; } v.c = c; c->AddRef(); c->getCore(&v.v); WvController2* c2; if (SUCCEEDED(c->QueryInterface(IID_WvController2, (void**)&c2))) { HRESULT q = c2->putBack(0); if (FAILED(q)) logf("interfaz: fondo transparente %08lx", q); c2->Release(); } else logf("interfaz: sin fondo transparente");
    WvSettings* s; if (SUCCEEDED(v.v->getSettings(&s))) { s->putDevTools(FALSE); s->putMenus(FALSE); s->putStatus(FALSE); s->putZoom(FALSE); s->putHost(FALSE); s->Release(); }
    auto* m = new WvCall<WvCore*, WvMsgArgs*>([pv](WvCore*, WvMsgArgs* a) { LPWSTR w; if (FAILED(a->getJson(&w))) return; string x = u8(w); CoTaskMemFree(w); try { onMsg(*pv, json::parse(x)); } catch (std::exception& e) { logf("mensaje: %s", e.what()); } }); INT64 tk; v.v->addMessage(m, &tk); m->Release();
    fit(v); c->putVisible(v.show); wstring d = html(); if (v.mini) { size_t i = d.find(L"<html"); d.insert(i + 5, L" class=\"mini\""); } v.v->NavigateToString(d.c_str()); c->MoveFocus(0); if (!v.show) v.hid = GetTickCount64();
  }); if (HRESULT h = Env->CreateController(v.w, cb); FAILED(h)) { v.busy = false; logf("WebView2: ventana %08lx", h); } cb->Release();
}
static LRESULT CALLBACK Proc(HWND w, UINT m, WPARAM a, LPARAM l) {
  View* v = w == Main.w ? &Main : w == Mini.w ? &Mini : nullptr;
  switch (m) {
    case WM_SIZE: if (v) { fit(*v); if (v == &Main && v->c) v->c->putVisible(a != SIZE_MINIMIZED); if (v == &Main && Bar.w) barra(); } return 0;
    case WM_MOVE: if (v && v->c && !Moviendo) v->c->NotifyMoved(); if (v == &Main && Bar.w) barra(); return 0;
    case WM_EXITSIZEMOVE: if (v == &Mini && FM) sitio("menu", w); return 0;
    case WM_SETFOCUS: if (v && v->c) v->c->MoveFocus(0); return 0;
    case WM_ERASEBKGND: { RECT r; GetClientRect(w, &r); FillRect((HDC)a, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; }
    case WM_GETMINMAXINFO: if (w == Main.w || !Main.w) { UINT d = GetDpiForWindow(w); ((MINMAXINFO*)l)->ptMinTrackSize = {MulDiv(980, d, 96), MulDiv(620, d, 96)}; } return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(w, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_NCACTIVATE: if (v == &Mini && FM) return DefWindowProcW(w, m, TRUE, -1); if (v == &Main && Cristal) return DefWindowProcW(w, m, TRUE, l); break;
    case WM_SETTINGCHANGE: if (v == &Main) look(w); else if (v == &Mini) aclarar(w, MOp); if (v) post(*v, {{"t", "vidrio"}, {"v", vidrioWin()}, {"ver", VER}}); break;   // sin esto Windows le quita el desenfoque al perder el foco
    case WM_ACTIVATE: if (v == &Mini && !FM && LOWORD(a) == WA_INACTIVE) { HWND o = (HWND)l; if (!o || !IsChild(w, o)) hide(Mini); } return 0;
    case WM_CLOSE: if (v == &Main && !opt("bandeja", true)) { Quit = true; DestroyWindow(Host); } else if (v) hide(*v); return 0;
  } return DefWindowProcW(w, m, a, l);
}
// La ventana se prepara tapada mientras corre la apertura; asi aparece ya lista
static Apertura Ape; static bool Tapa = false, YaAbrio = false;
static void tapar(bool on) { Tapa = on; BOOL k = on; if (Main.w) DwmSetWindowAttribute(Main.w, 13, &k, 4); }
static int optN(const char* k, int d) { const json o = Cfg.value("opt", json::object()); return o.is_object() && o.contains(k) && o[k].is_number() ? o[k].get<int>() : d; }
static void apertura(bool otra = false) {   // otra: la pidio desde Ajustes
  if (!otra && (YaAbrio || !opt("apan", true))) { YaAbrio = true; return; } YaAbrio = true; bool llamada = false; for (auto& s : M.ses) llamada |= s.second.in && s.second.act; int vol = opt("apso", true) && !llamada ? std::clamp(optN("apvo", 60), 0, 100) : 0; if (llamada) logf("apertura sin sonido: hay una app con el microfono");
  HWND h = Host; if (Ape.empezar(HI, vol, [h] { PostMessageW(h, WM_DESTAPA, 0, 0); })) { if (!otra) Tapa = true; }
}
static void open(View& v) {
  if (&v == &Main && !YaAbrio) apertura();
  if (!v.w) { UINT d = GetDpiForSystem(); if (v.mini) { v.w = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"ReSonarV", APP, WS_POPUP, 0, 0, MulDiv(400, d, 96), MulDiv(520, d, 96), 0, 0, HI, 0); int c = 2, b = 3; BOOL k = TRUE; DwmSetWindowAttribute(v.w, 20, &k, 4); DwmSetWindowAttribute(v.w, 33, &c, 4); DwmSetWindowAttribute(v.w, 38, &b, 4); MARGINS g{-1, -1, -1, -1}; DwmExtendFrameIntoClientArea(v.w, &g); flotar(); aclarar(v.w, MOp); RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); RECT r; GetWindowRect(v.w, &r); SetWindowPos(v.w, HWND_TOPMOST, a.right - (r.right - r.left) - 12, a.bottom - (r.bottom - r.top) - 12, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE); }
    else { RECT a; SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0); int W = std::min<int>(MulDiv(1280, d, 96), a.right - a.left - 40), H = std::min<int>(MulDiv(800, d, 96), a.bottom - a.top - 40); v.w = CreateWindowExW(0, L"ReSonarV", APP, WS_OVERLAPPEDWINDOW, a.left + (a.right - a.left - W) / 2, a.top + (a.bottom - a.top - H) / 2, W, H, 0, 0, HI, 0); look(v.w); if (Tapa) tapar(true); if (opt("encima", false)) SetWindowPos(v.w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); } }
  v.show = true; v.hid = 0; v.pide = v.ready ? GetTickCount64() : 0; v.intentos = 0; if (v.ready) post(v, {{"t", "ping"}}); attach(v); if (v.c) v.c->putVisible(TRUE); if (v.mini && FM) { ShowWindow(v.w, SW_SHOWNOACTIVATE); vivo(); } else { ShowWindow(v.w, IsIconic(v.w) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(v.w); } listen(); M.scan(); postState(v); post(v, {{"t", "abierta"}}); if (&v == &Main && Mini.show && !FM) hide(Mini);
}
static void hide(View& v) { if (!v.show) return; v.show = false; if (!v.mini) Pan.ver = false; v.hid = GetTickCount64(); if (HWND f = GetFocus(); f && (f == v.w || IsChild(v.w, f))) SetFocus(v.w); if (v.c) v.c->putVisible(FALSE); if (v.mini && GetForegroundWindow() == v.w && Main.show && !IsIconic(Main.w)) SetForegroundWindow(Main.w); ShowWindow(v.w, SW_HIDE);   /* primero suelta el teclado: esconder la ventana con el foco dentro deja colgado al servicio de escritura de Windows */ if (!v.mini) barra(); listen(); }
static LRESULT CALLBACK HostProc(HWND w, UINT m, WPARAM a, LPARAM l) {
  if (m == TaskbarMsg && m) { tray(NIM_ADD); return 0; }
  switch (m) {
    case WM_SHOWME: open(Main); return 0;
    case WM_DESLIZA: if (Mini.w && Mini.show && FM && !Moviendo) { Moviendo = true; post(Mini, {{"t", "quieto"}, {"on", true}}); ReleaseCapture(); bool q = deslizar(Mini.w); Moviendo = false; if (Mini.c) Mini.c->NotifyMoved(); post(Mini, {{"t", "quieto"}, {"on", false}}); if (q) sitio("menu", Mini.w); vivo(); } return 0;
    case WM_DESTAPA: if (Tapa) { tapar(false); if (Main.show) SetForegroundWindow(Main.w); } return 0;
    case WM_HOTKEY: if (a == 1) muteMics(-1); else if (a == 2) { if (FM) ponFlo("menu", false); else if (Mini.show) hide(Mini); else open(Mini); } else if (Dev* d = M.defOut()) { float g = d->vol ? M.volDe(*d) : 0; int lim = 100; const json o = Cfg.value("opt", json::object()); if (o.is_object() && o.contains("lim") && o["lim"].is_number()) lim = o["lim"]; ponVol(d, std::clamp(roundf(g * 100) + (a == 3 ? 2 : -2), 0.f, (float)std::max(lim, (int)roundf(g * 100)))); postState(Main); postState(Mini); } return 0;
    case WM_TRAY: if (l == WM_LBUTTONUP) { if (FM) ponFlo("menu", false); else if (Mini.show || GetTickCount64() - Mini.hid < 250) hide(Mini); else open(Mini); } else if (l == WM_LBUTTONDBLCLK) open(Main); else if (l == WM_MBUTTONUP) muteMics(-1); else if (l == NIN_BALLOONUSERCLICK) open(Main);
      else if (l == WM_RBUTTONUP) { HMENU h = CreatePopupMenu(); AppendMenuW(h, 0, 1, tx(L"Abrir", L"Open")); AppendMenuW(h, 0, 2, TrayMuted ? tx(L"Activar micrófonos", L"Unmute microphones") : tx(L"Silenciar micrófonos", L"Mute microphones")); AppendMenuW(h, MF_SEPARATOR, 0, 0); AppendMenuW(h, 0, 3, tx(L"Salir", L"Exit")); POINT p; GetCursorPos(&p); SetForegroundWindow(w); int c = TrackPopupMenu(h, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, w, 0); DestroyMenu(h); if (c == 1) open(Main); if (c == 2) muteMics(-1); if (c == 3) { Quit = true; DestroyWindow(w); } } return 0;
    case WM_TIMER:
      if (a == T_TEC) { mirarAtajos(); return 0; } if (a == T_LV) paso_rueda();
      if (a == T_LV) { bool vis = (Main.show && !IsIconic(Main.w) && Main.ready) || (Mini.show && Mini.ready); static int skip = 0; bool work = vis || Pan.usa(); for (auto& c : M.ch) work |= c.parejo || c.ceder > 0; if (!work && ++skip % 16) return 0; json j = M.tick(vis); alDia(); if (vis && j.contains("d")) for (auto& x : Cab.mic) if (x.suena && !x.caido && j["d"].contains(u8(x.de))) { int q[2]; static int va[2][2] = {}; for (int k = 0; k < 2; k++) { q[k] = (int)lroundf(std::min(1.f, (k ? x.vivo : x.sale).exchange(0)) * 1000); int& u = va[&x - Cab.mic][k]; if (!q[k]) q[k] = u * 3 / 4; u = q[k]; } j["d"][u8(x.de)] = {q[0], q[0], q[1]}; /* sale a las apps, entra */ }
        if (vis) { json c = json::object(); static std::map<string, std::array<int, 2>> an; for (auto& x : Cab.canal) if (!x.second.de.empty()) { int q[2] = {(int)lroundf(std::min(1.f, x.second.saL.exchange(0)) * 1000), (int)lroundf(std::min(1.f, x.second.saR.exchange(0)) * 1000)}; auto& u = an[x.first]; for (int k = 0; k < 2; k++) { if (!x.second.suena) q[k] = 0; else if (!q[k]) q[k] = u[k] * 3 / 4; u[k] = q[k]; } float g = M.mando(x.second.a); c[x.first] = {(int)(q[0] * g), (int)(q[1] * g)}; } if (!c.empty()) j["c"] = c; }   /* lo que de verdad pasa por el canal */ if (vis) { if (Main.show) post(Main, j); if (Mini.show) post(Mini, j); } }
      if (a == T_SCAN) { static int min = 0; if (++min % 20 == 0) Cab.recuerdaVoz(); latido(Main); latido(Mini); if (FM) vivo(); Pil.arriba(); Cab.paso(M, micNames()); M.scan(); M.general(); apuntaVol(); trayState(); aLaVista(); barra(); Mal = M.salidaMal(); buscaSola(); { static int ac = -1; if (int c = Act.cam; c != ac) { ac = c; post(Main, Act.estado()); } } for (View* v : {&Main, &Mini}) if (v->show) { static string last[2]; string s = estadoM(false).dump(-1, ' ', false, json::error_handler_t::replace); string& o = last[v->mini]; if (s != o) { o = s; postState(*v); listen(); } } else if (v->c && v->hid && GetTickCount64() - v->hid > 45000) drop(*v); }   // oculta: la interfaz se descarga y queda solo el motor
      if (a == T_SAVE) { KillTimer(w, T_SAVE); saveCfg(); } return 0;
    case WM_ENDSESSION: if (a) { DeleteFileW(file(L"abierto").c_str()); saveCfg(); M.ruJ = M.ruC = 1; M.general(true); M.apply(); Rue.parar(); Pan.parar(); Bat.parar(); Cab.parar(M); } return 0;
    case WM_DESTROY: Act.parar(); Ape.parar(); Pil.cerrar(); Bar.cerrar(); DeleteFileW(file(L"abierto").c_str()); M.ruJ = M.ruC = 1; M.general(true); M.apply(); Rue.parar(); Pan.parar(); Bat.parar(); Cab.parar(M); tray(NIM_DELETE); saveCfg(); PostQuitMessage(0); return 0;
  } return DefWindowProcW(w, m, a, l);
}
// Abierto se esconde y escondido se abre. Al pulsar el boton, el menu normal ya se cerro solo por perder el foco: por eso se mira hace cuanto
static void rapido() { if (FM) { if (!Mini.show) open(Mini); else ponFlo("menu", false); } else if (Mini.show || GetTickCount64() - Mini.hid < 700) hide(Mini); else open(Mini); }
// Ventanas flotantes: el menu rapido fijo y la bateria. Cada una recuerda su sitio, tambien en otra pantalla
static std::vector<Bateria::Item> lasBat() { std::vector<Bateria::Item> l; { std::lock_guard<std::mutex> k(Bat.m); l = Bat.l; } const json no = flo("bno", json::array()); l.erase(std::remove_if(l.begin(), l.end(), [&](const Bateria::Item& x) { for (auto& q : no) if (q == x.n) return true; return false; }), l.end()); return l; }
static float num(const char* k, float d) { return Cfg.contains("flo") && Cfg["flo"].is_object() && Cfg["flo"].contains(k) && Cfg["flo"][k].is_number() ? Cfg["flo"][k].get<float>() : d; }
static void bateriaBaja(const std::vector<Bateria::Item>& l) { static std::set<string> ya; float lim = num("bav", 15); for (auto& x : l) { if (x.c || x.p > lim + 5) ya.erase(x.n); else if (lim > 0 && x.p <= lim && ya.insert(x.n).second) globo(tx(L"Bater\u00eda baja", L"Low battery"), u16(x.n) + L": " + std::to_wstring(x.p) + L" %"); } }
static void barra() { if (!Main.w) return; Bar.crear(HI, Main.w); if (!Bar.orden) Bar.orden = [](int q) { if (q == 0) ponFlo("bat", !Pil.w); if (q == 1) ponFlo("menu", !FM); if (q == 2) post(Main, {{"t", "ve"}, {"a", "addons"}}); }; bool b = Pil.w; auto l = lasBat(); static string an; string s = std::to_string(b) + std::to_string(FM); for (auto& x : l) s += x.n + std::to_string(x.p) + std::to_string(x.c); if (s != an) { an = s; Bar.bat = b; Bar.menu = FM; Bar.l = l; Bar.pintar(); } Bar.sitio(Main.show && !Tapa && opt("barraadd", true)); }
static void ponFlo(const char* k, bool on) { if (!Cfg.is_object()) return; if (!Cfg.contains("flo") || !Cfg["flo"].is_object()) Cfg["flo"] = json::object(); Cfg["flo"][k] = on; applyCfg(nullptr); }
static void flotar() {
  if (!Pil.orden) Pil.orden = [](int q) { if (q == 1) open(Main); if (q == 2) ponFlo("bat", false); if (q == 3) sitio("bat", Pil.w); };
  bool b = flo("bat", false).get<bool>(), m = flo("menu", false).get<bool>(); float tr = 25; if (Cfg.contains("flo") && Cfg["flo"].is_object() && Cfg["flo"].contains("tb") && Cfg["flo"]["tb"].is_number()) tr = Cfg["flo"]["tb"].get<float>(); float f = 1 - std::clamp(tr, 0.f, 100.f) / 100;
  if (b) { Pil.l = lasBat(); Pil.fondo = f; Pil.tam = std::clamp(num("bta", 100), 60.f, 160.f) / 100; Pil.vert = flo("bve", false).get<bool>(); Pil.fija = fijo("bat"); Pil.vidrio = Cfg.contains("opt") && Cfg["opt"].is_object() && Cfg["opt"].value("tema", "") == "Cristal"; Pil.pintar(); if (!Pil.w) { POINT p{}; bool hay = sitio("bat", p); Pil.mostrar(HI, p.x, p.y, hay); } } else Pil.cerrar();
  { float tm = 35; if (Cfg.contains("flo") && Cfg["flo"].is_object() && Cfg["flo"].contains("tm") && Cfg["flo"]["tm"].is_number()) tm = Cfg["flo"]["tm"].get<float>(); MOp = 1 - std::clamp(tm, 0.f, 100.f) / 100 * .7f; aclarar(Mini.w, MOp); }
  if (m != FM) { FM = m; if (m) { if (!Mini.show) open(Mini); } else hide(Mini); } barra();
}
// Quita todo lo que puso el instalador. Los cables de VB-Audio se quedan: otros programas pueden usarlos
static int desinstalar() {
  wchar_t e[1024]; GetModuleFileNameW(0, e, 1024); if (!IsUserAnAdmin()) { ShellExecuteW(0, L"runas", e, L"--desinstalar", 0, SW_SHOW); return 0; }
  if (MessageBoxW(0, L"\u00bfQuitar Re-Sonar de esta PC?\n\nLos cables de VB-Audio recuperan sus nombres y se quedan instalados. Si no los usas, desinst\u00e1lalos aparte.", APP, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
  for (int i = 0; i < 60; i++) { HWND w = FindWindowW(L"ReSonarH", 0); if (!w) break; if (!(i % 20)) PostMessageW(w, WM_CLOSE, 0, 0); Sleep(100); } aplicar(planOriginal(), true); autostart(false); RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Re-Sonar"); RegDeleteKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Re-Sonar", KEY_WOW64_64KEY, 0);
  wchar_t s[MAX_PATH]; GetSystemDirectoryW(s, MAX_PATH); ShellExecuteW(0, 0, (wstring(s) + L"\\schtasks.exe").c_str(), L"/delete /f /tn \"Re-Sonar nombres\"", 0, SW_HIDE);
  for (int k : {CSIDL_COMMON_PROGRAMS, CSIDL_COMMON_DESKTOPDIRECTORY}) { wchar_t d[MAX_PATH]; if (SUCCEEDED(SHGetFolderPathW(0, k, 0, 0, d))) DeleteFileW((wstring(d) + L"\\Re-Sonar.lnk").c_str()); }
  wstring dir = e; dir.resize(dir.rfind(L'\\')); for (auto n : {L"\\WebView2Loader.dll", L"\\ruido.dll", L"\\Licencias.txt"}) DeleteFileW((dir + n).c_str()); MoveFileExW(e, 0, MOVEFILE_DELAY_UNTIL_REBOOT); MoveFileExW(dir.c_str(), 0, MOVEFILE_DELAY_UNTIL_REBOOT); MessageBoxW(0, L"Re-Sonar se quit\u00f3. Los \u00faltimos archivos se borran al reiniciar.", APP, MB_ICONINFORMATION); return 0;
}
// Si se cae: se anota donde y se abre otra vez, sin insistir si vuelve a caerse enseguida
static ULONGLONG TIni = 0;
static void cayo(const char* q, DWORD c, void* d) {
  static LONG una = 0; if (InterlockedExchange(&una, 1)) return; HMODULE m = 0; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)d, &m); wchar_t n[MAX_PATH] = L"?"; if (m) GetModuleFileNameW(m, n, MAX_PATH); wchar_t* b = wcsrchr(n, L'\\'); logf("SE CAYO: %s %08lx en %s+%llx, a los %llu s", q, c, u8(b ? b + 1 : n).c_str(), (unsigned long long)((BYTE*)d - (BYTE*)m), (GetTickCount64() - TIni) / 1000);
  if (GetTickCount64() - TIni < 60000) return; wchar_t e[MAX_PATH + 40]; e[0] = L'"'; DWORD k = GetModuleFileNameW(0, e + 1, MAX_PATH); wcscpy(e + 1 + k, L"\" --bandeja --reabre"); STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION p{}; CreateProcessW(0, e, 0, 0, FALSE, 0, 0, 0, &s, &p); }
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR cmd, int) {
  if (wcsstr(cmd, L"--nombres")) {   // copia con permiso de administrador: solo pone o quita los nombres
    CoInitialize(0); wchar_t d[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, d); Dir = wstring(d) + L"\\Re-Sonar"; CreateDirectoryW(Dir.c_str(), 0); aplicar(wcsstr(cmd, L"--nombres-no") ? planOriginal() : deJson(Cables::leer(L"nombres.json")), true); return 0; }
  if (wcsstr(cmd, L"--desinstalar")) { CoInitialize(0); wchar_t d[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, d); Dir = wstring(d) + L"\\Re-Sonar"; return desinstalar(); }
  HI = h; bool quiet = wcsstr(cmd, L"--bandeja"); if (wcsstr(cmd, L"--reabre")) for (int i = 0; i < 50 && FindWindowW(L"ReSonarH", 0); i++) Sleep(100); CreateMutexW(0, TRUE, L"Local\\ReSonarUnica"); if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND o = FindWindowW(L"ReSonarH", 0)) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, WM_SHOWME, 0, 0); } return 0; }
  timeBeginPeriod(1); { PROCESS_POWER_THROTTLING_STATE q{PROCESS_POWER_THROTTLING_CURRENT_VERSION, 0x1 | 0x4, 0}; SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &q, sizeof q); } SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); OleInitialize(0); ULONG_PTR gt; Gdiplus::GdiplusStartupInput gi; Gdiplus::GdiplusStartup(&gt, &gi, 0); wchar_t b[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, b); Dir = wstring(b) + L"\\Re-Sonar"; CreateDirectoryW(Dir.c_str(), 0); logf("---- version " VER); if (HWND o = FindWindowW(L"BullaH", 0)) { PostMessageW(o, WM_CLOSE, 0, 0); for (int i = 0; i < 50 && IsWindow(o); i++) Sleep(100); } mudar(b); TIni = GetTickCount64(); if (GetFileAttributesW(file(L"abierto").c_str()) != INVALID_FILE_ATTRIBUTES) logf("la vez pasada no se cerro bien"); if (FILE* f = _wfopen(file(L"abierto").c_str(), L"wb")) fclose(f);
  SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* e) -> LONG { cayo("fallo", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress); TerminateProcess(GetCurrentProcess(), 3); return EXCEPTION_EXECUTE_HANDLER; }); std::set_terminate([] { cayo("excepcion", 0, __builtin_return_address(0)); TerminateProcess(GetCurrentProcess(), 3); }); Act.mia = VER;
  string s = readAll(file(L"config.json")); if (!s.empty()) { Cfg = json::parse(s, nullptr, false); if (Cfg.is_discarded() || !Cfg.is_object()) { logf("config dañada, se guarda aparte"); MoveFileExW(file(L"config.json").c_str(), file(L"config-danada.json").c_str(), MOVEFILE_REPLACE_EXISTING); Cfg = json::object(); } }
  Nuevo = Cfg.empty(); if (Cfg.contains("dac") && Cfg["dac"].is_object() && Cfg["dac"].contains("texto") && Cfg["dac"]["texto"] == "BULLA") Cfg["dac"]["texto"] = "RE-SONAR"; { HKEY k; bool w = false; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_QUERY_VALUE, &k)) { w = !RegQueryValueExW(k, APP, 0, 0, 0, 0); RegCloseKey(k); } if (!Cfg["opt"].is_object()) Cfg["opt"] = json::object(); Cfg["opt"]["win"] = w;
    wchar_t v[300]; DWORD n = sizeof v; if (Cfg.value("salida", "").empty() && !RegGetValueW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Salida", RRF_RT_REG_SZ, 0, v, &n)) Cfg["salida"] = u8(v); }
  { wchar_t i[8] = {}; DWORD n = sizeof i; if (!RegGetValueW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Idioma", RRF_RT_REG_SZ, 0, i, &n)) { Cfg["opt"]["idioma"] = wcscmp(i, L"en") ? "es" : "en"; RegDeleteKeyValueW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Idioma"); } else if (!Cfg["opt"].contains("idioma")) Cfg["opt"]["idioma"] = !Nuevo || PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH ? "es" : "en"; ponIdioma(); }
  IcoOn = (HICON)LoadImageW(h, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0); IcoOff = (HICON)LoadImageW(h, MAKEINTRESOURCEW(2), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
  WNDCLASSW c{}; c.hInstance = h; c.lpfnWndProc = HostProc; c.lpszClassName = L"ReSonarH"; RegisterClassW(&c); c.lpfnWndProc = Proc; c.lpszClassName = L"ReSonarV"; c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c);
  Host = CreateWindowExW(WS_EX_TOOLWINDOW, L"ReSonarH", APP, WS_POPUP, 0, 0, 0, 0, 0, 0, h, 0); TaskbarMsg = RegisterWindowMessageW(L"TaskbarCreated"); Mini.mini = true; M.start(); try { if (!Cfg.empty()) { M.rules(Cfg); Cab.alta = opt("hz96", true); leerAtajos(); Cab.efectos(Cfg); Pan.ajustes(Cfg); } } catch (std::exception& e) { logf("config: %s", e.what()); }
  Pan.arrancar(); Rue.arrancar(); Bat.arrancar(); tray(NIM_ADD); trayState(); hotkey(); SetTimer(Host, T_LV, 16, 0); SetTimer(Host, T_SCAN, 1000, 0); { HKEY k; DWORD x = 0, n = 4; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", 0, KEY_ALL_ACCESS, &k)) { if (!RegQueryValueExW(k, L"Recien", 0, 0, (BYTE*)&x, &n) && x) YaAbrio = true; RegDeleteValueW(k, L"Recien"); RegCloseKey(k); } } /* recien instalado: el instalador ya mostro el logo */ if (!quiet) open(Main); flotar();
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
