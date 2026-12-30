// Version nueva: se busca en las publicaciones de GitHub del proyecto y se instala solo si el archivo es identico al publicado
#pragma once
#include "motor.h"
#include <winhttp.h>
#include <bcrypt.h>
#include <functional>
#define REPO L"https://api.github.com/repos/kconken16/Re-Sonar/releases?per_page=10"
#define BAJA "https://github.com/kconken16/Re-Sonar/releases/download/"
struct Nueva {
  enum { NADA, BUSCA, HAY, BAJANDO, LISTA, ERR, ALDIA, SINPUB }; std::atomic<int> est{NADA}, p{0}, cam{0}; std::mutex m; string mia, ver, url, sha, notas; wstring exe; std::atomic<bool> fin{false}; std::thread h;
  ~Nueva() { parar(); } void parar() { fin = true; if (h.joinable()) h.join(); }
  void pon(int e) { est = e; cam++; }
  static std::vector<int> partes(const string& s) { std::vector<int> r; int n = -1; for (char c : s) { if (isdigit((unsigned char)c)) n = (n < 0 ? 0 : n) * 10 + (c - '0'); else if (n >= 0) { r.push_back(n); n = -1; if (c != '.') break; } } if (n >= 0) r.push_back(n); while (r.size() < 4) r.push_back(0); return r; }
  static bool mayor(const string& a, const string& b) { return partes(a) > partes(b); }
  struct Asa { HINTERNET h; Asa(HINTERNET x) : h(x) {} ~Asa() { if (h) WinHttpCloseHandle(h); } operator HINTERNET() const { return h; } };
  int pide(const wstring& u, const std::function<bool(const BYTE*, DWORD, ULONGLONG)>& f) {
    URL_COMPONENTS c{}; c.dwStructSize = sizeof c; wchar_t host[256]; c.lpszHostName = host; c.dwHostNameLength = 256; c.dwUrlPathLength = c.dwExtraInfoLength = (DWORD)-1; if (!WinHttpCrackUrl(u.c_str(), 0, 0, &c) || c.nScheme != INTERNET_SCHEME_HTTPS) return 0; wstring camino = wstring(c.lpszUrlPath, c.dwUrlPathLength + c.dwExtraInfoLength);
    Asa s(WinHttpOpen(L"Re-Sonar", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0)); if (!s) return 0; WinHttpSetTimeouts(s, 8000, 8000, 12000, 20000); Asa k(WinHttpConnect(s, host, c.nPort, 0)); if (!k) return 0; Asa r(WinHttpOpenRequest(k, L"GET", camino.c_str(), 0, 0, 0, WINHTTP_FLAG_SECURE)); if (!r) return 0;
    DWORD red = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP; WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &red, sizeof red);
    if (!WinHttpSendRequest(r, L"Accept: application/vnd.github+json, application/octet-stream\r\n", (DWORD)-1, 0, 0, 0, 0) || !WinHttpReceiveResponse(r, 0)) return 0; DWORD cod = 0, n = sizeof cod; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &cod, &n, 0); if (cod != 200) return (int)cod;
    ULONGLONG tot = 0; wchar_t t[32]; n = sizeof t; if (WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH, 0, t, &n, 0)) tot = _wcstoui64(t, 0, 10); std::vector<BYTE> b(65536); ULONGLONG van = 0; for (;;) { if (fin) return 0; DWORD q = 0; if (!WinHttpReadData(r, b.data(), (DWORD)b.size(), &q)) return 0; if (!q) break; van += q; if (!f(b.data(), q, tot)) return 0; } return tot && van != tot ? 0 : 200; }
  static bool elige(const json& a, const string& mia, string& v, string& u, string& s, string& nt) {   // la mas alta que tenga instalador y huella
    bool hay = false; if (!a.is_array()) return false; for (auto& r : a) { if (!r.is_object() || r.value("draft", false)) continue; string g = r.value("tag_name", ""); if (!mayor(g, hay ? v : mia)) continue; const json as = r.value("assets", json::array()); if (!as.is_array()) continue;
      for (auto& x : as) { if (!x.is_object()) continue; string n = x.value("name", ""), l = x.value("browser_download_url", ""), d = x.contains("digest") && x["digest"].is_string() ? x["digest"].get<string>() : ""; if (n.size() < 5 || n.substr(n.size() - 4) != ".exe" || n.find("nstal") == string::npos || l.rfind(BAJA, 0) != 0 || d.rfind("sha256:", 0) != 0 || d.size() != 71) continue; v = g; if (!v.empty() && v[0] == 'v') v = v.substr(1); u = l; s = d.substr(7); nt = r.contains("body") && r["body"].is_string() ? r["body"].get<string>().substr(0, 3000) : ""; hay = true; break; } } return hay; }
  void buscar() { if (est == BUSCA || est == BAJANDO) return; if (h.joinable()) h.join(); fin = false; pon(BUSCA); h = std::thread([this] { string t; int c = pide(REPO, [&](const BYTE* b, DWORD n, ULONGLONG) { t.append((const char*)b, n); return t.size() < 4000000; }); if (c == 404) return pon(SINPUB); if (c != 200) { logf("version: GitHub no contesta (%d)", c); return pon(ERR); }
      json a = json::parse(t, nullptr, false); if (a.is_array() && a.empty()) return pon(SINPUB); string v, u, s, nt; if (!elige(a, mia, v, u, s, nt)) return pon(ALDIA); { std::lock_guard<std::mutex> k(m); ver = v; url = u; sha = s; notas = nt; } logf("version: hay %s", v.c_str()); pon(HAY); }); }
  void bajar() { if (est != HAY && est != ERR) return; if (url.empty()) return buscar(); if (h.joinable()) h.join(); fin = false; p = 0; pon(BAJANDO); h = std::thread([this] {
      wchar_t d[MAX_PATH]; GetTempPathW(MAX_PATH, d); wstring f = wstring(d) + L"Instalar Re-Sonar " + u16(std::to_string(partes(ver)[0]) + "." + std::to_string(partes(ver)[1]) + "." + std::to_string(partes(ver)[2])) + L".exe"; FILE* o = _wfopen(f.c_str(), L"wb"); BCRYPT_ALG_HANDLE al = 0; BCRYPT_HASH_HANDLE ha = 0; bool ok = o && !BCryptOpenAlgorithmProvider(&al, BCRYPT_SHA256_ALGORITHM, 0, 0) && !BCryptCreateHash(al, &ha, 0, 0, 0, 0, 0); ULONGLONG van = 0; int c = 0;
      if (ok) c = pide(u16(url), [&](const BYTE* b, DWORD n, ULONGLONG tot) { van += n; int q = tot ? (int)(van * 100 / tot) : 0; if (q != p) { p = q; cam++; } return van < 300000000 && fwrite(b, 1, n, o) == n && !BCryptHashData(ha, (PUCHAR)b, n, 0); }); if (o) ok = !fclose(o) && ok; string s; if (ok && c == 200) { BYTE q[32]; if (!BCryptFinishHash(ha, q, 32, 0)) { char z[4]; for (BYTE x : q) { sprintf(z, "%02x", x); s += z; } } } if (ha) BCryptDestroyHash(ha); if (al) BCryptCloseAlgorithmProvider(al, 0);
      if (s.empty() || s != sha) { DeleteFileW(f.c_str()); logf("version: %s", s.empty() ? "no se pudo bajar" : "el archivo no coincide con el publicado, se borra"); return pon(ERR); } exe = f; logf("version: %s bajada y comprobada", ver.c_str()); pon(LISTA); }); }
  json estado() { std::lock_guard<std::mutex> k(m); return {{"t", "act"}, {"e", (int)est}, {"p", (int)p}, {"v", ver}, {"n", notas}, {"mia", mia}}; }
};
