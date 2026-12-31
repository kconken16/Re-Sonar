// Instalador de Re-Sonar: programa, cables virtuales, accesos y desinstalador. Un solo archivo.
#include "../src/nombres.h"
#include "../src/wv2.h"
#include <urlmon.h>
#include <softpub.h>
#include <wintrust.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <thread>
#include "sonido.h"
#define WM_WEB (WM_APP + 1)
static Sonido Son;
static HINSTANCE HI; static HWND Win; static WvController* Ctl; static WvCore* Web; static wstring Prog, Exe; static bool Trabajando = false, Reinicio = false, SinWeb = false; static std::vector<string> Mal; static bool En = false;
static string tr(const char* es, const char* en) { return En ? en : es; }

static void avisar(const json& j) { PostMessageW(Win, WM_WEB, 0, (LPARAM) new wstring(u16(j.dump()))); }
static bool sacar(int id, const wstring& p) { HRSRC r = FindResourceW(HI, MAKEINTRESOURCEW(id), RT_RCDATA); if (!r) return false; DWORD n = SizeofResource(HI, r); FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; bool ok = fwrite(LockResource(LoadResource(HI, r)), 1, n, f) == n; return fclose(f) == 0 && ok; }
static wstring sistema(const wchar_t* e) { wchar_t s[MAX_PATH]; GetSystemDirectoryW(s, MAX_PATH); return wstring(s) + L"\\" + e; }
// Devuelve el codigo de salida, o -1 si no arranco o no termino
static int correr(const wstring& e, const wstring& args, const wstring& dir, bool oculto, DWORD ms) {
  wstring c = L"\"" + e + L"\" " + args; STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION p{}; if (!CreateProcessW(e.c_str(), &c[0], 0, 0, FALSE, oculto ? CREATE_NO_WINDOW : 0, 0, dir.c_str(), &si, &p)) { logf("no arranca %s: %lu", u8(e).c_str(), GetLastError()); return -1; }
  DWORD r = (DWORD)-1; if (WaitForSingleObject(p.hProcess, ms) == WAIT_OBJECT_0) GetExitCodeProcess(p.hProcess, &r); CloseHandle(p.hThread); CloseHandle(p.hProcess); logf("%s %s: %d", u8(e.substr(e.rfind(L'\\') + 1)).c_str(), u8(args).c_str(), (int)r); return (int)r;
}
static bool deVB(const wstring& file) {   // firma valida y de VB-Audio (Vincent Burel)
  WINTRUST_FILE_INFO fi{}; fi.cbStruct = sizeof fi; fi.pcwszFilePath = file.c_str(); GUID act = WINTRUST_ACTION_GENERIC_VERIFY_V2; WINTRUST_DATA wd{}; wd.cbStruct = sizeof wd; wd.dwUIChoice = WTD_UI_NONE; wd.fdwRevocationChecks = WTD_REVOKE_NONE; wd.dwUnionChoice = WTD_CHOICE_FILE; wd.pFile = &fi; wd.dwStateAction = WTD_STATEACTION_VERIFY;
  LONG r = WinVerifyTrust(0, &act, &wd); string quien; if (!r) if (auto* d = WTHelperProvDataFromStateData(wd.hWVTStateData)) if (auto* s = WTHelperGetProvSignerFromChain(d, 0, FALSE, 0)) if (auto* c = WTHelperGetProvCertFromChain(s, 0)) { wchar_t n[256]; CertGetNameStringW(c->pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, 0, n, 256); quien = u8(n); }
  wd.dwStateAction = WTD_STATEACTION_CLOSE; WinVerifyTrust(0, &act, &wd); logf("firma %s: %08lx %s", u8(file.substr(file.rfind(L'\\') + 1)).c_str(), r, quien.c_str()); return r == 0;
}
static wstring buscar(const wstring& dir, const wchar_t* n) { WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f); wstring o; if (h == INVALID_HANDLE_VALUE) return o; do { if (f.cFileName[0] == L'.') continue; wstring p = dir + L"\\" + f.cFileName; if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) o = buscar(p, n); else if (!_wcsicmp(f.cFileName, n)) o = p; } while (o.empty() && FindNextFileW(h, &f)); FindClose(h); return o; }
static bool bajar(const wstring& u, const wstring& p) { HRESULT h = E_FAIL; for (int i = 0; i < 2 && FAILED(h); i++) h = URLDownloadToFileW(0, u.c_str(), p.c_str(), 0, 0); logf("descarga %s: %08lx", u8(u).c_str(), h); return SUCCEEDED(h); }

struct Pack { const wchar_t *carpeta, *url, *pagina, *patron, *exe, *args; };
static const wchar_t* BASE = L"https://download.vb-audio.com/Download_CABLE/";
static const Pack PACK[3] = {   // si VB-Audio cambia de version, se lee el enlace nuevo de su pagina oficial
  {L"canales", L"VoicemeeterSetup_v2134.zip", L"https://vb-audio.com/Voicemeeter/banana.htm", L"VoicemeeterSetup_v", L"voicemeeterprosetup.exe", L"-install"},
  {L"mic1", L"VBCABLE_Driver_Pack46.zip", L"https://vb-audio.com/Cable/", L"VBCABLE_Driver_Pack", L"VBCABLE_Setup_x64.exe", L"-h -i -H"},
  {L"mic2", L"HiFiCableAsioBridgeSetup_v1007.zip", L"https://vb-audio.com/Cable/", L"HiFiCableAsioBridgeSetup_v", L"HiFiCableAsioBridgeSetup.exe", L"-h -i -H"}};
static int cuantos(int g) { int n = 0; for (auto& c : inventario()) n += c.g == g && !c.in; return n; }
static bool bajarPack(const Pack& p, const wstring& zip, const wstring& tmp) {
  if (bajar(wstring(BASE) + p.url, zip)) return true; wstring h = tmp + L"\\pagina.htm"; if (!bajar(p.pagina, h)) return false; string s; if (FILE* f = _wfopen(h.c_str(), L"rb")) { char b[8192]; size_t n; while ((n = fread(b, 1, sizeof b, f))) s.append(b, n); fclose(f); }
  string k = u8(p.patron); size_t i = s.find(k); if (i == string::npos) return false; size_t e = i + k.size(); while (e < s.size() && isdigit((unsigned char)s[e])) e++; if (s.compare(e, 4, ".zip")) return false; return bajar(BASE + u16(s.substr(i, e - i)) + L".zip", zip);
}
static string cable(int g, const wstring& tmp) {   // vacio = bien
  static const char *Q[3] = {"los canales", "tu primer micrófono", "tu segundo micrófono"}, *I[3] = {"the channels", "your first microphone", "your second microphone"}; int hay = cuantos(g); logf("cables de %s: %d", Q[g], hay); if (hay >= (g ? 1 : 4)) return "";
  if (!g && hay) return tr("Hay un Voicemeeter viejo. Desinstálalo en Aplicaciones de Windows, reinicia y abre este instalador otra vez.", "There is an old Voicemeeter. Uninstall it in Windows Apps, restart and open this installer again.");
  const Pack& p = PACK[g]; wstring dir = tmp + L"\\" + p.carpeta, zip = dir + L".zip"; CreateDirectoryW(dir.c_str(), 0); if (!bajarPack(p, zip, tmp)) return En ? string("Could not download the cable for ") + I[g] + ". Check your internet." : string("No se pudo descargar el cable de ") + Q[g] + ". Revisa el internet.";
  if (correr(sistema(L"tar.exe"), L"-xf \"" + zip + L"\" -C \"" + dir + L"\"", dir, true, 120000) != 0) return En ? string("Could not unpack the cable for ") + I[g] + "." : string("No se pudo descomprimir el cable de ") + Q[g] + "."; wstring e = buscar(dir, p.exe); if (e.empty() || !deVB(e)) return En ? string("The cable installer for ") + I[g] + " is not valid." : string("El instalador del cable de ") + Q[g] + " no es válido.";
  int r = correr(e, p.args, e.substr(0, e.rfind(L'\\')), false, 300000); Reinicio = true; for (int i = 0; i < 20 && !cuantos(g); i++) Sleep(500); logf("cables de %s despues: %d", Q[g], cuantos(g));
  if (!cuantos(g) && r == -1) return En ? string("The cable for ") + I[g] + " did not finish installing." : string("No terminó de instalarse el cable de ") + Q[g] + "."; return "";   // algunos solo aparecen tras reiniciar
}
static void acceso(int csidl) { wchar_t d[MAX_PATH]; if (FAILED(SHGetFolderPathW(0, csidl, 0, 0, d))) return; Com<IShellLinkW> l; if (FAILED(CoCreateInstance(CLSID_ShellLink, 0, CLSCTX_ALL, __uuidof(IShellLinkW), (void**)&l))) return; l->SetPath(Exe.c_str()); l->SetWorkingDirectory(Prog.c_str()); l->SetDescription(L"Re-Sonar"); Com<IPersistFile> f; if (SUCCEEDED(l->QueryInterface(__uuidof(IPersistFile), (void**)&f))) f->Save((wstring(d) + L"\\Re-Sonar.lnk").c_str(), TRUE); }
static void reg(HKEY r, const wchar_t* k, const wchar_t* n, const wstring& v) { HKEY h; if (RegCreateKeyExW(r, k, 0, 0, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, 0, &h, 0)) return; RegSetValueExW(h, n, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)(v.size() + 1) * 2); RegCloseKey(h); }
static bool crearTarea() {   // deja que Re-Sonar cambie los nombres sin pedir permiso; el .exe esta en una carpeta protegida
  wchar_t u[256], d[256]; DWORD n = 256; GetUserNameW(u, &n); if (!GetEnvironmentVariableW(L"USERDOMAIN", d, 256)) d[0] = 0; wstring q = d[0] ? wstring(d) + L"\\" + u : u; auto esc = [](const wstring& s) { wstring o; for (wchar_t c : s) o += c == L'&' ? L"&amp;" : c == L'<' ? L"&lt;" : c == L'>' ? L"&gt;" : wstring(1, c); return o; };
  wstring x = L"\xFEFF<?xml version=\"1.0\" encoding=\"UTF-16\"?><Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\"><Principals><Principal id=\"A\"><UserId>" + esc(q) + L"</UserId><LogonType>InteractiveToken</LogonType><RunLevel>HighestAvailable</RunLevel></Principal></Principals><Settings><MultipleInstancesPolicy>Queue</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries><AllowStartOnDemand>true</AllowStartOnDemand><Enabled>true</Enabled><ExecutionTimeLimit>PT1M</ExecutionTimeLimit></Settings><Actions Context=\"A\"><Exec><Command>" + esc(Exe) + L"</Command><Arguments>--nombres</Arguments></Exec></Actions></Task>";
  wstring p = Prog + L"\\tarea.xml"; FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; fwrite(x.data(), 2, x.size(), f); fclose(f); bool ok = correr(sistema(L"schtasks.exe"), L"/create /f /tn \"Re-Sonar nombres\" /xml \"" + p + L"\"", Prog, true, 20000) == 0; DeleteFileW(p.c_str()); return ok;
}
static void cerrarApp() { for (const wchar_t* k : {L"ReSonarH", L"BullaH"}) for (int i = 0; i < 60; i++) { HWND h = FindWindowW(k, 0); if (!h) break; if (!(i % 20)) PostMessageW(h, WM_CLOSE, 0, 0); Sleep(100); } Sleep(400); }
// Quita la version que se llamaba Bulla. Sus ajustes ya se copiaron y los originales se quedan en AppData
static void quitarBulla() {
  wchar_t b[MAX_PATH]; SHGetFolderPathW(0, CSIDL_PROGRAM_FILES, 0, 0, b); wstring d = wstring(b) + L"\\Bulla"; if (GetFileAttributesW((d + L"\\Bulla.exe").c_str()) == INVALID_FILE_ATTRIBUTES) return;
  correr(sistema(L"schtasks.exe"), L"/delete /f /tn \"Bulla nombres\"", Prog, true, 20000); HKEY h; for (auto k : {L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce"}) if (!RegOpenKeyExW(HKEY_CURRENT_USER, k, 0, KEY_SET_VALUE, &h)) { RegDeleteValueW(h, L"Bulla"); RegDeleteValueW(h, L"BullaPrimera"); RegCloseKey(h); }
  RegDeleteKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Bulla", KEY_WOW64_64KEY, 0); for (int k : {CSIDL_COMMON_PROGRAMS, CSIDL_COMMON_DESKTOPDIRECTORY}) { wchar_t p[MAX_PATH]; if (SUCCEEDED(SHGetFolderPathW(0, k, 0, 0, p))) DeleteFileW((wstring(p) + L"\\Bulla.lnk").c_str()); }
  for (auto n : {L"\\Bulla.exe", L"\\WebView2Loader.dll", L"\\ruido.dll", L"\\Licencias.txt"}) if (!DeleteFileW((d + n).c_str())) MoveFileExW((d + n).c_str(), 0, MOVEFILE_DELAY_UNTIL_REBOOT); if (!RemoveDirectoryW(d.c_str())) MoveFileExW(d.c_str(), 0, MOVEFILE_DELAY_UNTIL_REBOOT); logf("version anterior (Bulla) quitada");
}
struct Predeterminados { wstring d[2][3];
  Predeterminados() { Com<IMMDeviceEnumerator> en; CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en); if (en) for (int f = 0; f < 2; f++) for (int r = 0; r < 3; r++) { Com<IMMDevice> x; LPWSTR s; if (SUCCEEDED(en->GetDefaultAudioEndpoint((EDataFlow)f, (ERole)r, &x)) && SUCCEEDED(x->GetId(&s))) { d[f][r] = s; CoTaskMemFree(s); if (!f && r == 1 && grupoDe(propiedad(x.p, PKEY_DeviceInterface_FriendlyName)) < 0 && propiedad(x.p, PKEY_DeviceInterface_FriendlyName).find(L"irtual") == wstring::npos) reg(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Salida", s ? d[f][r] : L""); } } }
  void devolver() { static const CLSID CL = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}}; static const IID II = {0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}}; Com<IUnknown> p; if (FAILED(CoCreateInstance(CL, 0, CLSCTX_ALL, II, (void**)&p))) return; typedef HRESULT(STDMETHODCALLTYPE * F)(void*, PCWSTR, ERole); for (int f = 0; f < 2; f++) for (int r = 0; r < 3; r++) if (!d[f][r].empty()) ((F)(*(void***)p.p)[13])(p.p, d[f][r].c_str(), (ERole)r); }
};
static void instalar(bool win, bool esc) {
  CoInitializeEx(0, COINIT_APARTMENTTHREADED); Mal.clear(); auto etapa = [](int n) { avisar({{"t", "etapa"}, {"n", n}}); }; auto falla = [](int n, const string& s) { if (s.empty()) return; Mal.push_back(s); logf("falla: %s", s.c_str()); avisar({{"t", "mal"}, {"n", n}}); };
  etapa(0); cerrarApp(); { wchar_t ad[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, ad); mudar(ad); } if (!sacar(20, Exe)) falla(0, tr("No se pudo copiar Re-Sonar. Ciérralo junto al reloj y reintenta.", "Could not copy Re-Sonar. Close it next to the clock and try again.")); { wstring z = Prog + L"\\ruido.zip"; if (!sacar(21, z) || correr(sistema(L"tar.exe"), L"-xf \"" + z + L"\" -C \"" + Prog + L"\"", Prog, true, 120000) != 0) falla(0, tr("No se pudo copiar el filtro de ruido.", "Could not copy the noise filter.")); DeleteFileW(z.c_str()); }
  Predeterminados antes; wstring tmp = Prog + L"\\cables " + std::to_wstring(GetTickCount64()); CreateDirectoryW(tmp.c_str(), 0); for (int i = 0; i < 3; i++) { etapa(i + 1); falla(i + 1, cable(i, tmp)); }
  etapa(4); antes.devolver(); if (!crearTarea()) logf("sin tarea: Re-Sonar pedira permiso para cambiar nombres"); acceso(CSIDL_COMMON_PROGRAMS); if (esc) acceso(CSIDL_COMMON_DESKTOPDIRECTORY);
  const wchar_t* R = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"; wstring orden = L"\"" + Exe + L"\" --bandeja"; if (win) reg(HKEY_CURRENT_USER, R, L"Re-Sonar", orden); else { HKEY h; if (!RegOpenKeyExW(HKEY_CURRENT_USER, R, 0, KEY_SET_VALUE, &h)) { RegDeleteValueW(h, L"Re-Sonar"); RegCloseKey(h); } }
  if (cuantos(1) && cableRapido()) Reinicio = true;
  if (Reinicio) reg(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce", L"ReSonarPrimera", L"\"" + Exe + L"\"");
  const wchar_t* U = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Re-Sonar"; reg(HKEY_LOCAL_MACHINE, U, L"DisplayName", L"Re-Sonar"); reg(HKEY_LOCAL_MACHINE, U, L"DisplayVersion", L"0.9.10"); reg(HKEY_LOCAL_MACHINE, U, L"DisplayIcon", Exe); reg(HKEY_LOCAL_MACHINE, U, L"Publisher", L"Re-Sonar"); reg(HKEY_LOCAL_MACHINE, U, L"InstallLocation", Prog); reg(HKEY_LOCAL_MACHINE, U, L"UninstallString", L"\"" + Exe + L"\" --desinstalar");
  if (Mal.empty() || GetFileAttributesW(Exe.c_str()) != INVALID_FILE_ATTRIBUTES) quitarBulla();
  Sleep(600); logf("instalador: %d fallas, reinicio %d", (int)Mal.size(), Reinicio); avisar({{"t", "fin"}, {"mal", Mal}, {"reinicio", Reinicio}}); Trabajando = false; CoUninitialize();
}
static void abrirApp() { { HKEY h; DWORD x = 1; if (!SinWeb && !RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Re-Sonar", 0, 0, 0, KEY_SET_VALUE, 0, &h, 0)) { RegSetValueExW(h, L"Recien", 0, REG_DWORD, (BYTE*)&x, 4); RegCloseKey(h); } } ShellExecuteW(0, L"open", L"explorer.exe", (L"\"" + Exe + L"\"").c_str(), 0, SW_SHOWNORMAL); }   // por el explorador: sin permisos de administrador
static void reiniciar() { HANDLE t; if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) { TOKEN_PRIVILEGES p{}; p.PrivilegeCount = 1; p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED; LookupPrivilegeValueW(0, L"SeShutdownPrivilege", &p.Privileges[0].Luid); AdjustTokenPrivileges(t, FALSE, &p, 0, 0, 0); CloseHandle(t); } ExitWindowsEx(EWX_REBOOT, SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_MINOR_INSTALLATION | SHTDN_REASON_FLAG_PLANNED); }
static string Auto;   // la abrio el programa para actualizarse: "es" o "en"
static bool hayRun() { HKEY h; bool r = false; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_QUERY_VALUE, &h)) { r = !RegQueryValueExW(h, L"Re-Sonar", 0, 0, 0, 0); RegCloseKey(h); } return r; }
static bool hayLnk() { wchar_t p[MAX_PATH]; return SUCCEEDED(SHGetFolderPathW(0, CSIDL_COMMON_DESKTOPDIRECTORY, 0, 0, p)) && GetFileAttributesW((wstring(p) + L"\\Re-Sonar.lnk").c_str()) != INVALID_FILE_ATTRIBUTES; }
static void orden(const json& j) {
  string t = j.value("t", ""); if (t == "son") { Son.toca(j.value("k", ""), j.value("v", 1.f), j.value("p", 0.f)); return; } if (t == "listo") { for (int i = 0; i < 40 && !Son.listo; i++) Sleep(25); avisar({{"t", "son"}, {"ok", (bool)Son.listo}}); } if (t == "listo" && !Auto.empty()) avisar({{"t", "auto"}, {"lang", Auto}, {"win", hayRun()}, {"esc", hayLnk()}}); if (t == "instalar" && !Trabajando) { Trabajando = true; En = j.value("lang", "es") == "en"; reg(HKEY_CURRENT_USER, L"Software\\Re-Sonar", L"Idioma", En ? L"en" : L"es"); std::thread(instalar, j.value("win", true), j.value("esc", true)).detach(); }
  if (t == "cerrar" || t == "abrir" || t == "reiniciar") { if (t == "abrir") abrirApp(); if (t == "reiniciar") reiniciar(); DestroyWindow(Win); }
}
static void sinWeb() {   // sin WebView2: lo mismo con ventanas simples
  if (SinWeb) return; SinWeb = true; if (MessageBoxW(Win, L"Se instalarán Re-Sonar y sus cables de audio.\nPuede tardar unos minutos.\n\n¿Continuar?", L"Re-Sonar", MB_YESNO | MB_ICONQUESTION) != IDYES) { DestroyWindow(Win); return; } Trabajando = true; std::thread(instalar, true, true).detach();
}
static void web() {
  SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS", L"--disable-features=TSFImeSupport,StylusHandwritingWin");   // sin el servicio de escritura de Windows (ctfmon.exe), que en algunas PC falla y saca una ventana de error; se sigue escribiendo igual
  wstring p = Prog + L"\\WebView2Loader.dll"; sacar(11, p); typedef HRESULT(__stdcall * Fn)(LPCWSTR, LPCWSTR, IUnknown*, IUnknown*); HMODULE m = LoadLibraryExW(p.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH); Fn fn = m ? (Fn)(void*)GetProcAddress(m, "CreateCoreWebView2EnvironmentWithOptions") : nullptr;
  auto* cb = new WvCall<HRESULT, WvEnv*>([](HRESULT h, WvEnv* e) { if (FAILED(h) || !e) { sinWeb(); return; }
    auto* c2 = new WvCall<HRESULT, WvController*>([](HRESULT h, WvController* c) { if (FAILED(h) || !c) { sinWeb(); return; } Ctl = c; c->AddRef(); c->getCore(&Web); WvSettings* s; if (SUCCEEDED(Web->getSettings(&s))) { s->putDevTools(FALSE); s->putMenus(FALSE); s->putStatus(FALSE); s->putZoom(FALSE); s->Release(); }
      auto* mm = new WvCall<WvCore*, WvMsgArgs*>([](WvCore*, WvMsgArgs* a) { LPWSTR w; if (FAILED(a->getJson(&w))) return; string x = u8(w); CoTaskMemFree(w); json j = json::parse(x, nullptr, false); if (j.is_object()) orden(j); }); INT64 tk; Web->addMessage(mm, &tk); mm->Release();
      RECT r; GetClientRect(Win, &r); c->putBounds(r); c->putVisible(TRUE); HRSRC q = FindResourceW(HI, MAKEINTRESOURCEW(10), RT_RCDATA); Web->NavigateToString(u16(string((char*)LockResource(LoadResource(HI, q)), SizeofResource(HI, q))).c_str()); });
    e->CreateController(Win, c2); c2->Release(); });
  HRESULT h = fn ? fn(nullptr, (Dir + L"\\web-instalador").c_str(), nullptr, cb) : E_FAIL; cb->Release(); if (FAILED(h)) { logf("instalador sin WebView2: %08lx", h); sinWeb(); }
}
static LRESULT CALLBACK Proc(HWND w, UINT m, WPARAM a, LPARAM l) {
  switch (m) {
    case WM_WEB: { wstring* s = (wstring*)l; if (Web) Web->PostJson(s->c_str()); else if (SinWeb) { json j = json::parse(u8(*s), nullptr, false); if (j.value("t", "") == "fin") { wstring t = j["mal"].empty() ? L"Re-Sonar está listo." : L"Faltó una parte:"; for (auto& x : j["mal"]) t += L"\n- " + u16(x.get<string>()); if (Reinicio) t += L"\n\nReinicia la PC para activar los cables."; MessageBoxW(w, t.c_str(), L"Re-Sonar", MB_ICONINFORMATION); if (!Reinicio && j["mal"].empty()) abrirApp(); DestroyWindow(w); } } delete s; return 0; }
    case WM_ERASEBKGND: { RECT r; GetClientRect(w, &r); HBRUSH b = CreateSolidBrush(RGB(0, 0, 0)); FillRect((HDC)a, &r, b); DeleteObject(b); return 1; }
    case WM_SIZE: if (Ctl) { RECT r; GetClientRect(w, &r); Ctl->putBounds(r); } return 0;
    case WM_CLOSE: if (!Trabajando) DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  } return DefWindowProcW(w, m, a, l);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR cmd, int) {
  if (wcsstr(cmd, L"--actualiza")) Auto = wcsstr(cmd, L"--actualiza en") ? "en" : "es";
  HI = h; CreateMutexW(0, TRUE, L"Local\\ReSonarInstalador"); if (GetLastError() == ERROR_ALREADY_EXISTS) return 0; SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); OleInitialize(0); wchar_t b[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, b); Dir = wstring(b) + L"\\Re-Sonar"; CreateDirectoryW(Dir.c_str(), 0); logf("---- instalador 0.9.10");
  SHGetFolderPathW(0, CSIDL_PROGRAM_FILES, 0, 0, b); Prog = wstring(b) + L"\\Re-Sonar"; Exe = Prog + L"\\Re-Sonar.exe"; if (!CreateDirectoryW(Prog.c_str(), 0) && GetLastError() != ERROR_ALREADY_EXISTS) { MessageBoxW(0, L"No se pudo crear la carpeta de Re-Sonar.", L"Re-Sonar", MB_ICONERROR); return 1; }
  WNDCLASSW c{}; c.hInstance = h; c.lpfnWndProc = Proc; c.lpszClassName = L"ReSonarI"; c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursor(0, IDC_ARROW); RegisterClassW(&c); UINT d = GetDpiForSystem(); DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; RECT r{0, 0, MulDiv(900, d, 96), MulDiv(580, d, 96)}; AdjustWindowRectExForDpi(&r, st, FALSE, 0, d); int W = r.right - r.left, H = r.bottom - r.top;
  Win = CreateWindowExW(0, L"ReSonarI", L"Re-Sonar", st, (GetSystemMetrics(SM_CXSCREEN) - W) / 2, (GetSystemMetrics(SM_CYSCREEN) - H) / 2, W, H, 0, 0, h, 0); BOOL k = TRUE; DwmSetWindowAttribute(Win, 20, &k, 4); COLORREF co = RGB(0, 0, 0); DwmSetWindowAttribute(Win, 35, &co, 4); ShowWindow(Win, SW_SHOW); Son.empezar(h); web();
  MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } ShowWindow(Win, SW_HIDE); Son.parar(); return 0;
}
