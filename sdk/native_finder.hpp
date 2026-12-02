#pragma once

// Stage 1 CLEAN lab — RegisterNatives table finder.
//
// Generic plumbing copied from the product's native/src/
// native_finder.hpp (same status as got_hook.hpp: a utility, not
// product logic). Lab extension over the product copy: validated
// entries also report the ADDRESS of the fnPtr slot inside the
// registration table (slotAddr), and FindAllRegisterNatives
// collects every validated entry for a name. (The lab's input
// hook patched that slot GOT-style; v2 only READS the table —
// fnPtr + signature — and inline-hooks the function itself.)

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <link.h>
#include <sys/mman.h>
#include <cstdio>

namespace finder {

struct LibRange { uintptr_t start, end; bool exec, read; std::string path; };

inline std::vector<LibRange> RangesFor(const char* libName) {
    std::vector<LibRange> out;
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return out;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        if (!strstr(line, libName)) continue;
        unsigned long s = 0, e = 0;
        char perms[8] = {0};
        if (sscanf(line, "%lx-%lx %7s", &s, &e, perms) == 3) {
            LibRange r; r.start = s; r.end = e;
            r.read = perms[0] == 'r'; r.exec = perms[2] == 'x';
            const char* p = strchr(line, '/');
            r.path = p ? std::string(p) : "";
            if (!r.path.empty() && r.path.back() == '\n') r.path.pop_back();
            out.push_back(r);
        }
    }
    fclose(f);
    return out;
}

inline bool Readable(const std::vector<LibRange>& ranges, uintptr_t addr, size_t len) {
    for (auto& r : ranges) if (r.read && addr >= r.start && addr + len <= r.end) return true;
    return false;
}

struct FoundNative {
    bool valid = false;
    uintptr_t fnPtr = 0;
    uintptr_t offset = 0;
    uintptr_t slotAddr = 0;  // lab extension: &entry[2] in the table
    std::string signature;
    int failStage = 0;
    int candidateCount = 0;
};

struct FinderLog {
    void* user = nullptr;
    void (*emit)(void* user, const char* line) = nullptr;
};

namespace detail {
inline void FinderLogLine(const FinderLog* log, const char* fmt, ...) {
    if (!log || !log->emit) return;
    char buf[640];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    log->emit(log->user, buf);
}
}

inline FoundNative FindRegisterNative(const char* libName, const char* methodName,
                                      const FinderLog* log = nullptr) {
    FoundNative result;
    auto ranges = RangesFor(libName);
    if (ranges.empty()) {
        result.failStage = 1;
        detail::FinderLogLine(log, "finder: no mappings for '%s' in "
                              "/proc/self/maps", libName);
        return result;
    }
    uintptr_t libBase = ranges.front().start;

    size_t nameLen = strlen(methodName) + 1;
    uintptr_t nameAddr = 0;
    for (auto& r : ranges) {
        if (!r.read) continue;
        const char* p = (const char*)r.start;
        size_t span = r.end - r.start;
        for (size_t i = 0; i + nameLen <= span; ++i) {
            if (memcmp(p + i, methodName, nameLen) == 0) { nameAddr = r.start + i; break; }
        }
        if (nameAddr) break;
    }
    if (!nameAddr) {
        result.failStage = 2;
        detail::FinderLogLine(log, "finder: name string '%s' not found "
                              "in any readable mapping of %s (%zu "
                              "ranges walked)", methodName, libName,
                              ranges.size());
        return result;
    }

    for (auto& r : ranges) {
        if (!r.read || r.end - r.start < 24) continue;
        uintptr_t begin = r.start;
        uintptr_t end = r.end - 24;
        for (uintptr_t at = begin; at <= end; at += sizeof(void*)) {
            void** entry = (void**)at;
            if ((uintptr_t)entry[0] != nameAddr) continue;
            ++result.candidateCount;
            auto sigPtr = (uintptr_t)entry[1];
            auto fnPtr = (uintptr_t)entry[2];
            if (!Readable(ranges, sigPtr, 2)) {
                detail::FinderLogLine(log, "finder: candidate at "
                                      "0x%lx (sig=0x%lx fn=0x%lx): "
                                      "rejected - signature pointer "
                                      "not readable",
                                      (unsigned long)at,
                                      (unsigned long)sigPtr,
                                      (unsigned long)fnPtr);
                continue;
            }
            const char* sig = (const char*)sigPtr;
            if (sig[0] != '(') {
                detail::FinderLogLine(log, "finder: candidate at "
                                      "0x%lx (sig=0x%lx fn=0x%lx): "
                                      "rejected - signature does not "
                                      "start with '(' (first byte "
                                      "0x%02x)",
                                      (unsigned long)at,
                                      (unsigned long)sigPtr,
                                      (unsigned long)fnPtr,
                                      (unsigned int)(unsigned char)sig[0]);
                continue;
            }
            bool fnOk = false;
            for (auto& rr : ranges) if (rr.exec && fnPtr >= rr.start && fnPtr < rr.end) fnOk = true;
            if (!fnOk) {
                detail::FinderLogLine(log, "finder: candidate at "
                                      "0x%lx (sig=0x%lx fn=0x%lx): "
                                      "rejected - fnPtr not inside "
                                      "an executable mapping of %s",
                                      (unsigned long)at,
                                      (unsigned long)sigPtr,
                                      (unsigned long)fnPtr, libName);
                continue;
            }
            char sigBuf[128] = {0};
            size_t k = 0;
            while (k < sizeof(sigBuf) - 1 && Readable(ranges, sigPtr + k, 1) && sig[k]) {
                sigBuf[k] = sig[k]; ++k;
            }
            result.valid = true;
            result.fnPtr = fnPtr;
            result.offset = fnPtr - libBase;
            result.slotAddr = at + 2 * sizeof(void*);
            result.signature = sigBuf;
            detail::FinderLogLine(log, "finder: entry at 0x%lx "
                                  "validated: signature '%s' fnPtr "
                                  "0x%lx (%s+0x%lx)",
                                  (unsigned long)at, sigBuf,
                                  (unsigned long)fnPtr, libName,
                                  (unsigned long)result.offset);
            return result;
        }
    }
    if (result.candidateCount > 0) {
        result.failStage = 4;
        detail::FinderLogLine(log, "finder: %d candidate slot(s) "
                              "pointed at the name string 0x%lx; all "
                              "failed validation",
                              result.candidateCount,
                              (unsigned long)nameAddr);
    } else {
        result.failStage = 3;
        detail::FinderLogLine(log, "finder: no slot pointing at the "
                              "name string 0x%lx in any readable "
                              "mapping of %s",
                              (unsigned long)nameAddr, libName);
    }
    return result;
}

// Lab extension: collect EVERY validated registration entry for a
// method name (a class can register overloads under one name; the
// input hook needs all of them). Same validation as
// FindRegisterNative: entry[0] points at the name string, the
// signature is readable and starts with '(', and the fnPtr lands
// inside an executable mapping of the library.
inline std::vector<FoundNative> FindAllRegisterNatives(
        const char* libName, const char* methodName,
        const FinderLog* log = nullptr) {
    std::vector<FoundNative> out;
    auto ranges = RangesFor(libName);
    if (ranges.empty()) return out;
    uintptr_t libBase = ranges.front().start;

    size_t nameLen = strlen(methodName) + 1;
    uintptr_t nameAddr = 0;
    for (auto& r : ranges) {
        if (!r.read) continue;
        const char* p = (const char*)r.start;
        size_t span = r.end - r.start;
        for (size_t i = 0; i + nameLen <= span; ++i) {
            if (memcmp(p + i, methodName, nameLen) == 0) {
                nameAddr = r.start + i;
                break;
            }
        }
        if (nameAddr) break;
    }
    if (!nameAddr) return out;

    for (auto& r : ranges) {
        if (!r.read || r.end - r.start < 24) continue;
        uintptr_t begin = r.start;
        uintptr_t end = r.end - 24;
        for (uintptr_t at = begin; at <= end; at += sizeof(void*)) {
            void** entry = (void**)at;
            if ((uintptr_t)entry[0] != nameAddr) continue;
            auto sigPtr = (uintptr_t)entry[1];
            auto fnPtr = (uintptr_t)entry[2];
            if (!Readable(ranges, sigPtr, 2)) continue;
            const char* sig = (const char*)sigPtr;
            if (sig[0] != '(') continue;
            bool fnOk = false;
            for (auto& rr : ranges)
                if (rr.exec && fnPtr >= rr.start && fnPtr < rr.end)
                    fnOk = true;
            if (!fnOk) continue;
            char sigBuf[128] = {0};
            size_t k = 0;
            while (k < sizeof(sigBuf) - 1 &&
                   Readable(ranges, sigPtr + k, 1) && sig[k]) {
                sigBuf[k] = sig[k];
                ++k;
            }
            FoundNative f;
            f.valid = true;
            f.fnPtr = fnPtr;
            f.offset = fnPtr - libBase;
            f.slotAddr = at + 2 * sizeof(void*);
            f.signature = sigBuf;
            bool dup = false;
            for (auto& e : out)
                if (e.slotAddr == f.slotAddr) { dup = true; break; }
            if (!dup) {
                detail::FinderLogLine(
                    log, "finder(all): entry at 0x%lx validated: "
                         "signature '%s' fnPtr 0x%lx slot 0x%lx",
                    (unsigned long)at, sigBuf, (unsigned long)fnPtr,
                    (unsigned long)f.slotAddr);
                out.push_back(f);
            }
        }
    }
    return out;
}

}
