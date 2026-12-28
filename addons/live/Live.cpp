// Realistic Radio Live jobs (add-on) - Copyright (c) 2026 ScufyKing
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
//
// Puts an own job / bus line into the offers of the running game, the same way the game renews an offer itself. Everything
// happens in the game's main thread (telemetry frame). Bound to one build of the game: every address is checked first; with
// another build this DLL does nothing and Jobs+ / Bus+ use the quick save.
#include "LiveApi.h"
#include <psapi.h>
#include <atomic>
#include <condition_variable>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <mutex>
#include <string>
#include <vector>
#include "scssdk_telemetry.h"
#include "eurotrucks2/scssdk_eut2.h"
#include "eurotrucks2/scssdk_telemetry_eut2.h"

#define LIVE_VERSION "1.0.1"
namespace {
// ---- ETS2 1.62.4.2 (steam, x64)
constexpr uint32_t STAMP = 0x6B1FC7B1;
constexpr uintptr_t ECONOMY = 0x30acaa0, NAME_VT = 0x2223458;
struct Fn { uintptr_t rva; unsigned char sig[32]; };
const Fn F_STR_ASSIGN{0xf7dd0, {0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x3b,0xca,0x75,0x08,0xb0,0x01,0x48,0x83,0xc4,0x20,0x5b,0xc3,0x48,0x8b,0x41,0x08,0x48,0x8d,0x0d,0x3d,0x08,0xd3}};
const Fn F_UINTS{0x57d4e0, {0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xfa,0x48,0x8b,0xd9,0x48,0x3b,0xd1,0x74,0x55,0x48,0xc7,0x41,0x10,0x00,0x00,0x00,0x00,0x48,0x8b,0x41}};
const Fn F_STOPS{0x7c17f0, {0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xfa,0x48,0x8b,0xd9,0x48,0x3b,0xd1,0x74,0x55,0x48,0xc7,0x41,0x10,0x00,0x00,0x00,0x00,0x48,0x8b,0x41}};
const Fn F_EV_ADD{0x80a580, {0x4d,0x85,0xc9,0x0f,0x84,0x10,0x01,0x00,0x00,0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x41,0x56,0x48,0x83,0xec,0x20,0x8b,0x05}};
const Fn F_EV_REMOVE{0x80a760, {0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56,0x48,0x83,0xec,0x20,0x48,0x8b,0x41,0x48,0x48,0x8d,0x79,0x48,0x41,0x8b,0xf0}};
const Fn F_FREE{0xff360, {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x1d,0xea,0x5e,0x61,0x03,0x48,0x8b,0xf1,0x48,0x8d,0x0d,0x70,0xf0,0xfa,0x02}};
const Fn F_NAME{0x12de60, {0x40,0x53,0x48,0x83,0xec,0x70,0x48,0x8b,0xd9,0x85,0xd2,0x75,0x0d,0x49,0x8b,0xd0,0x48,0x83,0xc4,0x70,0x5b,0xe9,0x86,0xf1,0xff,0xff,0x48,0x89,0xac,0x24,0x80,0x00}};
const Fn F_YARD{0x6e85a0, {0x48,0x83,0xec,0x48,0x48,0x81,0xc1,0xd0,0x00,0x00,0x00,0x48,0x3b,0x51,0x10,0x73,0x11,0x48,0x8b,0x41,0x08,0x48,0x8d,0x0c,0xd0,0x48,0x83,0xc4,0x48,0xe9,0x8e,0x32}};
const Fn F_PLACE{0x6e8600, {0x4c,0x8b,0xdc,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xa0,0x00,0x00,0x00,0x48,0x8b,0x41,0x58,0x4d,0x8b,0xf0,0x4c,0x8b,0xfa,0x48,0x8b,0xe9,0x48,0x85,0xc0,0x0f}};

struct Str { void* vt; const char* p; uint32_t len, cap; uint64_t x; };
struct NameStr { void* vt; char* p; uint32_t len, cap; char buf[0x48]; };
struct Arr { void* vt; void* data; uint64_t count, cap; void* alloc; };         // the game's array
struct StopName { uint64_t a, b; };

uintptr_t g_base = 0; std::atomic<bool> g_ready{false}; const char* g_why = "not checked"; scs_log_t g_log = nullptr; HMODULE g_self = nullptr;
template <class T> T& At(void* p, size_t off) { return *(T*)((char*)p + off); }
template <class T> T Call(const Fn& f) { return (T)(g_base + f.rva); }
void Log(const char* fmt, ...) {
    char b[700]; va_list a; va_start(a, fmt); int n = snprintf(b, sizeof b, "[realistic-radio-live] "); vsnprintf(b + n, sizeof b - n, fmt, a); va_end(a);
    static std::mutex m; std::lock_guard<std::mutex> l(m);
    static auto rrlog = (void (*)(const char*))nullptr;
    if (!rrlog) if (HMODULE rr = GetModuleHandleW(L"realistic-radio.dll")) rrlog = (void (*)(const char*))GetProcAddress(rr, "rr_log");
    if (rrlog) rrlog((std::string("Live: ") + (b + n)).c_str());
}
// The function is the known one. Another plugin (e.g. Fleet & Road Realism) may have put a jump to its own code at the start:
// then the game itself goes through that code, too, so calling it is the same as the game does - if the rest is unchanged.
bool Same(const Fn& f) {
    const unsigned char* c = (const unsigned char*)(g_base + f.rva);
    if (memcmp(c, f.sig, sizeof f.sig) == 0) return true;
    uintptr_t to = 0;
    if (c[0] == 0xE9) to = (uintptr_t)c + 5 + *(const int32_t*)(c + 1);
    else if (c[0] == 0xFF && c[1] == 0x25) to = *(const uintptr_t*)(c + 6 + *(const int32_t*)(c + 2));
    else if (c[0] == 0x48 && c[1] == 0xB8 && c[10] == 0xFF && c[11] == 0xE0) to = *(const uintptr_t*)(c + 2);
    MEMORY_BASIC_INFORMATION mi{};
    const bool code = to && VirtualQuery((void*)to, &mi, sizeof mi) && mi.State == MEM_COMMIT && (mi.Protect & 0xF0);
    const bool ok = code && memcmp(c + 20, f.sig + 20, sizeof f.sig - 20) == 0;
    char b[400], hex[80] = "", mod[MAX_PATH] = "own memory"; for (int i = 0; i < 20; ++i) sprintf(hex + i * 3, "%02x ", c[i]);
    HMODULE m = nullptr; if (code && GetModuleHandleExA(6, (LPCSTR)to, &m) && m) GetModuleFileNameA(m, mod, MAX_PATH);
    const char* n = strrchr(mod, '\\'); snprintf(b, sizeof b, "[realistic-radio-live] function %llx is changed by another plugin (%s): %s- %s", (unsigned long long)f.rva, code ? (n ? n + 1 : mod) : "?", hex, ok ? "ok, going through it" : "unknown change");
    if (g_log) g_log(SCS_LOG_TYPE_message, b);
    return ok;
}
bool Multiplayer() {
    HMODULE m[1024]; DWORD n = 0; if (!K32EnumProcessModules(GetCurrentProcess(), m, sizeof m, &n)) return false;
    for (DWORD i = 0; i < n / sizeof(HMODULE) && i < 1024; ++i) {
        wchar_t s[MAX_PATH] = L""; K32GetModuleBaseNameW(GetCurrentProcess(), m[i], s, MAX_PATH); for (wchar_t* c = s; *c; ++c) *c = (wchar_t)towlower(*c);
        if (wcsstr(s, L"truckersmp") || wcsstr(s, L"haulmp") || wcsstr(s, L"core_ets2mp")) return true;
    }
    return false;
}
void Check() {
    g_base = (uintptr_t)GetModuleHandleW(nullptr); g_why = "not checked";
    auto* nt = (IMAGE_NT_HEADERS*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != STAMP) { g_why = "other game version"; return; }
    for (const Fn* f : {&F_STR_ASSIGN, &F_UINTS, &F_STOPS, &F_EV_ADD, &F_EV_REMOVE, &F_FREE, &F_NAME, &F_YARD, &F_PLACE}) if (!Same(*f)) g_why = "game code differs";
    if (!strcmp(g_why, "game code differs")) return;
    g_ready = true; g_why = "ok";
}

// ---- helpers on the game's objects
std::string UnitName(void* unit) {
    NameStr s{(void*)(g_base + NAME_VT), nullptr, 0, 0x41, {}}; s.p = s.buf;
    Call<void(__fastcall*)(NameStr*, uint32_t, void*)>(F_NAME)(&s, At<uint32_t>(unit, 0xc), unit);
    return s.p ? std::string(s.p) : std::string();
}
void Ref(void* u) { if (u) InterlockedExchangeAdd((volatile LONG*)((char*)u + 8), 1); }
void Unref(void* u) { if (u && ((InterlockedExchangeAdd((volatile LONG*)((char*)u + 8), -1) - 1) & 0x1ffffff) == 0) Call<void(__fastcall*)(void*)>(F_FREE)(u); }
void SetRef(void* obj, size_t off, void* value) { void*& p = At<void*>(obj, off); if (p == value) return; Ref(value); void* old = p; p = value; Unref(old); }
void SetStr(void* obj, size_t off, const char* s) { Str v{nullptr, s, (uint32_t)strlen(s), (uint32_t)strlen(s) + 1, 0}; Call<bool(__fastcall*)(void*, const Str*)>(F_STR_ASSIGN)((char*)obj + off, &v); }
const char* GetStr(void* obj, size_t off) { const char* p = At<Str>(obj, off).p; return p ? p : ""; }
template <class T> void SetArr(void* obj, size_t off, const T* v, uint64_t n, const Fn& f) {   // copy with the array's own allocator
    Arr& dst = At<Arr>(obj, off); Arr src{dst.vt, (void*)v, n, n, dst.alloc}; Call<void*(__fastcall*)(Arr*, const Arr*)>(f)(&dst, &src);
}
uint64_t Token(const char* s, const char* end) {
    uint64_t v = 0, k = 1; for (; s < end; ++s, k *= 38) { char c = *s; unsigned d = c >= '0' && c <= '9' ? c - '0' + 1 : c >= 'a' && c <= 'z' ? c - 'a' + 11 : c == '_' ? 37 : 0; if (!d) return 0; v += d * k; } return v;
}
StopName Stop(const std::string& s) { size_t d = s.find('.'); if (d == std::string::npos) return {0, 0}; const char* c = s.c_str(); return {Token(c, c + d), Token(c + d + 1, c + s.size())}; }
void Expiry(void* eco, void* unit, uint32_t index, uint32_t time) {             // the event that renews this offer
    void* queue = At<void*>(eco, 0x168); if (!queue) return;
    Call<void(__fastcall*)(void*, void*, uint32_t)>(F_EV_REMOVE)(queue, unit, index);
    Call<void(__fastcall*)(void*, void*, uint32_t, void*, uint32_t)>(F_EV_ADD)(queue, eco, time, unit, index);
}
struct Units { void** p; uint64_t n; void** begin() { return p; } void** end() { return p + n; } };
Units List(void* obj, size_t off) { Arr& a = At<Arr>(obj, off); if (!a.data || a.count > 100000) return {nullptr, 0}; return {(void**)a.data, a.count}; }

// the company is loaded around the player and shows a trailer for every offer: exchange that one, as the game does.
// Closer than 20 m the game puts none there; then it is tried again (Waiting) until the player is a bit away.
struct { bool on = false; std::string company; uint32_t index = 0; DWORD next = 0, until = 0; } g_wait;
bool YardLoaded(void* company, uint32_t index) { void* yard = At<void*>(company, 0x10); return yard && (At<uint8_t>(yard, 0xc4) & 2) && index < At<uint64_t>(yard, 0xe0); }
bool PlaceTrailer(void* eco, void* company, uint32_t index) {
    void* yard = At<void*>(company, 0x10);
    Call<void(__fastcall*)(void*, uint64_t)>(F_YARD)(yard, index);
    Call<void(__fastcall*)(void*, void*, uint64_t)>(F_PLACE)(yard, eco, index);
    return At<void**>(yard, 0xd8)[index] != nullptr;
}
void Waiting(void* eco) {
    g_wait.next = GetTickCount() + 2000;
    if ((int)(GetTickCount() - g_wait.until) > 0) { g_wait.on = false; return; }
    for (void* c : List(eco, 0x20)) if (c && UnitName(c) == g_wait.company) {
        if (!YardLoaded(c, g_wait.index) || At<void**>(At<void*>(c, 0x10), 0xd8)[g_wait.index] || PlaceTrailer(eco, c, g_wait.index)) { g_wait.on = false; Log("trailer at %s is there", g_wait.company.c_str()); }
        return;
    }
    g_wait.on = false;
}

// ---- the two requests
struct Request { const RRLiveJob* job = nullptr; const RRLiveLine* line = nullptr; int result = -1; const char* err = ""; std::string info; } * g_req = nullptr;
std::mutex g_mx; std::condition_variable g_cv; bool g_done = false;

void DoJob(void* eco, Request& r) {
    const RRLiveJob& j = *r.job; const std::string want = std::string("company.volatile.") + j.company, dest = std::string("company.volatile.") + j.target;
    void *src = nullptr; bool haveDest = false;
    for (void* c : List(eco, 0x20)) if (c) { std::string n = UnitName(c); if (n == want) src = c; if (n == dest) haveDest = true; if (src && haveDest) break; }
    if (!src) { r.err = "no_company"; return; }
    if (!haveDest) { r.err = "no_target"; return; }
    // replace an offer of the same cargo if there is one, else the first; cargo and trailer come from any offer of that cargo
    void *victim = nullptr, *from = nullptr; uint32_t index = 0; Units offers = List(src, 0x78);
    const uint32_t reserved = At<uint32_t>(src, 0xfc);                          // belongs to a job that is being driven
    for (uint64_t i = 0; i < offers.n; ++i) if (offers.p[i] && i != reserved) {
        void* cargo = At<void*>(offers.p[i], 0x58);
        if (cargo && *GetStr(offers.p[i], 0x10) && UnitName(cargo) == j.cargo) { victim = from = offers.p[i]; index = (uint32_t)i; break; }
        if (!victim) { victim = offers.p[i]; index = (uint32_t)i; }
    }
    if (!victim) { r.err = "no_offers"; return; }
    if (!from) {
        void* hit = nullptr;                                                    // compare the cargo object once its name matched
        for (void* c : List(eco, 0x20)) { if (c) for (void* o : List(c, 0x78)) if (o) { void* cargo = At<void*>(o, 0x58); if (!cargo || !At<void*>(o, 0x90) || !*GetStr(o, 0x10)) continue; if (UnitName(cargo) == j.cargo) { hit = o; break; } } if (hit) break; }
        from = hit;
    }
    if (!from) { r.err = "no_cargo"; return; }
    const uint32_t until = At<uint32_t>(eco, 0x19c) + j.validMinutes;
    if (victim != from) {
        SetRef(victim, 0x58, At<void*>(from, 0x58)); SetRef(victim, 0x88, At<void*>(from, 0x88)); SetRef(victim, 0x90, At<void*>(from, 0x90));
        std::string truck = GetStr(from, 0x68); SetStr(victim, 0x68, truck.c_str());
        At<uint32_t>(victim, 0x60) = At<uint32_t>(from, 0x60); At<uint32_t>(victim, 0xcc) = At<uint32_t>(from, 0xcc); At<float>(victim, 0xd0) = At<float>(from, 0xd0);
    }
    SetStr(victim, 0x10, j.target);
    At<uint32_t>(victim, 0x48) = until; At<uint32_t>(victim, 0x4c) = 0;
    At<uint16_t>(victim, 0x50) = (uint16_t)std::min(j.km, 65000u); At<uint16_t>(victim, 0x52) = (uint16_t)std::min(j.ferryTime, 65000u); At<uint16_t>(victim, 0x54) = (uint16_t)std::min(j.ferryPrice, 65000u);
    std::string yard;
    if (victim != from && YardLoaded(src, index)) {
        const bool there = PlaceTrailer(eco, src, index);
        yard = there ? ", trailer exchanged" : ", trailer follows";
        if (!there) { g_wait.on = true; g_wait.company = want; g_wait.index = index; g_wait.next = GetTickCount() + 2000; g_wait.until = GetTickCount() + 20 * 60000; }
    }
    Expiry(eco, src, index, until);
    r.result = 1; r.info = want + " offer " + std::to_string(index) + " of " + std::to_string(offers.n) + ": " + j.cargo + " -> " + j.target + ", " + std::to_string(j.km) + " km, until " + std::to_string(until) + yard;
}
void DoLine(void* eco, Request& r) {
    const RRLiveLine& l = *r.line; const std::string want = std::string("bus_stop.") + l.source; const uint32_t type = l.tourist ? 1 : 0;
    std::vector<StopName> to; std::vector<bool> found(l.count, false);
    for (unsigned i = 0; i < l.count; ++i) { to.push_back(Stop(l.targets[i])); if (!to.back().a || !to.back().b) { r.err = "no_target"; return; } }
    void* src = nullptr; std::string bus; Units stops = List(eco, 0x1d60);
    for (void* s : stops) if (s) { std::string n = UnitName(s); if (n == want) src = s; for (unsigned i = 0; i < l.count; ++i) if (!found[i] && n == std::string("bus_stop.") + l.targets[i]) found[i] = true; }
    if (!src) { r.err = "no_stop"; return; }
    for (bool f : found) if (!f) { r.err = "no_target"; return; }
    Units offers = List(src, 0x68); void* victim = nullptr; uint32_t index = 0;
    for (uint64_t i = offers.n; i-- > 0;) if (offers.p[i] && At<uint32_t>(offers.p[i], 0x10) == type) { victim = offers.p[i]; index = (uint32_t)i; break; }
    if (!victim) for (uint64_t i = 0; i < offers.n; ++i) if (offers.p[i]) { victim = offers.p[i]; index = (uint32_t)i; break; }
    if (!victim) { r.err = "no_lines"; return; }
    if (At<uint32_t>(victim, 0x10) == type) bus = GetStr(victim, 0xf0);
    for (void* s : stops) { if (!bus.empty()) break; if (s) for (void* o : List(s, 0x68)) if (o && At<uint32_t>(o, 0x10) == type && *GetStr(o, 0xf0)) { bus = GetStr(o, 0xf0); break; } }
    const uint32_t until = At<uint32_t>(eco, 0x19c) + l.validMinutes; bool ferry = false; for (unsigned i = 0; i < l.count; ++i) ferry |= l.ferry[i] != 0;
    At<uint32_t>(victim, 0x10) = type; SetRef(victim, 0x18, src);
    SetArr(victim, 0x20, to.data(), l.count, F_STOPS);
    SetArr(victim, 0x48, l.km, l.count, F_UINTS); SetArr(victim, 0x70, l.time, l.count, F_UINTS); SetArr(victim, 0x98, l.ferry, l.count, F_UINTS); SetArr(victim, 0xc0, l.base, l.count, F_UINTS);
    if (!ferry) At<uint32_t>(victim, 0xe8) = 0;
    At<uint32_t>(victim, 0xec) = l.departure % 1440; SetStr(victim, 0xf0, bus.c_str()); At<uint32_t>(victim, 0x110) = until;
    At<uint32_t>(victim, 0x114) = At<uint32_t>(victim, 0x118) = At<uint32_t>(victim, 0x11c) = 0;
    Expiry(eco, src, index, until);
    r.result = 1; r.info = want + " line " + std::to_string(index) + " of " + std::to_string(offers.n) + ", " + std::to_string(l.count) + " stops, bus " + bus + ", until " + std::to_string(until);
}
void Do(Request& r) {
    void* eco = *(void**)(g_base + ECONOMY);
    if (!eco || !List(eco, 0x20).n) { r.err = "no_game"; return; }
    r.result = 0;
    if (r.job) DoJob(eco, r); else DoLine(eco, r);
}
DWORD Guarded(Request* r) {                                                     // r = nullptr: only the waiting trailer
    DWORD code = 0;
    __try { if (r) Do(*r); else if (void* eco = *(void**)(g_base + ECONOMY)) Waiting(eco); } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    return code;
}
SCSAPI_VOID OnFrame(const scs_event_t, const void* const, const scs_context_t) {
    if (!g_ready) return;
    if (g_wait.on && (int)(GetTickCount() - g_wait.next) >= 0) if (DWORD e = Guarded(nullptr)) { g_ready = false; Log("switched off after exception %08lx", e); return; }
    std::unique_lock<std::mutex> l(g_mx, std::try_to_lock);
    if (!l || !g_req || g_done) return;
    if (DWORD e = Guarded(g_req)) { g_ready = false; g_req->result = -1; g_req->err = "exception"; Log("switched off after exception %08lx", e); }
    else Log("%s: %s %s", g_req->job ? "job" : "line", g_req->result == 1 ? "done" : "not possible", g_req->result == 1 ? g_req->info.c_str() : g_req->err);
    g_done = true; g_cv.notify_all();
}
int Ask(Request& r, char* err, int n) {
    if (err && n > 0) *err = 0;
    if (!g_ready || Multiplayer()) return -1;
    static std::mutex one; std::lock_guard<std::mutex> o(one);
    std::unique_lock<std::mutex> l(g_mx); g_req = &r; g_done = false;
    bool ok = g_cv.wait_for(l, std::chrono::seconds(4), [] { return g_done; });
    g_req = nullptr;
    if (!ok) { Log("the game did not answer (menu / loading?)"); return -1; }
    if (err && n > 0) { strncpy(err, r.err, n - 1); err[n - 1] = 0; }
    return r.result;
}
}

extern "C" {
__declspec(dllexport) int rr_live_ready() { return g_ready && !Multiplayer() ? 1 : 0; }
__declspec(dllexport) int rr_live_job(const RRLiveJob* j, char* err, int n) { if (!j || j->size < sizeof *j || !j->company || !j->cargo || !j->target) return -1; Request r; r.job = j; return Ask(r, err, n); }
__declspec(dllexport) int rr_live_line(const RRLiveLine* l, char* err, int n) { if (!l || l->size < sizeof *l || !l->source || !l->count || l->count > 16) return -1; Request r; r.line = l; return Ask(r, err, n); }
}

SCSAPI_RESULT scs_telemetry_init(const scs_u32_t version, const scs_telemetry_init_params_t* const params) {
    if (version != SCS_TELEMETRY_VERSION_1_00 && version != SCS_TELEMETRY_VERSION_1_01) return SCS_RESULT_unsupported;
    const auto* p = static_cast<const scs_telemetry_init_params_v101_t*>(params);
    g_log = p->common.log; g_ready = false;
    if (p->common.game_id && strcmp(p->common.game_id, SCS_GAME_ID_EUT2) == 0) Check(); else g_why = "only for ETS2";
    if (g_ready && p->register_for_event(SCS_TELEMETRY_EVENT_frame_start, OnFrame, nullptr) != SCS_RESULT_ok) { g_ready = false; g_why = "no frame event"; }
    char b[160]; snprintf(b, sizeof b, "[realistic-radio-live] Live jobs " LIVE_VERSION ": %s", g_ready ? "ready" : g_why); g_log(SCS_LOG_TYPE_message, b);
    return SCS_RESULT_ok;
}
SCSAPI_VOID scs_telemetry_shutdown(void) { g_ready = false; }
BOOL APIENTRY DllMain(HMODULE m, DWORD, LPVOID) { g_self = m; return TRUE; }
