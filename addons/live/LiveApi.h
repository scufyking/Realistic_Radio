// Realistic Radio Live jobs (add-on) - Copyright (c) 2026 ScufyKing
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
#pragma once
// What Jobs+ and Bus+ ask realistic-radio-live.dll for: putting an own job / bus line into the running game (no quick save,
// no quick load, nothing moves, the route stays). Without that DLL, or with a game version it does not know, the add-ons
// go on with the quick save as before.
#include <windows.h>
#include <cstdint>

struct RRLiveJob { uint32_t size; const char *company, *cargo, *target; unsigned km, ferryTime, ferryPrice, validMinutes; };   // "tradeaux.berlin", "cargo.furniture", "lkwlog.wien"
struct RRLiveLine { uint32_t size; const char* source; int tourist; unsigned count; const char* const* targets; const unsigned *km, *time, *ferry, *base; unsigned departure, validMinutes; };   // stops: "city.berlin"

// 1 = done, 0 = not possible (reason in err: no_company no_offers no_cargo no_stop no_lines no_target), -1 = not available now (use the quick save)
namespace RRLive {
inline FARPROC Get(const char* name) { HMODULE m = GetModuleHandleW(L"realistic-radio-live.dll"); return m ? GetProcAddress(m, name) : nullptr; }
inline bool Ready() { auto f = (int (*)())Get("rr_live_ready"); return f && f() == 1; }
inline int Job(const RRLiveJob& j, char* err, int n) { auto f = (int (*)(const RRLiveJob*, char*, int))Get("rr_live_job"); return f ? f(&j, err, n) : -1; }
inline int Line(const RRLiveLine& l, char* err, int n) { auto f = (int (*)(const RRLiveLine*, char*, int))Get("rr_live_line"); return f ? f(&l, err, n) : -1; }
}
