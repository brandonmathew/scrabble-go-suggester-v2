#pragma once

// Stage 1 CLEAN lab — pure logic (host-tested, no Android/il2cpp deps).
//
// The lab lib's only job is experiment data collection. This header
// holds the parts that can be pinned down by host tests:
//   * the remote experiment config parser (experiments.json),
//   * the screenshot guard (rate / session caps, failure latch),
//   * the screenshot filename convention,
//   * the SETTLE gate: a screenshot may fire only once the state
//     signature that triggered it has been stable ~1 s AND ~2.5 s
//     have passed since the triggering change (4.7.22 fired at the
//     moment of the change and captured mid-transition screens —
//     device-proven flaw; see RESEARCH notes in the commit message).
//
// The Android-side framework (fetch loop, capture, experiment ticks)
// lives in lab_main.cpp; only pure rules live here.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "minijson.hpp"

namespace lab {

// ---- Remote experiment config ----
// The lab polls a small JSON file on the lab repo:
//   {"active": "<experiment-id>"}
// "none", a missing "active" field, an unknown id, or malformed JSON
// all mean NO experiment is armed.

inline bool IsKnownExperiment(const std::string& id) {
    return id == "census" || id == "worddrop" || id == "placement" ||
           id == "dailypuzzle" || id == "taptest" ||
           id == "submittest" || id == "dragtest" ||
           id == "rackprobe" || id == "worddrag" ||
           id == "wfprobe" || id == "wffull" ||
           id == "autoplay" || id == "speedtest";
}

enum class ConfigParse {
    kArmed,     // a known experiment id is armed; outId holds it
    kNone,      // valid/absent config, nothing armed; outId = "none"
    kMalformed, // body is not a JSON object at all; outId = "none"
};

inline ConfigParse ParseExperimentConfig(const std::string& body,
                                         std::string& outId) {
    outId = "none";
    minijson::Value root;
    if (!minijson::Parse(body, root) || !root.IsObject())
        return ConfigParse::kMalformed;
    const minijson::Value* active = root.Find("active");
    if (!active || active->type != minijson::Value::Type::String)
        return ConfigParse::kNone;
    if (active->str.empty() || active->str == "none")
        return ConfigParse::kNone;
    if (!IsKnownExperiment(active->str)) return ConfigParse::kNone;
    outId = active->str;
    return ConfigParse::kArmed;
}

// ---- Diagnostic switches (4.7.27) ----
// Optional fields in the same experiments.json body, read by the
// crash-diagnosis build. Every field is optional; an absent field,
// an unrecognized value, or an unparseable body all yield the
// DEFAULT, and the defaults reproduce the 4.7.25 behaviour exactly:
//   "inputhook":   "patch" (default) | "logonly" | "off"
//   "tickmarkers": "on" (default) | "off"
//   "heartbeat":   "on" (default) | "off"

enum class InputHookMode { kOff, kLogOnly, kPatch };

struct LabSwitches {
    InputHookMode inputHook = InputHookMode::kPatch;
    bool tickMarkers = true;
    bool heartbeat = true;
};

inline const char* InputHookModeName(InputHookMode m) {
    switch (m) {
        case InputHookMode::kOff: return "off";
        case InputHookMode::kLogOnly: return "logonly";
        case InputHookMode::kPatch: return "patch";
    }
    return "patch";
}

inline LabSwitches ParseLabSwitches(const std::string& body) {
    LabSwitches sw;  // defaults
    minijson::Value root;
    if (!minijson::Parse(body, root) || !root.IsObject()) return sw;
    const minijson::Value* ih = root.Find("inputhook");
    if (ih && ih->type == minijson::Value::Type::String) {
        if (ih->str == "off") sw.inputHook = InputHookMode::kOff;
        else if (ih->str == "logonly") sw.inputHook = InputHookMode::kLogOnly;
        else if (ih->str == "patch") sw.inputHook = InputHookMode::kPatch;
    }
    const minijson::Value* tm = root.Find("tickmarkers");
    if (tm && tm->type == minijson::Value::Type::String) {
        if (tm->str == "off") sw.tickMarkers = false;
        else if (tm->str == "on") sw.tickMarkers = true;
    }
    const minijson::Value* hb = root.Find("heartbeat");
    if (hb && hb->type == minijson::Value::Type::String) {
        if (hb->str == "off") sw.heartbeat = false;
        else if (hb->str == "on") sw.heartbeat = true;
    }
    return sw;
}

// ---- Word-drag cadence (worddrag, 4.7.35) ----
// Optional integer field "ms" in the same experiments.json
// body: the per-step cadence of the worddrag gesture, so the
// speed floor of the WordFind path drag can be probed from the
// config alone ({"active":"worddrag","ms":40}) without a
// rebuild. Absent, non-numeric, or unparseable -> the default;
// the value is clamped to [10, 500] ms. A JSON number is the
// canonical form; a string of digits is accepted too.

inline constexpr int kWordDragDefaultMs = 100;
inline constexpr int kWordDragMinMs = 10;
inline constexpr int kWordDragMaxMs = 500;

inline int ParseWordDragCadenceMs(const std::string& body) {
    minijson::Value root;
    if (!minijson::Parse(body, root) || !root.IsObject())
        return kWordDragDefaultMs;
    const minijson::Value* ms = root.Find("ms");
    if (!ms) return kWordDragDefaultMs;
    long v = 0;
    if (ms->type == minijson::Value::Type::Number) {
        v = (long)ms->number;
    } else if (ms->type == minijson::Value::Type::String) {
        if (ms->str.empty()) return kWordDragDefaultMs;
        char* end = nullptr;
        v = std::strtol(ms->str.c_str(), &end, 10);
        if (!end || *end != '\0') return kWordDragDefaultMs;
    } else {
        return kWordDragDefaultMs;
    }
    if (v < kWordDragMinMs) v = kWordDragMinMs;
    if (v > kWordDragMaxMs) v = kWordDragMaxMs;
    return (int)v;
}

// ---- Autoplay drag cadence (autoplay, 4.7.46) ----
// The same optional "ms" field, read for the autoplay
// experiment: the fixed per-step cadence of the placement
// drag for the arm's whole every-turn run, so Brandon can
// direct a different single speed by config alone
// ({"active":"autoplay","ms":40}) without a rebuild. The
// default is the device-proven 50 ms; the clamp range
// matches worddrag's. Absent, non-numeric, or unparseable
// -> the default. A JSON number is the canonical form; a
// string of digits is accepted too.

inline constexpr int kAutoplayDefaultMs = 10;  // v2 directive (Brandon, 2026-12-02): 10 ms default
inline constexpr int kAutoplayMinMs = 10;
inline constexpr int kAutoplayMaxMs = 500;

inline int ParseAutoplayCadenceMs(const std::string& body) {
    minijson::Value root;
    if (!minijson::Parse(body, root) || !root.IsObject())
        return kAutoplayDefaultMs;
    const minijson::Value* ms = root.Find("ms");
    if (!ms) return kAutoplayDefaultMs;
    long v = 0;
    if (ms->type == minijson::Value::Type::Number) {
        v = (long)ms->number;
    } else if (ms->type == minijson::Value::Type::String) {
        if (ms->str.empty()) return kAutoplayDefaultMs;
        char* end = nullptr;
        v = std::strtol(ms->str.c_str(), &end, 10);
        if (!end || *end != '\0') return kAutoplayDefaultMs;
    } else {
        return kAutoplayDefaultMs;
    }
    if (v < kAutoplayMinMs) v = kAutoplayMinMs;
    if (v > kAutoplayMaxMs) v = kAutoplayMaxMs;
    return (int)v;
}

// ---- Autoplay turn loop (autoplay, 4.7.46) ----
// Pure bookkeeping for autoplay's every-turn loop. Up to
// 4.7.45 the arm fired ONE cycle and stopped (the device
// run played QIGONG, then the next turn never fired —
// Brandon: "1st turn works fine. Next turn doesnt
// autoplay"). The loop now plays successive turns of the
// SAME game session until a stop condition ends the arm:
//   * a passing verdict counts the turn and loops back to
//     the wait state (the bot plays in between);
//   * any failure stops the arm (the Android side recalls
//     placed-but-unsubmitted tiles first) — a failure never
//     cascades into the next turn;
//   * a game that was established and then cannot be found
//     for kGoneMs continuously ends the arm (he left the
//     game). The session identity itself (the game's
//     stable GameId, 4.7.47 — CheckSessionId below) is
//     compared on the Android side; this machine only runs
//     the gone clock. Before any session exists the wait
//     is unbounded — the established flow is arm first,
//     open the game after — and a bot's turn is NOT gone
//     time: the session parcel still resolves on the bot's
//     turn, so the clock stays reset;
//   * kMaxTurns completed turns is a sanity cap.

struct AutoplayLoop {
    static constexpr int kMaxTurns = 40;
    static constexpr int64_t kGoneMs = 60000;

    int turns = 0;  // turns completed with a passing verdict
    bool done = false;
    int64_t goneSinceMs = -1;  // current game-gone stretch

    // Feeds one wait-state observation. sessionKnown: the
    // arm has established its game session. sessionGone:
    // this tick could not resolve that session at all.
    // Returns true when the arm must end (a known session
    // gone for kGoneMs continuously); also true once done.
    bool ObserveGone(bool sessionKnown, bool sessionGone,
                     int64_t nowMs) {
        if (done) return true;
        if (!sessionKnown || !sessionGone) {
            goneSinceMs = -1;
            return false;
        }
        if (goneSinceMs < 0) goneSinceMs = nowMs;
        if (nowMs - goneSinceMs >= kGoneMs) {
            done = true;
            return true;
        }
        return false;
    }

    // Records a passing verdict. Returns true when this
    // turn hit the cap and the arm ends with it.
    bool NoteTurnComplete() {
        if (done) return true;
        ++turns;
        if (turns >= kMaxTurns) {
            done = true;
            return true;
        }
        return false;
    }

    // Records a stopping ending (a failed turn, a session
    // change): the arm is over.
    void NoteStop() { done = true; }
};

// ---- Autoplay session identity (autoplay, 4.7.47) ----
// The 4.7.46 loop identified its session by the parcel
// POINTER. Device-proven wrong: when the opponent's move
// lands, the game swaps in a fresh parcel object for the
// SAME game, so the pointer changed mid-game and the
// guard ended the arm 4 s into the first bot turn
// (BULIMIA played, "turn 1 complete", then "END reason=
// game session changed"). The identity is now the game's
// stable id — BaseGameDto.GameId, a string reached via
// BoardModel.GameDto — compared BY VALUE:
//   * current empty (the id could not be read on this
//     snapshot): Unreadable — never an ending; the 60 s
//     no-longer-live rule still protects the arm, and if
//     the id can never be read the session-change check
//     is simply off (never a pointer fallback);
//   * captured empty, current non-empty: NoSessionYet —
//     the Android side captures it as the arm's session;
//   * both non-empty and equal: Same — keep playing,
//     whatever the parcel pointer did;
//   * both non-empty and different: Changed — the arm
//     ends ("game session changed").

enum class SessionIdCheck {
    Unreadable,
    NoSessionYet,
    Same,
    Changed,
};

inline SessionIdCheck CheckSessionId(const std::string& captured,
                                     const std::string& current) {
    if (current.empty()) return SessionIdCheck::Unreadable;
    if (captured.empty()) return SessionIdCheck::NoSessionYet;
    return captured == current ? SessionIdCheck::Same
                               : SessionIdCheck::Changed;
}

// ---- /proc/self/maps line parsing (4.7.27 diagnostics) ----
// Pure parsing helpers for the input-hook checkpoints: find what
// a maps line says about a range and turn its rwx permission
// letters into mprotect() bits. The PROT_* values are the stable
// Linux/Android constants (READ=1, WRITE=2, EXEC=4); keeping them
// as literals keeps this header free of system includes.

struct MapsEntry {
    uintptr_t start = 0;
    uintptr_t end = 0;
    std::string perms;  // e.g. "rw-p"
    bool ok = false;
};

inline bool ParseMapsLine(const std::string& line, MapsEntry& out) {
    unsigned long s = 0, e = 0;
    char perms[8] = {0};
    if (std::sscanf(line.c_str(), "%lx-%lx %7s", &s, &e, perms) != 3)
        return false;
    out.start = (uintptr_t)s;
    out.end = (uintptr_t)e;
    out.perms = perms;
    out.ok = true;
    return true;
}

inline bool MapsLineContains(const std::string& line, uintptr_t addr,
                             MapsEntry& out) {
    if (!ParseMapsLine(line, out)) return false;
    return addr >= out.start && addr < out.end;
}

inline int ProtFromPerms(const std::string& perms) {
    int prot = 0;
    if (perms.size() > 0 && perms[0] == 'r') prot |= 1;  // PROT_READ
    if (perms.size() > 1 && perms[1] == 'w') prot |= 2;  // PROT_WRITE
    if (perms.size() > 2 && perms[2] == 'x') prot |= 4;  // PROT_EXEC
    return prot;
}

// ---- Screenshot guards ----
// At most one capture event per 2 s and at most 60 events per
// session; any capture failure latches capture off for the session.
// A session is identified by (experiment, arm generation, session
// key) — the framework resets the gate when the identity changes.

struct ShotGate {
    static constexpr int64_t kMinIntervalMs = 2000;
    static constexpr int kMaxPerSession = 60;

    int64_t lastEventMs = -1;
    int sessionCount = 0;
    bool disabled = false;  // a capture failed: off for the session

    void ResetSession() {
        lastEventMs = -1;
        sessionCount = 0;
        disabled = false;
    }

    // True (and the event is recorded) when a capture may start now.
    bool TryBegin(int64_t nowMs) {
        if (disabled) return false;
        if (sessionCount >= kMaxPerSession) return false;
        if (lastEventMs >= 0 && nowMs - lastEventMs < kMinIntervalMs)
            return false;
        lastEventMs = nowMs;
        ++sessionCount;
        return true;
    }
};

// Filename convention: the (only) clean shot is
//   shot-<exp>-<yyyymmdd>-<hhmmss>-<seq>.png
// The clean lab has no menu/overlay, so there is no "-menu" pair.
inline std::string ShotBaseName(const std::string& expId,
                                const std::string& yyyymmdd,
                                const std::string& hhmmss, int seq) {
    char buf[256];
    std::snprintf(buf, sizeof(buf), "shot-%s-%s-%s-%03d", expId.c_str(),
                  yyyymmdd.c_str(), hhmmss.c_str(), seq);
    return buf;
}

inline std::string ShotFileName(const std::string& base) {
    return base + ".png";
}

// ---- Settle gate ----
// An experiment calls Observe() whenever the data signature behind a
// would-be screenshot changes (i.e. when it logs a new data block).
// The capture becomes Due() only when BOTH:
//   * the signature has been stable for >= kStableMs (no Observe()
//     with a different signature since), and
//   * >= kMinDelayMs have passed since the triggering change.
// If the signature changes again first, the gate re-arms (both
// clocks restart for the new signature). MarkFired() consumes the
// due state so one signature yields at most one screenshot; the
// next signature change re-arms the gate.

struct SettleGate {
    static constexpr int64_t kStableMs = 1000;
    static constexpr int64_t kMinDelayMs = 2500;

    std::string sig;
    int64_t sigSinceMs = -1;    // when the current sig first appeared
    int64_t lastChangeMs = -1;  // last time the sig changed
    bool fired = false;

    void Reset() {
        sig.clear();
        sigSinceMs = -1;
        lastChangeMs = -1;
        fired = false;
    }

    void Observe(const std::string& s, int64_t nowMs) {
        if (s == sig) return;
        sig = s;
        sigSinceMs = nowMs;
        lastChangeMs = nowMs;
        fired = false;
    }

    bool Due(int64_t nowMs) const {
        if (sig.empty() || fired) return false;
        if (sigSinceMs < 0 || lastChangeMs < 0) return false;
        return (nowMs - lastChangeMs >= kStableMs) &&
               (nowMs - sigSinceMs >= kMinDelayMs);
    }

    void MarkFired() { fired = true; }
};

// ---- Dwell gate ----
// The batch-2 gate experiments (taptest / submittest) may act only
// on a state that has stopped changing: the caller feeds a key
// describing the live state every tick; the gate reports Ready()
// once the SAME key has been observed continuously for dwellMs.
// A different key restarts the clock. Pure timing/key logic — the
// Android side supplies the keys.

struct DwellGate {
    std::string key;
    int64_t sinceMs = -1;

    void Reset() {
        key.clear();
        sinceMs = -1;
    }

    void Observe(const std::string& k, int64_t nowMs) {
        if (k == key) return;
        key = k;
        sinceMs = nowMs;
    }

    bool Ready(int64_t nowMs, int64_t dwellMs) const {
        if (key.empty() || sinceMs < 0) return false;
        return nowMs - sinceMs >= dwellMs;
    }
};

// ---- Stable-signature gate ----
// The wfprobe board-settle gate (4.7.40): the caller feeds a
// signature string describing the observed state every tick
// (for wfprobe, the board's tile letters in order); the gate
// reports Ready() once the SAME signature has been observed
// continuously for stableMs. Any change restarts the clock,
// and an empty signature never settles. Pure timing /
// signature logic — the Android side supplies the signatures.

struct StableSigGate {
    std::string sig;
    int64_t sinceMs = -1;

    void Reset() {
        sig.clear();
        sinceMs = -1;
    }

    void Observe(const std::string& s, int64_t nowMs) {
        if (s == sig) return;
        sig = s;
        sinceMs = nowMs;
    }

    bool Ready(int64_t nowMs, int64_t stableMs) const {
        if (sig.empty() || sinceMs < 0) return false;
        return nowMs - sinceMs >= stableMs;
    }
};

// ---- Tumbler tap geometry (taptest) ----
// DEVICE-PROVEN calibration from the product's Tumbler highlight
// work (payloads 4.7.15-4.7.18, verified on Brandon's phone
// 2026-11-30): Tumbler tile positions live on a canvas of world
// width ~733 units, aspect-locked to the surface, mapped by
//   px = surfaceW/2 + s*x,  py = surfaceH/2 - s*y,  s = surfaceW/733
// The playable heads row centre is y = -384 canvas units. The
// reel x-centres are -286.25 + 114.75*i (pitch 114.75, tile
// width 121.5, first centre -286.25). There is deliberately NO
// extrapolated fallback: the taptest fires only at reel 0 and
// only on the proven 6-reel board (see TumblerTapHeadsReady) —
// the 4.7.27 build fell back to an extrapolated centre when its
// observation read zero reels and tapped the seam between two
// tiles.

inline double TumblerReelCentreX(int reel) {
    return -286.25 + 114.75 * (double)reel;
}

// The taptest may fire only on the proven board: exactly 6
// reels, every head readable. Anything else would be firing
// blind.
inline bool TumblerTapHeadsReady(int reelCount, int readableHeads) {
    return reelCount == 6 && readableHeads == reelCount;
}

inline constexpr double kTumblerHeadsCentreY = -384.0;
inline constexpr double kTumblerCanvasWidth = 733.0;

inline void TumblerCanvasToPixel(double cx, double cy, int surfaceW,
                                 int surfaceH, double& outPx,
                                 double& outPy) {
    double s = (double)surfaceW / kTumblerCanvasWidth;
    outPx = surfaceW / 2.0 + s * cx;
    outPy = surfaceH / 2.0 - s * cy;
}

// ---- Placement drag geometry (dragtest, 4.7.30) ----
// Pure pieces of the dragtest: which square to drag onto, and
// the points along the drag path. Everything else (where the
// squares and the rack tile actually are on screen) is read
// from live game state in lab_main.cpp — no pixel is guessed.

// Index (row * width + column) of the EMPTY square nearest the
// board centre. The centre square uses the product highlight's
// convention, (height/2) * width + width/2. Distance is the
// squared grid distance to that centre square; ties go to the
// lowest index so the choice is deterministic. Returns -1 when
// the board is degenerate or every square is occupied.
inline int NearestEmptyToCentre(const bool* occupied, int count,
                                int width, int height) {
    if (!occupied || width <= 0 || height <= 0 ||
        count != width * height)
        return -1;
    const int cc = width / 2, cr = height / 2;
    int best = -1, bestD = 0;
    for (int idx = 0; idx < count; ++idx) {
        if (occupied[idx]) continue;
        int r = idx / width, c = idx % width;
        int d = (r - cr) * (r - cr) + (c - cc) * (c - cc);
        if (best < 0 || d < bestD) {
            best = idx;
            bestD = d;
        }
    }
    return best;
}

// Point `step` of `steps` along the straight drag path from
// (fx, fy) to (tx, ty): step 0 is the start, step == steps is
// the target. Out-of-range steps clamp to the ends.
inline void DragStepPoint(double fx, double fy, double tx,
                          double ty, int step, int steps,
                          double& outX, double& outY) {
    double f = steps > 0 ? (double)step / (double)steps : 1.0;
    if (f < 0.0) f = 0.0;
    if (f > 1.0) f = 1.0;
    outX = fx + (tx - fx) * f;
    outY = fy + (ty - fy) * f;
}

// ---- Autoplay plan mapping (4.7.44) ----
//
// The autoplay experiment (Brandon's directive 2026-11-30: build a
// lab version with the solver + auto-play that places the top word
// and submits it, tested on a free Zoey bot match) turns a solver
// move into an ordered list of rack->board drags. The mapping is
// pure logic and lives here so the host tests pin it down.
//
// Move contract (mirrors the product solver's Move): `word` is the
// full word in UPPERCASE; (row, col) is its first cell; `down`
// selects the direction; `uses` carries ONE entry per tile the move
// PLACES, in placement order along the word: 'A'..'Z' = a real rack
// tile showing that letter, 'a'..'z' = a blank played as that
// letter. Cells the word passes over that are already occupied on
// the board consume NO uses entry and must already show the word's
// letter there. `rack` carries one entry per physical rack slot:
// 0..25 = the letter on that slot's tile, -1 = a blank tile. Slot
// order is the parcel/_rackTilesFromDTO order, which the device
// rounds proved equals the on-screen rack order (Route 1 drop
// targets are indexed by it).

struct AutoDragStep {
    int rackSlot;   // rack slot the tile is dragged FROM
    int boardIdx;   // board cell (row * W + col) it is dragged TO
    int letter;     // 0..25, the letter the tile shows once placed
    bool blank;     // true when the dragged tile is the rack blank
};

// Build the ordered drag list for one solver move. Each placed tile
// consumes the FIRST still-unused rack slot that can supply it (a
// matching letter slot for a real tile, a blank slot for a blank
// use) — slots are consumed in order, never reused. Returns false
// (with `fail` set) on any inconsistency: the word walking off the
// board, an occupied cell whose letter disagrees with the word, a
// uses entry that disagrees with the word letter at its cell, a
// uses/board mismatch (more or fewer placements than uses), or no
// free rack slot able to supply a needed tile.
inline bool PlanMoveDrags(const int* boardLetter, int W, int H,
                          const std::string& word, int row, int col,
                          bool down, const std::string& uses,
                          const std::vector<int>& rack,
                          std::vector<AutoDragStep>& out,
                          std::string& fail) {
    out.clear();
    fail.clear();
    if (!boardLetter || W <= 0 || H <= 0 || word.empty()) {
        fail = "bad inputs";
        return false;
    }
    std::vector<char> slotUsed(rack.size(), 0);
    size_t usesAt = 0;
    for (size_t i = 0; i < word.size(); ++i) {
        int r = row + (down ? (int)i : 0);
        int c = col + (down ? 0 : (int)i);
        if (r < 0 || r >= H || c < 0 || c >= W) {
            fail = "word walks off the board";
            return false;
        }
        int idx = r * W + c;
        int want = word[i] - 'A';
        if (want < 0 || want > 25) {
            fail = "word letter out of range";
            return false;
        }
        int onBoard = boardLetter[idx];
        if (onBoard >= 0) {
            if (onBoard != want) {
                fail = "occupied cell letter disagrees with word";
                return false;
            }
            continue;  // already on the board: nothing to drag
        }
        if (usesAt >= uses.size()) {
            fail = "uses exhausted before the word ended";
            return false;
        }
        char u = uses[usesAt++];
        bool blank = (u >= 'a' && u <= 'z');
        int uLetter = blank ? (u - 'a') : (u - 'A');
        if (uLetter != want) {
            fail = "uses entry disagrees with word letter";
            return false;
        }
        int slot = -1;
        for (size_t s = 0; s < rack.size(); ++s) {
            if (slotUsed[s]) continue;
            if (blank ? (rack[s] < 0) : (rack[s] == want)) {
                slot = (int)s;
                break;
            }
        }
        if (slot < 0) {
            fail = blank ? "no free blank slot for a blank use"
                         : "no free rack slot with the needed letter";
            return false;
        }
        slotUsed[slot] = 1;
        AutoDragStep st;
        st.rackSlot = slot;
        st.boardIdx = idx;
        st.letter = want;
        st.blank = blank;
        out.push_back(st);
    }
    if (usesAt != uses.size()) {
        fail = "uses has entries the word never placed";
        return false;
    }
    if (out.empty()) {
        fail = "move places no tiles";
        return false;
    }
    return true;
}

// True when a solver move's uses string spends a blank anywhere.
inline bool MoveUsesBlank(const std::string& uses) {
    for (char u : uses)
        if (u >= 'a' && u <= 'z') return true;
    return false;
}

// The autoplay blank rule's core decision over the solver's
// ranked list: the index of the first move that does not use
// a blank, or -1 when every move uses one (or the list is
// empty) — the caller then ends the arm ("solver found only
// blank moves"). Blank moves are never candidates: playing
// one needs the game's letter picker, which is out of scope.
inline int FirstBlankFreeMove(
    const std::vector<std::string>& usesList) {
    for (size_t i = 0; i < usesList.size(); ++i)
        if (!MoveUsesBlank(usesList[i])) return (int)i;
    return -1;
}

// ---- Blank letter picker (autoplay, 4.7.50 probe ->
// 4.7.51 full path) ----
// Brandon (2026-11-30): teach autoplay to use the wild
// card too. Playing a blank needs the game's letter
// picker. The 4.7.50 probe mapped it live (device,
// 2026-12-01): BoardScene -> 'Scrabble_BlankTile' ->
// 'Content' -> 'Tiles' -> 'Grid' -> the letter buttons
// as Grid's direct children. 4.7.51 plays through it:
// when the solver's top move spends the blank exactly
// once, the cycle drags the move's other tiles, drops
// the blank last, deep-walks the Grid subtree, identifies
// the needed letter's button (by name, else by the
// walked pixels' grid order), taps it, and submits as
// usual. All positions come from the game's own
// transforms projected through its camera, as everywhere
// in the lab. The pure decisions live here so the host
// tests pin them down.

// The letters a move's uses string assigns to its blank
// spends, in spend order, uppercased: "CAt" -> "T" (the
// blank plays the T). Empty when the move spends no
// blank.
inline std::string BlankAssignedLetters(const std::string& uses) {
    std::string out;
    for (char u : uses)
        if (u >= 'a' && u <= 'z') out += (char)(u - 'a' + 'A');
    return out;
}

// How the cycle routes a solver top move that spends the
// blank (the caller only asks when the top move spends
// at least one):
//   kPickerPath   — the top move spends the blank exactly
//                   once and — when the live dictionary
//                   check is on — the loaded dictionary
//                   accepts it: play it through the
//                   letter picker.
//   kPlayNormally — everything else: a livecheck-rejected
//                   top move, and any move spending the
//                   blank TWICE (two picker rounds are
//                   not attempted). The unchanged blank
//                   rule then picks a blank-free move, or
//                   ends the arm when none exists.
// A blank move ranked below a blank-free top never
// routes anywhere: the top move is what the arm plays.
enum class BlankTopRoute { kPlayNormally, kPickerPath };

inline BlankTopRoute RouteBlankTopMove(int blankSpends,
                                       bool liveCheckOn,
                                       bool topPassesLiveCheck) {
    if (blankSpends != 1) return BlankTopRoute::kPlayNormally;
    if (liveCheckOn && !topPassesLiveCheck)
        return BlankTopRoute::kPlayNormally;
    return BlankTopRoute::kPickerPath;
}

// Candidate tag for the picker scene walks: a node whose
// name looks like part of the letter picker — it mentions
// blank/letter/pick/choose/keyboard/alphabet (any case),
// or it is a single letter character (a letter button
// named by its letter, e.g. 'Q').
inline bool ProbeCandidateName(const std::string& name) {
    if (name.size() == 1) {
        char c = name[0];
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    }
    std::string f;
    for (char c : name) f += (char)std::tolower((unsigned char)c);
    return f.find("blank") != std::string::npos ||
           f.find("letter") != std::string::npos ||
           f.find("pick") != std::string::npos ||
           f.find("choose") != std::string::npos ||
           f.find("keyboard") != std::string::npos ||
           f.find("alphabet") != std::string::npos;
}

// The picker path's drag order over a planned move's
// steps: every non-blank step in plan order, then the
// FIRST blank step (the blank drops last, so the picker
// opens over the finished formation). Only single-blank
// moves route to the picker path, so every step is
// dragged; a further blank step (never routed here)
// would not be.
inline std::vector<int> BlankProbeDragOrder(
    const std::vector<AutoDragStep>& steps) {
    std::vector<int> order;
    int firstBlank = -1;
    for (size_t i = 0; i < steps.size(); ++i) {
        if (steps[i].blank) {
            if (firstBlank < 0) firstBlank = (int)i;
        } else {
            order.push_back((int)i);
        }
    }
    if (firstBlank >= 0) order.push_back(firstBlank);
    return order;
}

// ---- Picker letter identification (autoplay, 4.7.51) ----
// One letter-button candidate from the picker deep walk:
// a direct child of the picker's 'Grid' node, with the
// pixel its own transform position projects to through
// the game's camera (-1 when the projection failed).
struct PickerCandidate {
    std::string name;
    double px = -1, py = -1;
};

// The identification result: the candidate index and how
// it was identified ("name" or "grid").
struct PickerPick {
    bool found = false;
    int index = -1;
    const char* method = "";
};

// Candidate filtering (4.7.52): the deep walk collects
// ALL of Grid's direct children, but the device Grid
// holds one child that is not a button — the prefab
// template the game stamps its buttons from.
// Device-proven on the 4.7.51 run (2026-12-01 00:17
// HST): 27 direct children — the 26 real buttons, all
// named 'Cell(Clone)', on a perfect lattice, PLUS the
// template named 'Cell' (no '(Clone)') at (230.2,
// 736.4), off-lattice. Unfiltered, the 27 broke the
// grid path's exactly-26 requirement and the arm ended
// with the letter unidentified. Rule: when at least
// one child is named 'Cell(Clone)', the candidates are
// exactly the 'Cell(Clone)' children (the instantiated
// buttons); otherwise all direct children, as before.
// The filter proves nothing by itself — identification
// still runs the unchanged name/grid validations over
// the filtered set, so a clone set that is not a clean
// 26 still identifies nothing.
struct PickerCandidateFilter {
    std::vector<PickerCandidate> cands;
    int total = 0;   // direct children collected
    int clones = 0;  // children named 'Cell(Clone)'
    int using_ = 0;  // candidates kept for identification
};

inline PickerCandidateFilter FilterPickerCandidates(
    const std::vector<PickerCandidate>& all) {
    PickerCandidateFilter out;
    out.total = (int)all.size();
    for (const auto& c : all)
        if (c.name == "Cell(Clone)") ++out.clones;
    if (out.clones > 0) {
        for (const auto& c : all)
            if (c.name == "Cell(Clone)") out.cands.push_back(c);
    } else {
        out.cands = all;
    }
    out.using_ = (int)out.cands.size();
    return out;
}

// Name identification for one candidate: the needed
// letter appears in the name either as the whole trimmed
// name ('G', ' G ') or as a delimited token — the name is
// split on every non-alphanumeric character and a token
// of exactly that one letter must appear ('Letter_G',
// 'Tile_G', 'G_Button', 'letter-g'). A letter that is
// merely the first character of a longer token never
// matches ('Gold' and 'Grid' do not identify G, 'G2'
// does not either). Case-insensitive on the letter.
inline bool PickerNameMatchesLetter(const std::string& name,
                                    char letter) {
    if (letter < 'A' || letter > 'Z') return false;
    size_t b = name.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return false;
    size_t e = name.find_last_not_of(" \t\r\n");
    std::string t = name.substr(b, e - b + 1);
    auto isLetterTok = [&](const std::string& tok) {
        return tok.size() == 1 &&
               std::isalpha((unsigned char)tok[0]) &&
               std::toupper((unsigned char)tok[0]) == letter;
    };
    if (isLetterTok(t)) return true;
    std::string tok;
    for (size_t i = 0; i <= t.size(); ++i) {
        if (i < t.size() &&
            std::isalnum((unsigned char)t[i])) {
            tok += t[i];
        } else {
            if (isLetterTok(tok)) return true;
            tok.clear();
        }
    }
    return false;
}

// Grid-order identification: exactly 26 candidates whose
// walked pixels form the picker's reading-order grid —
// five columns per row, rows top to bottom, the layout
// the 4.7.50 probe's structure implies and Brandon's
// reference photo shows (visual reference only; every
// position here is a walked pixel): rows A-E, F-J, K-O,
// P-T, U-Y, then Z alone in the last row. "Clean" is
// checked, not assumed: the py clustering must yield
// exactly those row sizes, each row's pixels must
// strictly increase left to right, the five full rows'
// columns must line up (spread within one row pitch),
// and Z must sit within one pitch of the middle column.
// On success *outIndex is the candidate at the letter's
// reading-order position.
inline bool PickerGridPick(const std::vector<PickerCandidate>& cands,
                           char letter, int* outIndex) {
    if (outIndex) *outIndex = -1;
    if (letter < 'A' || letter > 'Z') return false;
    if (cands.size() != 26) return false;
    double minPy = 0, maxPy = 0;
    for (size_t i = 0; i < cands.size(); ++i) {
        if (cands[i].px < 0 || cands[i].py < 0) return false;
        if (i == 0 || cands[i].py < minPy) minPy = cands[i].py;
        if (i == 0 || cands[i].py > maxPy) maxPy = cands[i].py;
    }
    double pitch = (maxPy - minPy) / 5.0;
    if (pitch < 4.0) return false;  // degenerate: no row spread
    // Cluster into rows by py (screen y grows downward, so
    // ascending py walks the rows top to bottom).
    std::vector<int> byPy(cands.size());
    for (size_t i = 0; i < byPy.size(); ++i) byPy[i] = (int)i;
    std::sort(byPy.begin(), byPy.end(), [&](int a, int b) {
        return cands[a].py < cands[b].py;
    });
    std::vector<std::vector<int>> rows;
    for (int idx : byPy) {
        if (rows.empty() ||
            cands[idx].py - cands[rows.back()[0]].py > pitch / 3.0)
            rows.push_back({});
        rows.back().push_back(idx);
    }
    static const int kRowSizes[6] = {5, 5, 5, 5, 5, 1};
    if (rows.size() != 6) return false;
    for (int r = 0; r < 6; ++r)
        if ((int)rows[r].size() != kRowSizes[r]) return false;
    // Reading order within each row: ascending px, and
    // strictly so (overlapping buttons are not a grid).
    std::vector<int> reading;
    for (int r = 0; r < 6; ++r) {
        std::sort(rows[r].begin(), rows[r].end(),
                  [&](int a, int b) { return cands[a].px < cands[b].px; });
        for (size_t k = 1; k < rows[r].size(); ++k)
            if (cands[rows[r][k]].px - cands[rows[r][k - 1]].px <= 1.0)
                return false;
        reading.insert(reading.end(), rows[r].begin(), rows[r].end());
    }
    // Column alignment across the five full rows.
    for (int col = 0; col < 5; ++col) {
        double lo = cands[rows[0][col]].px, hi = lo;
        for (int r = 1; r < 5; ++r) {
            double px = cands[rows[r][col]].px;
            if (px < lo) lo = px;
            if (px > hi) hi = px;
        }
        if (hi - lo > pitch) return false;
    }
    // Z sits centred: within one pitch of the middle
    // column's mean px.
    double mid = 0;
    for (int r = 0; r < 5; ++r) mid += cands[rows[r][2]].px;
    mid /= 5.0;
    if (std::fabs(cands[rows[5][0]].px - mid) > pitch) return false;
    if (outIndex) *outIndex = reading[letter - 'A'];
    return true;
}

// Identify the needed letter's button among the Grid's
// direct children, name first (an unambiguous single
// name match wins), grid order second. Neither firing
// means not identified — the caller ends the arm with
// the tiles left placed rather than tapping a guess.
inline PickerPick IdentifyPickerLetter(
    const std::vector<PickerCandidate>& cands, char letter) {
    PickerPick pick;
    int nameIdx = -1, nameCount = 0;
    for (size_t i = 0; i < cands.size(); ++i)
        if (PickerNameMatchesLetter(cands[i].name, letter)) {
            nameIdx = (int)i;
            ++nameCount;
        }
    if (nameCount == 1) {
        pick.found = true;
        pick.index = nameIdx;
        pick.method = "name";
        return pick;
    }
    int gridIdx = -1;
    if (PickerGridPick(cands, letter, &gridIdx)) {
        pick.found = true;
        pick.index = gridIdx;
        pick.method = "grid";
        return pick;
    }
    return pick;
}

// ---- Rack tile classification (autoplay/speedtest, 4.7.49) ----
// One rack tile string as read from the game, classified for
// the solver. The solver's rack encoding is a letter index
// 0..25 per tile, with -1 for a blank (Solver counts rack
// entries < 0 as blanks — its wildcard). A blank is a VALID
// rack entry, in two encodings the lab's string reads
// produce:
//   * an empty string — the parcel model's blank encoding,
//     and what a null list entry reads back as;
//   * a single-space string — device-proven on the 4.7.48
//     autoplay run (2026-11-30 23:48 HST): the parcel rack
//     read [n,n,e,o,e, ,e] with the blank at slot 5, and the
//     old validation aborted the arm on it ("ABORT rack tile
//     ' ' unreadable") before solving, even though blank-free
//     moves existed. A string of spaces only is the same
//     encoding family and is accepted as a blank too.
// Anything else (a multi-letter string, a digit, a symbol)
// is a genuinely unreadable entry and still aborts the arm.
enum class RackTileKind { kLetter, kBlank, kInvalid };

struct RackTileClass {
    RackTileKind kind = RackTileKind::kInvalid;
    int letter = -1;  // 0..25 when kind == kLetter
};

inline RackTileClass ClassifyRackTile(const std::string& s) {
    RackTileClass out;
    if (s.empty()) {
        out.kind = RackTileKind::kBlank;
        return out;
    }
    bool allSpaces = true;
    for (char ch : s)
        if (ch != ' ') {
            allSpaces = false;
            break;
        }
    if (allSpaces) {
        out.kind = RackTileKind::kBlank;
        return out;
    }
    if (s.size() == 1) {
        unsigned char c = (unsigned char)s[0];
        if (std::isalpha(c)) {
            out.kind = RackTileKind::kLetter;
            out.letter = std::tolower(c) - 'a';
        }
    }
    return out;
}

// Converts a whole rack of game strings to the solver's tile
// encoding. Returns false with *badIndex set to the first
// unreadable entry; the caller aborts the arm on it.
inline bool RackTilesForSolver(const std::vector<std::string>& rack,
                               std::vector<int>& out,
                               int* badIndex) {
    out.clear();
    for (size_t i = 0; i < rack.size(); ++i) {
        RackTileClass rc = ClassifyRackTile(rack[i]);
        if (rc.kind == RackTileKind::kInvalid) {
            if (badIndex) *badIndex = (int)i;
            return false;
        }
        out.push_back(rc.kind == RackTileKind::kBlank ? -1
                                                      : rc.letter);
    }
    return true;
}

// The autoplay per-drag safety re-check: a rack slot's freshly
// re-read pixel must sit within maxPx of its plan-time pixel
// (Euclidean) before the drag for that slot may fire.
inline bool PixelDriftOk(double ax, double ay, double bx, double by,
                         double maxPx) {
    double dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy <= maxPx * maxPx;
}

// ---- Played-words verdict check (autoplay verdict fix,
// 4.7.45) ----
// A submitted PlayTilesAction carries one PlayedWord entry per
// word the play formed (the main word plus every cross word),
// and each entry's Score is THAT word's score only —
// device-proven on the 4.7.44 autoplay run: the FIX play's
// main entry read 39 ((4+1+8) x TW) while the game awarded 46
// in total, the missing 7 being the cross words EF 5 + TI 2.
// The play's awarded total is therefore the SUM of all its
// entries' scores, and a verdict may only pass when the
// planned word is among the entries AND the sum equals the
// solver's prediction (which already prices every cross
// word). The check is pure so the host tests pin it down; the
// Android side walks the managed lists and feeds the
// (word, score) pairs in.

struct PlayedWordsCheck {
    bool found = false;  // the planned word is among the entries
    int sum = 0;         // sum of ALL entries' scores
    int entries = 0;     // number of PlayedWord entries
};

inline bool FoldEqStr(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}

inline PlayedWordsCheck CheckPlayedWords(
    const std::vector<std::pair<std::string, int>>& words,
    const std::string& planned) {
    PlayedWordsCheck R;
    R.entries = (int)words.size();
    for (const auto& w : words) {
        R.sum += w.second;
        if (!R.found && FoldEqStr(w.first, planned)) R.found = true;
    }
    return R;
}

// ---- Placement drag-speed ladder (speedtest, 4.7.45) ----
// Pure bookkeeping for the speedtest experiment's ladder over
// the placement drag gesture's MOVE interval. Brandon's
// direction (2026-11-30): test drag speed rates one after the
// other, in increments of 5 ms, until the word can no longer
// be placed — detect the floor. The 50 ms interval is already
// device-proven (the 4.7.34 calibration + the 4.7.44 autoplay
// run), so the ladder probes BELOW it: 45, 40, ..., 5 ms, one
// rate per turn of one game (bot turns intervene). The
// gesture's other parameters (18 MOVEs, the 250 ms pre-UP
// hold) never change — the interval is the only variable.
//   * a PASS (the planned word submitted, summed awarded
//     score == prediction) advances to the next faster rate;
//   * a pass at 5 ms ends the ladder: floor <= 5;
//   * the FIRST fail ends the ladder (no confirmation
//     attempt — unlike wffull, a failed rate here leaves the
//     tiles on the board to be recalled, and re-firing the
//     same rate would test the recall, not the speed);
//   * lastPass starts at the proven 50 ms, so a fail at 45
//     reports floor lastPass=50 failedAt=45;
//   * at most kSteps turns ever play (one per rate).

struct SpeedLadder {
    static constexpr int kSteps = 9;
    static constexpr int kProvenMs = 50;

    static constexpr int RateAt(int i) {
        return i == 0   ? 45
               : i == 1 ? 40
               : i == 2 ? 35
               : i == 3 ? 30
               : i == 4 ? 25
               : i == 5 ? 20
               : i == 6 ? 15
               : i == 7 ? 10
               : i == 8 ? 5
                        : -1;
    }

    int step = 0;   // index of the rate under test
    int turns = 0;  // ladder turns actually played
    int lastPassMs = kProvenMs;  // fastest rate proven to pass
    bool done = false;
    bool allPassed = false;  // ended by a pass at 5 ms

    // Rate of the next turn, or -1 when the ladder is done.
    int CurrentMs() const { return done ? -1 : RateAt(step); }

    // Records that a ladder turn is about to play at
    // CurrentMs(). Returns false when no turn may play
    // (ladder done, or the kSteps cap already spent).
    bool NoteTurn() {
        if (done || turns >= kSteps) {
            done = true;
            return false;
        }
        ++turns;
        return true;
    }

    // Feeds a PASS at the current rate. Returns true when
    // the ladder is finished (the 5 ms pass).
    bool NotePass() {
        if (done) return true;
        lastPassMs = RateAt(step);
        if (step == kSteps - 1) {
            allPassed = true;
            done = true;
            return true;
        }
        ++step;
        return false;
    }

    // Feeds a FAIL at the current rate: the ladder ends
    // with the floor at lastPassMs.
    bool NoteFail() {
        done = true;
        return true;
    }

    // The rate that failed (valid after NoteFail).
    int FailedAtMs() const { return RateAt(step); }
};

// ---- Drop-target candidate selection (dragtest / rackprobe,
// 4.7.33) ----
// One collected TileDropTarget candidate: its managed
// targetType / targetIndex fields. The rack routes collect
// candidates in route order (route 1 first; within route 2 the
// VM's rack array before the rack grid's list), so a plain
// first-match pick over the combined list yields the route
// precedence the callers want.

struct DropTargetCand {
    int type = -999;   // TileDropTarget.targetType
    int index = -999;  // TileDropTarget.targetIndex
};

// Position in `cands` of the first candidate at or after
// `startAt` whose targetIndex equals `wantIndex` (rack tile 0
// is wantIndex 0). -1 when there is none. A caller whose pick
// turns out unusable (world position unreadable, projection
// off-screen) retries with startAt = pick + 1 to walk the
// remaining same-index candidates in order.
inline int PickDropTargetByIndex(const DropTargetCand* cands,
                                 int count, int wantIndex,
                                 int startAt) {
    if (!cands || count <= 0) return -1;
    if (startAt < 0) startAt = 0;
    for (int i = startAt; i < count; ++i)
        if (cands[i].index == wantIndex) return i;
    return -1;
}

// ---- WordFind board grid geometry (worddrag, 4.7.35) ----
// The WordFind board is flat UI, not a 3D scene: the tile
// models are pure data (no Transform/RectTransform anywhere
// on WordFindTileModel, and the VMs that are MonoBehaviours
// are not reachable from any service by fields), so there is
// no live transform to read. The board is instead a FIXED
// affine grid over the surface — the same fixed-mapping
// approach as the Tumbler canvas, with parameters measured
// from the 13 usable device screenshots of the 2026-11-30
// worddrop round (shot-worddrop-*.png, 945x2048):
//   x = -71.49 + 180.92 * col   (max fit residual 0.45 px)
//   y = 855.57 + 180.73 * row   (max fit residual 1.81 px)
// Per-cell centres were stable to <= 3.5 px shot-to-shot
// across different boards, on a ~181 px pitch (~165 px tile
// face). Expressed as fractions of the surface so the mapping
// scales with the live surface size the experiment logs:
//   fx(col) = kWfFx0 + kWfFxPitch * col
//   fy(row) = kWfFy0 + kWfFyPitch * row
// The parcel index is row * 7 + col, row 0 at the top
// (device-proven in the worddrop round: parcel premiums
// DL@16 / TL@18 / TL@30 / DL@32 matched the screenshot
// tile-for-tile). Only the rows/cols 1..5 cross is rendered;
// the affine covers the full 7x7 regardless.

inline constexpr double kWfFx0 = -0.075647;     // -71.486 / 945
inline constexpr double kWfFxPitch = 0.191444;  // 180.915 / 945
inline constexpr double kWfFy0 = 0.417757;      // 855.567 / 2048
inline constexpr double kWfFyPitch = 0.088247;  // 180.730 / 2048

inline void WordFindTilePixel(int index, int surfaceW,
                              int surfaceH, double& outPx,
                              double& outPy) {
    int col = index % 7, row = index / 7;
    outPx = surfaceW * (kWfFx0 + kWfFxPitch * (double)col);
    outPy = surfaceH * (kWfFy0 + kWfFyPitch * (double)row);
}

// Fills outXY with 2 * count doubles: the centre pixel of
// each path tile, in path order. Returns count, or -1 on a
// degenerate request (null buffers, fewer than 2 tiles, an
// index outside the 7x7 board, or a non-positive surface).
inline int WordDragPathPoints(const int* indices, int count,
                              int surfaceW, int surfaceH,
                              double* outXY) {
    if (!indices || !outXY || count < 2) return -1;
    if (surfaceW <= 0 || surfaceH <= 0) return -1;
    for (int i = 0; i < count; ++i) {
        if (indices[i] < 0 || indices[i] >= 49) return -1;
        WordFindTilePixel(indices[i], surfaceW, surfaceH,
                          outXY[2 * i], outXY[2 * i + 1]);
    }
    return count;
}

// ---- WordFind scene-tree descent budget (wfprobe v3, 4.7.38) ----
// Pure bookkeeping for the wfprobe's Transform hierarchy descent:
// the walk itself (Transform.get_child / Component.GetComponent
// invocations on the lab thread) lives in lab_main.cpp, but the
// bounds that keep it finite live here so they are host-testable.
// The descent is iterative with an explicit stack; a node is
// admitted only while both the depth cap and the visited-node
// cap hold. The first kShapeLogNodes visited nodes also earn a
// shape line (depth + child count) in the probe log, so the
// tree's shape is reconstructable without logging every node.

struct WfWalkBudget {
    static constexpr int kMaxDepth = 6;
    static constexpr int kMaxNodes = 512;
    static constexpr int kShapeLogNodes = 12;

    int visited = 0;

    // True when a node at `depth` may still be visited.
    bool Admit(int depth) const {
        return depth >= 0 && depth <= kMaxDepth &&
               visited < kMaxNodes;
    }

    // Records one visited node; returns true when this node is
    // inside the shape-log prefix.
    bool Visit() {
        ++visited;
        return visited <= kShapeLogNodes;
    }
};

// ---- Live dictionary check (autoplay, 4.7.48) ----
// The 4.7.47 device run placed LOOBY — a word present in
// every shipped wordlist — and the game's local validation
// kept SubmitAvailable at 0. Our lists are byte-identical
// decodes of the game's SHIPPED dictionary bundles, but the
// bundle system can hold a DOWNLOADED revision on the
// device that differs from the APK snapshot. The live
// check therefore reads the dictionary the game actually
// LOADED for the session (BoardModel.GameDictionary ->
// DictionaryManager -> DictionaryRepository -> the Dawg's
// node array) and tests every planned move against THOSE
// nodes before any drag.
//
// The node array is the game's own packed DAWG format —
// the same bytes tools/dict/decode_dawg.py decodes:
//   letter = bits 0-4, flags = bits 5-7 (bit 5 = last
//   sibling, bit 7 = end of word), child head = bits 8-31;
//   a child of 0 or 0xFFFFFF means no children. The walk
//   below mirrors the game's own Dawg.HasWord ->
//   HasPrefix(word, requiresComplete=true) ->
//   EdgeCharOf(listHead, letter, wordEnd), whose behaviour
//   was read from the shipped libil2cpp.so bodies:
//     * each letter step scans the sibling list from the
//       current head and takes the FIRST node whose letter
//       matches (EdgeCharOf with wordEnd=false);
//     * the FINAL letter requires a matching node with the
//       end-of-word flag — EdgeCharOf(wordEnd=true) keeps
//       scanning past a same-letter node without the flag
//       (in this packed format sibling letters are unique,
//       so in practice the first match decides);
//     * after a non-final letter, a child head of 0 means
//       "not a word" (HasPrefix's explicit cbz check); the
//       decoder's 0xFFFFFF sentinel is honoured the same
//       way. Letter lookup goes through the Dawg's Locale
//       alphabet, which for the English lists is a-z; the
//       walk folds case like the decoder's word lists.
// The Android side caches the node array once per session;
// everything here is a pure function over that array.

// Number of nodes in the dictionary bundles shipped in the
// APK (from the .bin headers; the host tests re-check them
// against the real files), keyed by GameLocale value. -1
// for a locale with no shipped table entry.
inline int ShippedDawgNumNodes(int locale) {
    switch (locale) {
        case 10: return 244887;  // en_naspa
        case 2: return 343506;   // en_gb
        case 1: return 206629;   // en_us
        default: return -1;
    }
}

inline int LiveDawgLetter(uint32_t n) { return (int)(n & 31u); }
inline bool LiveDawgLastChild(uint32_t n) {
    return ((n >> 5) & 1u) != 0;
}
inline bool LiveDawgEndOfWord(uint32_t n) {
    return ((n >> 5) & 4u) != 0;
}
inline uint32_t LiveDawgChild(uint32_t n) { return n >> 8; }
inline constexpr uint32_t kLiveDawgNoList = 0xFFFFFFu;

// Is `word` (len chars, any case) a complete word in the
// packed node array? Mirrors the game's HasWord exactly
// (see the section comment). A null array, an empty word,
// or any character outside a-z answers false.
inline bool LiveDawgContains(const uint32_t* nodes, size_t count,
                             const char* word, size_t len) {
    if (!nodes || count == 0 || !word || len == 0) return false;
    uint32_t head = 0;  // the root sibling list starts at 0
    for (size_t i = 0; i < len; ++i) {
        char ch = word[i];
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
        if (ch < 'a' || ch > 'z') return false;
        const int want = ch - 'a';
        const bool finalLetter = (i + 1 == len);
        uint32_t edge = 0;
        bool found = false;
        for (uint32_t j = head;;) {
            if (j >= count) return false;
            const uint32_t n = nodes[j];
            if (LiveDawgLetter(n) == want) {
                if (!finalLetter || LiveDawgEndOfWord(n)) {
                    edge = j;
                    found = true;
                    break;
                }
                // Final letter without the end-of-word flag:
                // the game keeps scanning the sibling list.
            }
            if (LiveDawgLastChild(n)) break;
            ++j;
        }
        if (!found) return false;
        if (finalLetter) return true;
        const uint32_t child = LiveDawgChild(nodes[edge]);
        if (child == 0 || child == kLiveDawgNoList) return false;
        head = child;
    }
    return false;  // unreachable: the final letter returns above
}

inline bool LiveDawgContains(const uint32_t* nodes, size_t count,
                             const std::string& word) {
    return LiveDawgContains(nodes, count, word.data(), word.size());
}

// The cross words a placement forms: for every tile the
// move PLACES (board cell empty in boardLetter), the
// perpendicular run through that cell — board letters plus
// the placed letter — when its length is >= 2. boardLetter
// is the solver's board encoding (letter index 0-25, -1 =
// empty), row-major W x H; word/row/col/down are the
// move's own coordinates in the same frame. Two placed
// tiles of one move are collinear along the word, so a
// perpendicular run never contains another placed tile.
inline std::vector<std::string> MoveCrossWords(const int* boardLetter,
                                               int W, int H,
                                               const std::string& word,
                                               int row, int col,
                                               bool down) {
    std::vector<std::string> out;
    if (!boardLetter || W <= 0 || H <= 0) return out;
    for (size_t i = 0; i < word.size(); ++i) {
        const int r = row + (down ? (int)i : 0);
        const int c = col + (down ? 0 : (int)i);
        if (r < 0 || r >= H || c < 0 || c >= W) continue;
        if (boardLetter[r * W + c] >= 0) continue;  // not placed
        char pc = word[i];
        if (pc >= 'a' && pc <= 'z') pc = (char)(pc - 'a' + 'A');
        const int dr = down ? 0 : 1, dc = down ? 1 : 0;
        int r0 = r, c0 = c;
        for (;;) {
            const int pr = r0 - dr, pc2 = c0 - dc;
            if (pr < 0 || pc2 < 0 || pr >= H || pc2 >= W ||
                boardLetter[pr * W + pc2] < 0)
                break;
            r0 = pr;
            c0 = pc2;
        }
        std::string w;
        for (int rr = r0, cc = c0; rr < H && cc < W;
             rr += dr, cc += dc) {
            if (rr == r && cc == c) {
                w += pc;
                continue;
            }
            const int li = boardLetter[rr * W + cc];
            if (li < 0 || li > 25) break;
            w += (char)('A' + li);
        }
        if (w.size() >= 2) out.push_back(w);
    }
    return out;
}

// One candidate move tested against the live dictionary:
// the main word's membership, every cross word with its
// own membership, and the combined verdict the autoplay
// walk acts on.
struct LiveMoveCheck {
    bool mainMember = false;
    std::vector<std::pair<std::string, bool>> crosses;
    bool AllMember() const {
        if (!mainMember) return false;
        for (const auto& c : crosses)
            if (!c.second) return false;
        return true;
    }
    // The crosses field of the livecheck log line:
    // "EL:1,QO:0" — or "-" when the move forms no cross.
    std::string CrossesLog() const {
        if (crosses.empty()) return "-";
        std::string s;
        for (size_t i = 0; i < crosses.size(); ++i) {
            if (i) s += ',';
            s += crosses[i].first;
            s += ':';
            s += crosses[i].second ? '1' : '0';
        }
        return s;
    }
};

inline LiveMoveCheck CheckMoveAgainstLiveDawg(
    const uint32_t* nodes, size_t count, const int* boardLetter,
    int W, int H, const std::string& word, int row, int col,
    bool down) {
    LiveMoveCheck chk;
    chk.mainMember = LiveDawgContains(nodes, count, word);
    for (const std::string& cw :
         MoveCrossWords(boardLetter, W, H, word, row, col, down))
        chk.crosses.push_back(
            {cw, LiveDawgContains(nodes, count, cw)});
    return chk;
}

// The move-filter walk: the index of the first check that
// passes the live dictionary, or -1 when the whole ranked
// list fails (the caller then ends the arm).
inline int SelectLiveCheckedMove(
    const std::vector<LiveMoveCheck>& checks) {
    for (size_t i = 0; i < checks.size(); ++i)
        if (checks[i].AllMember()) return (int)i;
    return -1;
}

// ---- WordFind full-run cadence ladder (wffull, 4.7.41) ----
// Pure bookkeeping for the wffull experiment's drag-speed
// ladder: the cadence sequence and the stop rules, factored
// out of lab_main.cpp so the one-shot device run's decision
// logic is host-tested. Word Drop arena entries cost gems,
// so the ladder runs exactly once, inside a single round,
// and must terminate predictably:
//   * cadences run slow -> fast: 100, 66, 50, 33, 25, 17 ms;
//   * a pass (the whole target word was submitted) advances
//     to the next cadence; a pass at 17 ms ends the ladder
//     (the floor is at or below the fastest cadence probed);
//   * a fail earns exactly ONE confirmation attempt at the
//     SAME cadence; a confirmed fail ends the ladder with
//     the floor at the last passing cadence (or none);
//   * a confirmation that passes counts as a pass at that
//     cadence and the ladder advances;
//   * at most kMaxAttempts drag attempts fire in total —
//     the budget ends the ladder wherever it stands.

struct WfLadder {
    static constexpr int kMaxAttempts = 8;
    static constexpr int kSteps = 6;

    // The cadence (ms per drag step) at ladder step i, or
    // -1 outside the ladder.
    static constexpr int CadenceAt(int i) {
        return i == 0   ? 100
               : i == 1 ? 66
               : i == 2 ? 50
               : i == 3 ? 33
               : i == 4 ? 25
               : i == 5 ? 17
                        : -1;
    }

    int step = 0;             // current ladder step
    int attempts = 0;         // drag attempts actually fired
    int lastPassMs = -1;      // cadence of the latest pass; -1 = none yet
    bool confirming = false;  // the next attempt is a confirmation
    bool done = false;
    bool floorAtFastest = false;  // ended by a pass at 17 ms

    // Cadence of the next attempt, or -1 when the ladder
    // is done.
    int CurrentMs() const { return done ? -1 : CadenceAt(step); }

    // Records that an attempt at CurrentMs() is about to
    // fire. Returns false when no attempt may fire (ladder
    // done or budget spent) — the caller must not fire then.
    bool NoteFired() {
        if (done || attempts >= kMaxAttempts) {
            done = true;
            return false;
        }
        ++attempts;
        return true;
    }

    // Feeds one fired attempt's verdict (fullWord = the
    // whole target word was submitted). Returns true when
    // the ladder is finished.
    bool NoteVerdict(bool fullWord) {
        if (done) return true;
        int ms = CadenceAt(step);
        if (fullWord) {
            lastPassMs = ms;
            confirming = false;
            if (ms == CadenceAt(kSteps - 1)) {
                floorAtFastest = true;
                done = true;
                return true;
            }
            ++step;
        } else if (!confirming) {
            confirming = true;  // one confirmation, same cadence
        } else {
            done = true;  // confirmed failure: floor is lastPassMs
            return true;
        }
        if (attempts >= kMaxAttempts) done = true;
        return done;
    }
};

// ---- Adventure block formatting (placement experiment,
// 4.7.42) ----
// Pure string builders for the Adventure data block's list
// fields, factored out so the exact log shapes are
// host-testable. Every builder renders an empty input as
// "<none>", so an empty-but-readable collection is visibly
// different from an unreadable one (the Android side prints
// "<unreadable>" itself when a read fails outright). `cap`
// bounds how many entries are rendered; any remainder is
// summarised as a "+N more" tail so a pathological
// collection cannot flood the experiment log.

inline std::string AdvJoinInts(const std::vector<int>& v,
                               size_t cap) {
    if (v.empty()) return "<none>";
    std::string out;
    size_t n = v.size() < cap ? v.size() : cap;
    for (size_t i = 0; i < n; ++i) {
        if (i) out += ",";
        out += std::to_string(v[i]);
    }
    if (v.size() > n)
        out += ",...(+" + std::to_string(v.size() - n) + " more)";
    return out;
}

inline std::string AdvJoinPairs(
    const std::vector<std::pair<int, int>>& v, size_t cap) {
    if (v.empty()) return "<none>";
    std::string out;
    size_t n = v.size() < cap ? v.size() : cap;
    for (size_t i = 0; i < n; ++i) {
        if (i) out += " ";
        out += std::to_string(v[i].first);
        out += ":";
        out += std::to_string(v[i].second);
    }
    if (v.size() > n)
        out += " ...(+" + std::to_string(v.size() - n) + " more)";
    return out;
}

// Fixed 4-decimal rendering with trailing zeros trimmed
// ("1.5000" -> "1.5", "2.0000" -> "2"), so a ScoreScalar of
// exactly 1 reads as "1" in the log.
inline std::string AdvFloatStr(float f) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4f", (double)f);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    return s;
}

// ---- Square template specials (placement experiment,
// 4.7.43) ----
// Renders the per-square SquareTemplate census of the client
// SquareModels as ONE log line body:
//   gen=[...] flying=[...] golden=[...] advPremium=[...]
//   random=[...] finish=[...] other={<tmpl>:[...]}
// Input is (board index, template value) pairs in any order;
// indexes render ascending inside each group. The named
// groups are the special squares the rebuild must know about
// (SquareTemplate: Generator=2, Flying=3, GoldenTile=4,
// AdventuresPremium=5, RandomPremiumSquare=7, FinishLine=8).
// Default=0 and Premium=1 are the bulk of every board and are
// omitted; any other value (AdventuresDefault=6, Invalid=9,
// or a value a future game build adds) is grouped under
// other= by value, groups in ascending template order. An
// empty group renders as empty brackets, so a board with no
// specials is visibly all-empty rather than missing.

inline std::string FormatSpecialSquares(
    const std::vector<std::pair<int, int>>& squares) {
    std::vector<std::pair<int, int>> sorted = squares;
    std::sort(sorted.begin(), sorted.end(),
              [](const std::pair<int, int>& a,
                 const std::pair<int, int>& b) {
                  return a.first < b.first;
              });
    std::vector<int> gen, flying, golden, advPremium, random,
        finish;
    std::map<int, std::vector<int>> other;
    for (const auto& sq : sorted) {
        switch (sq.second) {
            case 0:  // Default — bulk, omitted
            case 1:  // Premium — bulk, omitted
                break;
            case 2: gen.push_back(sq.first); break;
            case 3: flying.push_back(sq.first); break;
            case 4: golden.push_back(sq.first); break;
            case 5: advPremium.push_back(sq.first); break;
            case 7: random.push_back(sq.first); break;
            case 8: finish.push_back(sq.first); break;
            default: other[sq.second].push_back(sq.first); break;
        }
    }
    auto join = [](const std::vector<int>& v) {
        std::string s;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) s += ",";
            s += std::to_string(v[i]);
        }
        return s;
    };
    std::string out = "gen=[" + join(gen) + "] flying=[" +
                      join(flying) + "] golden=[" +
                      join(golden) + "] advPremium=[" +
                      join(advPremium) + "] random=[" +
                      join(random) + "] finish=[" + join(finish) +
                      "] other={";
    bool firstOther = true;
    for (const auto& kv : other) {
        if (!firstOther) out += " ";
        firstOther = false;
        out += std::to_string(kv.first);
        out += ":[";
        out += join(kv.second);
        out += "]";
    }
    out += "}";
    return out;
}

}  // namespace lab
