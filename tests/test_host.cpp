// Host tests for the CLEAN lab's pure logic (lab_core.hpp):
// the remote experiment config parser, the screenshot ShotGate,
// the screenshot filename convention, and the SettleGate that
// keeps captures from firing mid-transition.
//
// Build & run (host, no Android deps):
//   g++ -std=c++17 -I ../src test_lab_host.cpp -o /tmp/test_lab_host
//   /tmp/test_lab_host

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../core/core.hpp"
#include "../solvers/solver.hpp"
#include "../solvers/daily_puzzle.hpp"
#include "../model/model.hpp"

static int failures = 0;
static int passes = 0;
#define CHECK(cond, name)                                  \
    do {                                                   \
        if (cond) {                                        \
            std::printf("PASS: %s\n", name);               \
            ++passes;                                      \
        } else {                                           \
            std::printf("FAIL: %s\n", name);               \
            ++failures;                                    \
        }                                                  \
    } while (0)

static void TestParser() {
    using namespace lab;
    std::string id;

    CHECK(ParseExperimentConfig("{\"active\": \"census\"}", id) ==
                  ConfigParse::kArmed &&
              id == "census",
          "parser: census armed");
    CHECK(ParseExperimentConfig("{\"active\": \"worddrop\"}", id) ==
                  ConfigParse::kArmed &&
              id == "worddrop",
          "parser: worddrop armed");
    CHECK(ParseExperimentConfig("{\"active\": \"placement\"}", id) ==
                  ConfigParse::kArmed &&
              id == "placement",
          "parser: placement armed");
    CHECK(ParseExperimentConfig("{\"active\": \"dailypuzzle\"}", id) ==
                  ConfigParse::kArmed &&
              id == "dailypuzzle",
          "parser: dailypuzzle armed");
    CHECK(ParseExperimentConfig("{\"active\": \"taptest\"}", id) ==
                  ConfigParse::kArmed &&
              id == "taptest",
          "parser: taptest armed");
    CHECK(ParseExperimentConfig("{\"active\": \"submittest\"}", id) ==
                  ConfigParse::kArmed &&
              id == "submittest",
          "parser: submittest armed");
    CHECK(ParseExperimentConfig("{\"active\": \"dragtest\"}", id) ==
                  ConfigParse::kArmed &&
              id == "dragtest",
          "parser: dragtest armed");
    CHECK(ParseExperimentConfig("{\"active\": \"rackprobe\"}", id) ==
                  ConfigParse::kArmed &&
              id == "rackprobe",
          "parser: rackprobe armed");
    CHECK(ParseExperimentConfig("{\"active\": \"worddrag\"}", id) ==
                  ConfigParse::kArmed &&
              id == "worddrag",
          "parser: worddrag armed");
    CHECK(ParseExperimentConfig("{\"active\": \"wfprobe\"}", id) ==
                  ConfigParse::kArmed &&
              id == "wfprobe",
          "parser: wfprobe armed");
    CHECK(ParseExperimentConfig("{\"active\": \"wffull\"}", id) ==
                  ConfigParse::kArmed &&
              id == "wffull",
          "parser: wffull armed");
    CHECK(ParseExperimentConfig("{\"active\": \"none\"}", id) ==
                  ConfigParse::kNone &&
              id == "none",
          "parser: explicit none");
    CHECK(ParseExperimentConfig("{\"active\": \"tumbler\"}", id) ==
                  ConfigParse::kNone &&
              id == "none",
          "parser: unknown id -> none");
    CHECK(ParseExperimentConfig("{\"active\": \"Census\"}", id) ==
                  ConfigParse::kNone,
          "parser: ids are case-sensitive");
    CHECK(ParseExperimentConfig("{}", id) == ConfigParse::kNone,
          "parser: missing active field -> none");
    CHECK(ParseExperimentConfig("{\"active\": 3}", id) ==
                  ConfigParse::kNone,
          "parser: non-string active -> none");
    CHECK(ParseExperimentConfig("{\"active\": \"\"}", id) ==
                  ConfigParse::kNone,
          "parser: empty active -> none");
    CHECK(ParseExperimentConfig("not json", id) ==
                  ConfigParse::kMalformed,
          "parser: garbage body malformed");
    CHECK(ParseExperimentConfig("", id) == ConfigParse::kMalformed,
          "parser: empty body malformed");
    CHECK(ParseExperimentConfig("[\"census\"]", id) ==
                  ConfigParse::kMalformed,
          "parser: non-object root malformed");
    CHECK(ParseExperimentConfig(
              "  { \"active\" : \"census\" , \"extra\": 1 }  ", id) ==
                  ConfigParse::kArmed &&
              id == "census",
          "parser: whitespace + extra fields tolerated");
}

static bool SwitchDefaults(const lab::LabSwitches& sw) {
    return sw.inputHook == lab::InputHookMode::kPatch &&
           sw.tickMarkers && sw.heartbeat;
}

static void TestSwitches() {
    using namespace lab;
    // Defaults: the 4.7.27 diagnostic switches must reproduce
    // 4.7.25 behaviour when the config says nothing about them.
    CHECK(SwitchDefaults(ParseLabSwitches("{\"active\": \"dailypuzzle\"}")),
          "switches: no switch fields -> defaults");
    CHECK(SwitchDefaults(ParseLabSwitches("{}")),
          "switches: empty object -> defaults");
    CHECK(SwitchDefaults(ParseLabSwitches("not json")),
          "switches: malformed body -> defaults");
    CHECK(SwitchDefaults(ParseLabSwitches("")),
          "switches: empty body -> defaults");
    CHECK(SwitchDefaults(ParseLabSwitches("[\"inputhook\"]")),
          "switches: non-object root -> defaults");

    LabSwitches off = ParseLabSwitches("{\"inputhook\": \"off\"}");
    CHECK(off.inputHook == InputHookMode::kOff && off.tickMarkers &&
              off.heartbeat,
          "switches: inputhook=off parsed, others default");
    LabSwitches logonly =
        ParseLabSwitches("{\"inputhook\": \"logonly\"}");
    CHECK(logonly.inputHook == InputHookMode::kLogOnly,
          "switches: inputhook=logonly parsed");
    LabSwitches patch = ParseLabSwitches("{\"inputhook\": \"patch\"}");
    CHECK(patch.inputHook == InputHookMode::kPatch,
          "switches: inputhook=patch parsed");
    CHECK(ParseLabSwitches("{\"inputhook\": \"banana\"}").inputHook ==
              InputHookMode::kPatch,
          "switches: unknown inputhook value -> default patch");
    CHECK(ParseLabSwitches("{\"inputhook\": \"OFF\"}").inputHook ==
              InputHookMode::kPatch,
          "switches: inputhook value is case-sensitive");
    CHECK(ParseLabSwitches("{\"inputhook\": 3}").inputHook ==
              InputHookMode::kPatch,
          "switches: non-string inputhook -> default patch");

    CHECK(!ParseLabSwitches("{\"tickmarkers\": \"off\"}").tickMarkers,
          "switches: tickmarkers=off parsed");
    CHECK(ParseLabSwitches("{\"tickmarkers\": \"on\"}").tickMarkers,
          "switches: tickmarkers=on parsed");
    CHECK(ParseLabSwitches("{\"tickmarkers\": \"banana\"}").tickMarkers,
          "switches: unknown tickmarkers value -> default on");
    CHECK(!ParseLabSwitches("{\"heartbeat\": \"off\"}").heartbeat,
          "switches: heartbeat=off parsed");
    CHECK(ParseLabSwitches("{\"heartbeat\": \"on\"}").heartbeat,
          "switches: heartbeat=on parsed");
    CHECK(ParseLabSwitches("{\"heartbeat\": 0}").heartbeat,
          "switches: non-string heartbeat -> default on");

    LabSwitches all = ParseLabSwitches(
        "{\"active\": \"taptest\", \"inputhook\": \"logonly\", "
        "\"tickmarkers\": \"off\", \"heartbeat\": \"off\"}");
    CHECK(all.inputHook == InputHookMode::kLogOnly &&
              !all.tickMarkers && !all.heartbeat,
          "switches: all three fields together");
    std::string id;
    CHECK(ParseExperimentConfig(
              "{\"active\": \"taptest\", \"inputhook\": \"logonly\"}",
              id) == ConfigParse::kArmed &&
              id == "taptest",
          "switches: arm parser ignores switch fields");

    CHECK(std::string(InputHookModeName(InputHookMode::kOff)) ==
              "off" &&
              std::string(InputHookModeName(
                  InputHookMode::kLogOnly)) == "logonly" &&
              std::string(InputHookModeName(
                  InputHookMode::kPatch)) == "patch",
          "switches: mode names round-trip the config values");
}

static void TestMapsParsing() {
    using namespace lab;
    MapsEntry e;
    const std::string line =
        "747c000000-747c021000 rw-p 00000000 00:00 0";
    CHECK(ParseMapsLine(line, e) && e.ok && e.perms == "rw-p" &&
              e.start == 0x747c000000UL && e.end == 0x747c021000UL,
          "maps: line parses (range + perms)");
    CHECK(MapsLineContains(line, 0x747c000000UL, e),
          "maps: range start is contained");
    CHECK(MapsLineContains(line, 0x747c020fffUL, e),
          "maps: last byte is contained");
    CHECK(!MapsLineContains(line, 0x747c021000UL, e),
          "maps: range end is exclusive");
    CHECK(!MapsLineContains(line, 0x747bffffffUL, e),
          "maps: below range not contained");
    CHECK(!ParseMapsLine("garbage", e),
          "maps: garbage line rejected");
    CHECK(ProtFromPerms("rw-p") == 3, "maps: rw- -> PROT_READ|WRITE");
    CHECK(ProtFromPerms("r--p") == 1, "maps: r-- -> PROT_READ");
    CHECK(ProtFromPerms("rwxp") == 7, "maps: rwx -> READ|WRITE|EXEC");
    CHECK(ProtFromPerms("---p") == 0, "maps: --- -> no prot bits");
    CHECK(ProtFromPerms("") == 0, "maps: empty perms -> no prot bits");
}

static void TestShotGate() {
    using namespace lab;
    ShotGate g;
    CHECK(g.TryBegin(10000), "gate: first event allowed");
    CHECK(!g.TryBegin(10000), "gate: immediate second blocked");
    CHECK(!g.TryBegin(11999), "gate: 1999 ms later still blocked");
    CHECK(g.TryBegin(12000), "gate: exactly 2000 ms later allowed");
    CHECK(g.sessionCount == 2, "gate: session count tracks events");

    ShotGate cap;
    bool allOk = true;
    for (int i = 0; i < ShotGate::kMaxPerSession; ++i)
        allOk = cap.TryBegin(100000 + (int64_t)i * 2000) && allOk;
    CHECK(allOk, "gate: 60 events allowed at cadence");
    CHECK(!cap.TryBegin(100000 + 60LL * 2000),
          "gate: 61st event blocked by session cap");

    ShotGate latched;
    CHECK(latched.TryBegin(0), "gate: latch setup event allowed");
    latched.disabled = true;
    CHECK(!latched.TryBegin(100000), "gate: failure latch blocks");
    latched.ResetSession();
    CHECK(latched.TryBegin(100000),
          "gate: session reset clears the latch");
    CHECK(latched.sessionCount == 1,
          "gate: session reset restarts the count");
}

static void TestShotNames() {
    using namespace lab;
    CHECK(ShotBaseName("census", "20261130", "101232", 1) ==
              "shot-census-20261130-101232-001",
          "names: base name format");
    CHECK(ShotFileName("shot-census-20261130-101232-001") ==
              "shot-census-20261130-101232-001.png",
          "names: file name is base + .png (clean only, no -menu)");
    CHECK(ShotBaseName("dailypuzzle", "20261201", "235959", 60) ==
              "shot-dailypuzzle-20261201-235959-060",
          "names: seq zero-padded to 3");
}

static void TestSettleGate() {
    using namespace lab;
    SettleGate s;
    CHECK(!s.Due(100000), "settle: no signature -> never due");
    s.Observe("sigA", 1000);
    CHECK(!s.Due(1000), "settle: not due at the change itself");
    CHECK(!s.Due(3499), "settle: not due at +2499 ms");
    CHECK(s.Due(3500), "settle: due at +2500 ms (stable, delay met)");
    s.MarkFired();
    CHECK(!s.Due(10000), "settle: fired signature does not re-fire");

    SettleGate rearm;
    rearm.Observe("sigA", 0);
    rearm.Observe("sigB", 2000);  // change before A became due
    CHECK(!rearm.Due(4499), "settle: re-armed sig not due at +2499");
    CHECK(rearm.Due(4500), "settle: re-armed sig due at +2500");

    SettleGate stable;
    stable.Observe("sigA", 0);
    stable.Observe("sigA", 2000);  // same sig: clocks must NOT reset
    CHECK(stable.Due(2500),
          "settle: re-observing the same sig keeps the clocks");

    SettleGate reset;
    reset.Observe("sigA", 0);
    reset.Reset();
    CHECK(!reset.Due(100000), "settle: reset clears the signature");
    reset.Observe("sigB", 5000);
    CHECK(reset.Due(7500), "settle: gate works after reset");
}

static void TestDwellGate() {
    using namespace lab;
    DwellGate d;
    CHECK(!d.Ready(100000, 3000), "dwell: no key -> never ready");
    d.Observe("roundA", 1000);
    CHECK(!d.Ready(3999, 3000), "dwell: not ready at +2999 ms");
    CHECK(d.Ready(4000, 3000), "dwell: ready at exactly +3000 ms");
    d.Observe("roundA", 5000);  // same key: clock must NOT restart
    CHECK(d.Ready(5000, 3000), "dwell: same key keeps the clock");
    d.Observe("roundB", 5000);  // change restarts
    CHECK(!d.Ready(7999, 3000), "dwell: changed key restarts clock");
    CHECK(d.Ready(8000, 3000), "dwell: changed key ready at +3000");
    d.Reset();
    CHECK(!d.Ready(100000, 3000), "dwell: reset clears the key");
}

static void TestStableSigGate() {
    using namespace lab;
    StableSigGate g;
    CHECK(!g.Ready(100000, 3000), "settle: no signature -> never ready");
    g.Observe("ABCDEFGH", 1000);
    CHECK(!g.Ready(3999, 3000), "settle: not ready at +2999 ms");
    CHECK(g.Ready(4000, 3000), "settle: ready at exactly +3000 ms");
    g.Observe("ABCDEFGH", 5000);  // same sig: clock must NOT restart
    CHECK(g.Ready(5000, 3000), "settle: same signature keeps the clock");
    g.Observe("ABCDEFGI", 5000);  // one letter changes: restart
    CHECK(!g.Ready(7999, 3000), "settle: changed signature restarts clock");
    CHECK(g.Ready(8000, 3000), "settle: changed signature ready at +3000");
    g.Observe("", 9000);  // empty signature never settles
    CHECK(!g.Ready(100000, 3000), "settle: empty signature -> never ready");
    g.Reset();
    CHECK(!g.Ready(100000, 3000), "settle: reset clears the signature");
}

static bool Near(double a, double b) {
    double d = a - b;
    return d < 0.001 && d > -0.001;
}

static bool NearTol(double a, double b, double tol) {
    double d = a - b;
    return d < tol && d > -tol;
}

static void TestTapGeometry() {
    using namespace lab;
    // Reel centres are -286.25 + 114.75*i (device-proven pitch
    // and first centre); no extrapolated fallback exists.
    CHECK(Near(TumblerReelCentreX(0), -286.25),
          "geom: reel 0 centre");
    CHECK(Near(TumblerReelCentreX(1), -171.5),
          "geom: reel 1 centre");
    CHECK(Near(TumblerReelCentreX(2), -56.75),
          "geom: reel 2 centre");
    CHECK(Near(TumblerReelCentreX(5), 287.5),
          "geom: reel 5 centre");
    // Canvas -> pixel mapping on the S25-class surface the
    // calibration was proven on (1080 wide in the downscaled
    // space the product used; here a 1440x3120 raw surface).
    double px = 0, py = 0;
    TumblerCanvasToPixel(-286.25, kTumblerHeadsCentreY, 1440, 3120,
                         px, py);
    double s = 1440.0 / 733.0;
    CHECK(Near(px, 720.0 + s * -286.25), "geom: pixel x mapping");
    CHECK(Near(py, 1560.0 - s * -384.0), "geom: pixel y mapping");
    TumblerCanvasToPixel(0.0, 0.0, 1440, 3120, px, py);
    CHECK(Near(px, 720.0) && Near(py, 1560.0),
          "geom: canvas origin is the surface centre");
    // The taptest's actual target: reel 0's centre on the
    // device surface 1080x2340 must land at (118.1, 1735.6)
    // within a pixel — the centre of the first head tile, not
    // the seam the 4.7.27 fallback hit at (540, 1735.8).
    TumblerCanvasToPixel(TumblerReelCentreX(0),
                         kTumblerHeadsCentreY, 1080, 2340, px, py);
    CHECK(NearTol(px, 118.1, 1.0), "geom: reel 0 pixel x @1080x2340");
    CHECK(NearTol(py, 1735.6, 1.0), "geom: reel 0 pixel y @1080x2340");
}

static void TestTapHeadsReady() {
    using namespace lab;
    CHECK(TumblerTapHeadsReady(6, 6),
          "heads: 6 reels all readable -> ready");
    CHECK(!TumblerTapHeadsReady(6, 5),
          "heads: one unreadable head -> not ready");
    CHECK(!TumblerTapHeadsReady(6, 0),
          "heads: zero readable (the 4.7.27 blind read) -> not ready");
    CHECK(!TumblerTapHeadsReady(0, 0),
          "heads: no reels -> not ready");
    CHECK(!TumblerTapHeadsReady(5, 5),
          "heads: 5-reel board is not the proven board");
    CHECK(!TumblerTapHeadsReady(7, 7),
          "heads: 7-reel board is not the proven board");
}

static void TestDragGeometry() {
    using namespace lab;
    // 15x15, all empty: the centre square itself, (7)*15+7.
    {
        bool occ[225] = {};
        CHECK(NearestEmptyToCentre(occ, 225, 15, 15) == 112,
              "drag: empty 15x15 -> centre square 112");
    }
    // 3x3 with only the centre occupied: the four edge-centres
    // tie at distance 1; the lowest index (1) wins.
    {
        bool occ[9] = {};
        occ[4] = true;
        CHECK(NearestEmptyToCentre(occ, 9, 3, 3) == 1,
              "drag: 3x3 centre occupied -> idx 1 (tie, lowest)");
    }
    // 7x7 with the centre cross occupied: nearest empties are
    // the diagonals at distance^2 2; lowest is (2,2) = 16.
    {
        bool occ[49] = {};
        occ[24] = occ[17] = occ[31] = occ[23] = occ[25] = true;
        CHECK(NearestEmptyToCentre(occ, 49, 7, 7) == 16,
              "drag: 7x7 cross occupied -> idx 16");
    }
    // Fully occupied board: no target.
    {
        bool occ[4] = {true, true, true, true};
        CHECK(NearestEmptyToCentre(occ, 4, 2, 2) == -1,
              "drag: full board -> -1");
    }
    // Even-sized board: centre square is (h/2)*w + w/2 = 10 on
    // a 4x4 (the product highlight's convention).
    {
        bool occ[16] = {};
        CHECK(NearestEmptyToCentre(occ, 16, 4, 4) == 10,
              "drag: empty 4x4 -> centre square 10");
    }
    // Degenerate inputs refuse.
    CHECK(NearestEmptyToCentre(nullptr, 0, 0, 0) == -1,
          "drag: null board -> -1");
    {
        bool occ[9] = {};
        CHECK(NearestEmptyToCentre(occ, 8, 3, 3) == -1,
              "drag: count != w*h -> -1");
    }
    // Drag path interpolation: ends, middle, and clamping.
    double x = 0, y = 0;
    DragStepPoint(100, 200, 300, 600, 0, 10, x, y);
    CHECK(Near(x, 100) && Near(y, 200), "drag: step 0 is the start");
    DragStepPoint(100, 200, 300, 600, 10, 10, x, y);
    CHECK(Near(x, 300) && Near(y, 600),
          "drag: step == steps is the target");
    DragStepPoint(100, 200, 300, 600, 5, 10, x, y);
    CHECK(Near(x, 200) && Near(y, 400), "drag: middle step is halfway");
    DragStepPoint(100, 200, 300, 600, 9, 10, x, y);
    CHECK(Near(x, 280) && Near(y, 560),
          "drag: last MOVE step stops one interval short");
    DragStepPoint(100, 200, 300, 600, 99, 10, x, y);
    CHECK(Near(x, 300) && Near(y, 600),
          "drag: overshoot step clamps to the target");
}

static void TestDropTargetPick() {
    using namespace lab;
    // No candidates at all.
    CHECK(PickDropTargetByIndex(nullptr, 0, 0, 0) == -1,
          "droptarget: null list -> -1");
    // Candidates exist but none carries the wanted index.
    {
        DropTargetCand c[] = {{1, 1}, {1, 2}};
        CHECK(PickDropTargetByIndex(c, 2, 0, 0) == -1,
              "droptarget: no index-0 candidate -> -1");
    }
    // The first index-0 candidate wins.
    {
        DropTargetCand c[] = {{1, 0}, {1, 0}};
        CHECK(PickDropTargetByIndex(c, 2, 0, 0) == 0,
              "droptarget: first index-0 candidate wins");
    }
    // startAt walks past an unusable earlier index-0 pick.
    {
        DropTargetCand c[] = {{1, 0}, {1, 0}};
        CHECK(PickDropTargetByIndex(c, 2, 0, 1) == 1,
              "droptarget: startAt finds the next index-0");
    }
    // startAt at/past the end finds nothing.
    {
        DropTargetCand c[] = {{1, 0}};
        CHECK(PickDropTargetByIndex(c, 1, 0, 1) == -1,
              "droptarget: startAt past end -> -1");
    }
    // A negative startAt clamps to the list start.
    {
        DropTargetCand c[] = {{1, 3}, {1, 0}};
        CHECK(PickDropTargetByIndex(c, 2, 0, -5) == 1,
              "droptarget: negative startAt clamps to 0");
    }
    // The wanted index is a parameter, not hard-wired to 0.
    {
        DropTargetCand c[] = {{2, 57}, {1, 3}, {2, 58}};
        CHECK(PickDropTargetByIndex(c, 3, 3, 0) == 1,
              "droptarget: non-zero wanted index honoured");
    }
    // Index 0 behind board targets and other rack slots.
    {
        DropTargetCand c[] = {{2, 57}, {1, 3}, {2, 58}, {1, 0},
                              {1, 1}};
        CHECK(PickDropTargetByIndex(c, 5, 0, 0) == 3,
              "droptarget: index 0 found among mixed candidates");
    }
}

static void TestWordDragCadence() {
    using namespace lab;
    // Absent / malformed / wrong type -> the 100 ms default.
    CHECK(ParseWordDragCadenceMs("{\"active\": \"worddrag\"}") == 100,
          "worddrag ms: absent field -> default 100");
    CHECK(ParseWordDragCadenceMs("{}") == 100,
          "worddrag ms: empty object -> default 100");
    CHECK(ParseWordDragCadenceMs("not json") == 100,
          "worddrag ms: malformed body -> default 100");
    CHECK(ParseWordDragCadenceMs("") == 100,
          "worddrag ms: empty body -> default 100");
    CHECK(ParseWordDragCadenceMs("{\"ms\": true}") == 100,
          "worddrag ms: bool value -> default 100");
    CHECK(ParseWordDragCadenceMs("{\"ms\": \"fast\"}") == 100,
          "worddrag ms: non-numeric string -> default 100");
    CHECK(ParseWordDragCadenceMs("{\"ms\": \"40x\"}") == 100,
          "worddrag ms: trailing junk string -> default 100");
    // Plain values pass through.
    CHECK(ParseWordDragCadenceMs("{\"ms\": 40}") == 40,
          "worddrag ms: 40 -> 40");
    CHECK(ParseWordDragCadenceMs("{\"ms\": 250}") == 250,
          "worddrag ms: 250 -> 250");
    CHECK(ParseWordDragCadenceMs("{\"ms\": \"40\"}") == 40,
          "worddrag ms: digit string accepted");
    // Clamps: the floor is one step per ~frame at the fastest,
    // the ceiling keeps a stalled config from crawling.
    CHECK(ParseWordDragCadenceMs("{\"ms\": 10}") == 10,
          "worddrag ms: 10 -> 10 (floor kept)");
    CHECK(ParseWordDragCadenceMs("{\"ms\": 5}") == 10,
          "worddrag ms: 5 -> clamped to 10");
    CHECK(ParseWordDragCadenceMs("{\"ms\": 0}") == 10,
          "worddrag ms: 0 -> clamped to 10");
    CHECK(ParseWordDragCadenceMs("{\"ms\": -30}") == 10,
          "worddrag ms: negative -> clamped to 10");
    CHECK(ParseWordDragCadenceMs("{\"ms\": 500}") == 500,
          "worddrag ms: 500 -> 500 (ceiling kept)");
    CHECK(ParseWordDragCadenceMs("{\"ms\": 9999}") == 500,
          "worddrag ms: 9999 -> clamped to 500");
    // The arm field riding along does not disturb the parse.
    CHECK(ParseWordDragCadenceMs(
              "{\"active\": \"worddrag\", \"ms\": 25}") == 25,
          "worddrag ms: parsed alongside active");
}

static void TestAutoplayCadence() {
    using namespace lab;
    // Absent / malformed / wrong type -> the v2 default
    // 10 ms (Brandon's directive, 2026-12-02).
    CHECK(ParseAutoplayCadenceMs("{\"active\": \"autoplay\"}") == 10,
          "autoplay ms: absent field -> default 10");
    CHECK(ParseAutoplayCadenceMs("{}") == 10,
          "autoplay ms: empty object -> default 10");
    CHECK(ParseAutoplayCadenceMs("not json") == 10,
          "autoplay ms: malformed body -> default 10");
    CHECK(ParseAutoplayCadenceMs("") == 10,
          "autoplay ms: empty body -> default 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": true}") == 10,
          "autoplay ms: bool value -> default 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": \"fast\"}") == 10,
          "autoplay ms: non-numeric string -> default 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": \"40x\"}") == 10,
          "autoplay ms: trailing junk string -> default 10");
    // Plain values pass through.
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 40}") == 40,
          "autoplay ms: 40 -> 40");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 25}") == 25,
          "autoplay ms: 25 -> 25");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": \"40\"}") == 40,
          "autoplay ms: digit string accepted");
    // Clamps match worddrag's range.
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 10}") == 10,
          "autoplay ms: 10 -> 10 (floor kept)");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 5}") == 10,
          "autoplay ms: 5 -> clamped to 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 0}") == 10,
          "autoplay ms: 0 -> clamped to 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": -30}") == 10,
          "autoplay ms: negative -> clamped to 10");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 500}") == 500,
          "autoplay ms: 500 -> 500 (ceiling kept)");
    CHECK(ParseAutoplayCadenceMs("{\"ms\": 9999}") == 500,
          "autoplay ms: 9999 -> clamped to 500");
    // The arm field riding along does not disturb the parse.
    CHECK(ParseAutoplayCadenceMs(
              "{\"active\": \"autoplay\", \"ms\": 30}") == 30,
          "autoplay ms: parsed alongside active");
}

static void TestAutoplayLoop() {
    using namespace lab;
    // A fresh loop has played nothing and is not done.
    {
        AutoplayLoop L;
        CHECK(L.turns == 0 && !L.done,
              "autoplay loop: fresh state");
    }
    // Passing verdicts count turns and loop: the arm keeps
    // playing well past the first turn (the 4.7.45 bug was
    // stopping after one).
    {
        AutoplayLoop L;
        CHECK(!L.NoteTurnComplete() && L.turns == 1 && !L.done,
              "autoplay loop: first pass loops back");
        CHECK(!L.NoteTurnComplete() && L.turns == 2 && !L.done,
              "autoplay loop: second pass loops back");
        bool cappedEarly = false;
        for (int i = 3; i < AutoplayLoop::kMaxTurns; ++i)
            cappedEarly = L.NoteTurnComplete() || cappedEarly;
        CHECK(!cappedEarly && L.turns == 39 && !L.done,
              "autoplay loop: 39 passes still playing");
        // The 40th completed turn hits the sanity cap.
        CHECK(L.NoteTurnComplete() && L.done &&
                  L.turns == AutoplayLoop::kMaxTurns,
              "autoplay loop: 40th pass hits the cap");
        CHECK(L.NoteTurnComplete() && L.turns == 40,
              "autoplay loop: no counting past the cap");
    }
    // A stop (failed turn / session change) ends the arm
    // at once, however many turns already passed.
    {
        AutoplayLoop L;
        L.NoteTurnComplete();
        L.NoteTurnComplete();
        L.NoteStop();
        CHECK(L.done && L.turns == 2,
              "autoplay loop: stop ends the arm mid-run");
    }
    // Before any session exists, the wait is unbounded:
    // gone observations never end the arm.
    {
        AutoplayLoop L;
        CHECK(!L.ObserveGone(false, true, 0),
              "autoplay loop: no session yet, gone ignored");
        CHECK(!L.ObserveGone(false, true, 3600000) && !L.done,
              "autoplay loop: no session, an hour gone, still "
              "waiting");
    }
    // A known session that stays resolvable (our turn or
    // the bot's) never accrues gone time.
    {
        AutoplayLoop L;
        CHECK(!L.ObserveGone(true, false, 0),
              "autoplay loop: session present at t=0");
        CHECK(!L.ObserveGone(true, false, 3600000) && !L.done,
              "autoplay loop: bot turns are not gone time");
    }
    // A known session gone: 60 continuous seconds ends the
    // arm; one tick short of it does not.
    {
        AutoplayLoop L;
        CHECK(!L.ObserveGone(true, true, 10000),
              "autoplay loop: gone stretch starts");
        CHECK(!L.ObserveGone(true, true,
                             10000 + AutoplayLoop::kGoneMs - 1) &&
                  !L.done,
              "autoplay loop: 59.999 s gone, still waiting");
        CHECK(L.ObserveGone(true, true,
                            10000 + AutoplayLoop::kGoneMs) &&
                  L.done,
              "autoplay loop: 60 s gone ends the arm");
    }
    // A gone stretch interrupted by the session reappearing
    // restarts the clock: the new stretch runs from its own
    // first gone observation (t=110000 below), not from
    // where the old one left off.
    {
        AutoplayLoop L;
        L.ObserveGone(true, true, 0);
        L.ObserveGone(true, true, 45000);
        CHECK(!L.ObserveGone(true, false, 50000),
              "autoplay loop: session back, clock reset");
        CHECK(!L.ObserveGone(true, true, 110000) && !L.done,
              "autoplay loop: new stretch runs from zero");
        CHECK(!L.ObserveGone(
                  true, true, 110000 + AutoplayLoop::kGoneMs - 1) &&
                  !L.done,
              "autoplay loop: new stretch at 59.999 s");
        CHECK(L.ObserveGone(true, true,
                            110000 + AutoplayLoop::kGoneMs) &&
                  L.done,
              "autoplay loop: full new stretch ends the arm");
    }
}

static void TestSessionIdCheck() {
    using namespace lab;
    // Nothing captured, nothing read: no identity
    // information — never an ending.
    CHECK(CheckSessionId("", "") == SessionIdCheck::Unreadable,
          "session id: both empty -> unreadable");
    // The 4.7.46 bug scenario in value terms: the session
    // is captured, then a snapshot's id read fails
    // transiently (the parcel object was swapped). An
    // unreadable id must NOT end the arm.
    CHECK(CheckSessionId("game-123", "") ==
              SessionIdCheck::Unreadable,
          "session id: captured + unreadable -> no end");
    // First readable id with nothing captured: the caller
    // captures it as the arm's session.
    CHECK(CheckSessionId("", "game-123") ==
              SessionIdCheck::NoSessionYet,
          "session id: first read -> capture");
    // Same game, fresh parcel object: the id is unchanged
    // and the arm keeps playing (the fix's whole point).
    CHECK(CheckSessionId("game-123", "game-123") ==
              SessionIdCheck::Same,
          "session id: same id -> keep playing");
    // A genuinely different game ends the arm.
    CHECK(CheckSessionId("game-123", "game-456") ==
              SessionIdCheck::Changed,
          "session id: different id -> changed");
    // The comparison is exact: near-miss ids are changes,
    // not matches.
    CHECK(CheckSessionId("game-123", "game-1234") ==
              SessionIdCheck::Changed,
          "session id: prefix id -> changed");
    CHECK(CheckSessionId("game-123", "Game-123") ==
              SessionIdCheck::Changed,
          "session id: case differs -> changed");
}

static void TestWordDragGeometry() {
    using namespace lab;
    // Measured device fit (13 worddrop screenshots, 945x2048):
    // cell (row 2, col 2) = index 16 centred at (290.4, 1217.0)
    // screenshot px; the mapping must reproduce it.
    double x = 0, y = 0;
    WordFindTilePixel(16, 945, 2048, x, y);
    CHECK(x > 288.0 && x < 293.0 && y > 1214.0 && y < 1220.0,
          "worddrag geo: index 16 centre matches the device fit");
    // Top-left rendered cross cell (row 1, col 2) = index 9 at
    // (290.4, 1036.4) in the same screenshots.
    WordFindTilePixel(9, 945, 2048, x, y);
    CHECK(x > 288.0 && x < 293.0 && y > 1033.0 && y < 1039.0,
          "worddrag geo: index 9 centre matches the device fit");
    // The mapping scales with the surface: at 1080x2340 the
    // pitch is ~207 px in both axes (the grid stays square).
    double x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    WordFindTilePixel(16, 1080, 2340, x1, y1);
    WordFindTilePixel(17, 1080, 2340, x2, y2);
    CHECK(x2 - x1 > 204.0 && x2 - x1 < 210.0,
          "worddrag geo: x pitch ~207 at 1080 wide");
    WordFindTilePixel(23, 1080, 2340, x2, y2);
    CHECK(y2 - y1 > 204.0 && y2 - y1 < 210.0,
          "worddrag geo: y pitch ~207 at 2340 high");
    // Path points: one centre per index, in order.
    {
        int idx[] = {30, 31, 24, 17};  // 'okeh' on the device board
        double xy[8] = {};
        CHECK(WordDragPathPoints(idx, 4, 945, 2048, xy) == 4,
              "worddrag geo: path of 4 -> 4 points");
        double ex = 0, ey = 0;
        WordFindTilePixel(30, 945, 2048, ex, ey);
        CHECK(Near(xy[0], ex) && Near(xy[1], ey),
              "worddrag geo: first path point is tile 30's centre");
        WordFindTilePixel(17, 945, 2048, ex, ey);
        CHECK(Near(xy[6], ex) && Near(xy[7], ey),
              "worddrag geo: last path point is tile 17's centre");
    }
    // Degenerate requests refuse.
    {
        int idx[] = {30, 31};
        double xy[4] = {};
        CHECK(WordDragPathPoints(idx, 1, 945, 2048, xy) == -1,
              "worddrag geo: single tile -> -1");
        CHECK(WordDragPathPoints(nullptr, 2, 945, 2048, xy) == -1,
              "worddrag geo: null indices -> -1");
        CHECK(WordDragPathPoints(idx, 2, 0, 2048, xy) == -1,
              "worddrag geo: zero surface width -> -1");
        int bad[] = {30, 49};
        CHECK(WordDragPathPoints(bad, 2, 945, 2048, xy) == -1,
              "worddrag geo: index 49 out of board -> -1");
        int neg[] = {30, -1};
        CHECK(WordDragPathPoints(neg, 2, 945, 2048, xy) == -1,
              "worddrag geo: negative index -> -1");
    }
}

static void TestWfWalkBudget() {
    using namespace lab;
    // A fresh budget admits the root and nodes down to the
    // depth cap, and refuses anything deeper or negative.
    {
        WfWalkBudget b;
        CHECK(b.Admit(0), "wf walk: root admitted");
        CHECK(b.Admit(WfWalkBudget::kMaxDepth),
              "wf walk: depth cap admitted");
        CHECK(!b.Admit(WfWalkBudget::kMaxDepth + 1),
              "wf walk: beyond depth cap refused");
        CHECK(!b.Admit(-1), "wf walk: negative depth refused");
    }
    // The shape-log prefix covers exactly the first
    // kShapeLogNodes visited nodes.
    {
        WfWalkBudget b;
        bool prefixOk = true;
        for (int i = 0; i < WfWalkBudget::kShapeLogNodes; ++i)
            prefixOk = b.Visit() && prefixOk;
        CHECK(prefixOk, "wf walk: shape prefix all logged");
        CHECK(!b.Visit(), "wf walk: node past prefix not logged");
        CHECK(b.visited == WfWalkBudget::kShapeLogNodes + 1,
              "wf walk: visited counts every Visit");
    }
    // The node cap stops admission once kMaxNodes nodes have
    // been visited.
    {
        WfWalkBudget b;
        for (int i = 0; i < WfWalkBudget::kMaxNodes; ++i) b.Visit();
        CHECK(b.visited == WfWalkBudget::kMaxNodes,
              "wf walk: visited reaches cap");
        CHECK(!b.Admit(0), "wf walk: cap reached refuses root");
        CHECK(!b.Admit(3), "wf walk: cap reached refuses child");
    }
}

static void TestWfLadder() {
    using namespace lab;
    // The cadence sequence is exactly the spec'd ladder,
    // slow -> fast, and ends after 17 ms.
    {
        const int want[WfLadder::kSteps] = {100, 66, 50, 33, 25, 17};
        bool seqOk = true;
        for (int i = 0; i < WfLadder::kSteps; ++i)
            seqOk = WfLadder::CadenceAt(i) == want[i] && seqOk;
        CHECK(seqOk, "wf ladder: cadences 100 66 50 33 25 17");
        CHECK(WfLadder::CadenceAt(WfLadder::kSteps) == -1 &&
                  WfLadder::CadenceAt(-1) == -1,
              "wf ladder: cadence outside ladder is -1");
    }
    // A fresh ladder starts at 100 ms with no pass recorded.
    {
        WfLadder L;
        CHECK(L.CurrentMs() == 100 && !L.done && !L.confirming &&
                  L.lastPassMs == -1 && L.attempts == 0,
              "wf ladder: fresh state");
    }
    // All passes: six attempts walk the whole ladder and a
    // pass at 17 ms ends it at the fastest floor.
    {
        WfLadder L;
        bool fin = false;
        for (int i = 0; i < WfLadder::kSteps; ++i) {
            CHECK(L.NoteFired(), "wf ladder: pass run may fire");
            fin = L.NoteVerdict(true);
            if (i < WfLadder::kSteps - 1)
                CHECK(!fin, "wf ladder: pass advances, not done");
        }
        CHECK(fin && L.done && L.floorAtFastest &&
                  L.lastPassMs == 17 && L.attempts == 6 &&
                  L.CurrentMs() == -1,
              "wf ladder: pass at 17 ends, floor<=17");
    }
    // Fail at 100, confirmation fails too: done after two
    // attempts, floor is none.
    {
        WfLadder L;
        CHECK(L.NoteFired() && !L.NoteVerdict(false) &&
                  L.confirming && L.CurrentMs() == 100,
              "wf ladder: first fail earns a confirmation");
        CHECK(L.NoteFired() && L.NoteVerdict(false) && L.done &&
                  !L.floorAtFastest && L.lastPassMs == -1 &&
                  L.attempts == 2,
              "wf ladder: confirmed fail at 100, floor none");
    }
    // Pass at 100, then a confirmed fail at 66: the floor
    // is the last passing cadence.
    {
        WfLadder L;
        L.NoteFired();
        L.NoteVerdict(true);
        CHECK(L.CurrentMs() == 66 && L.lastPassMs == 100,
              "wf ladder: pass at 100 advances to 66");
        L.NoteFired();
        CHECK(!L.NoteVerdict(false) && L.confirming,
              "wf ladder: fail at 66 earns a confirmation");
        L.NoteFired();
        CHECK(L.NoteVerdict(false) && L.done &&
                  L.lastPassMs == 100 && L.attempts == 3,
              "wf ladder: confirmed fail at 66, floor 100");
    }
    // A confirmation that passes counts as a pass at that
    // cadence and the ladder advances.
    {
        WfLadder L;
        L.NoteFired();
        L.NoteVerdict(false);
        L.NoteFired();
        CHECK(!L.NoteVerdict(true) && !L.confirming &&
                  L.lastPassMs == 100 && L.CurrentMs() == 66,
              "wf ladder: confirmation pass advances");
    }
    // The attempt budget ends the ladder: fail/confirm-pass
    // pairs burn two attempts per cadence, so the 8th
    // attempt lands on a 33 ms confirmation whose failure
    // ends the ladder with floor 50.
    {
        WfLadder L;
        for (int s = 0; s < 3; ++s) {
            L.NoteFired();
            L.NoteVerdict(false);
            L.NoteFired();
            L.NoteVerdict(true);
        }
        CHECK(L.attempts == 6 && L.CurrentMs() == 33 &&
                  L.lastPassMs == 50,
              "wf ladder: budget run reaches 33 in 6 attempts");
        L.NoteFired();
        CHECK(!L.NoteVerdict(false) && L.confirming,
              "wf ladder: 7th attempt fail earns confirmation");
        CHECK(L.NoteFired(), "wf ladder: 8th attempt may fire");
        CHECK(L.NoteVerdict(false) && L.done &&
                  L.lastPassMs == 50 && L.attempts == 8,
              "wf ladder: 8th attempt confirmed fail, floor 50");
        CHECK(!L.NoteFired() && L.attempts == 8,
              "wf ladder: no 9th attempt ever fires");
    }
    // The budget also ends the ladder when the 8th attempt
    // is a FIRST fail (no confirmation left to give):
    // passes at 100/66/50 (3 attempts), fail + confirm-pass
    // at 33 (5), fail + confirm-pass at 25 (7), then the
    // first fail at 17 is attempt 8 — the budget, not a
    // confirmation, ends the ladder with floor 25.
    {
        WfLadder L;
        for (int s = 0; s < 3; ++s) {
            L.NoteFired();
            L.NoteVerdict(true);
        }
        L.NoteFired();
        L.NoteVerdict(false);
        L.NoteFired();
        L.NoteVerdict(true);
        L.NoteFired();
        L.NoteVerdict(false);
        L.NoteFired();
        L.NoteVerdict(true);
        CHECK(L.CurrentMs() == 17 && L.lastPassMs == 25 &&
                  L.attempts == 7,
              "wf ladder: budget run reaches 17 in 7 attempts");
        L.NoteFired();
        CHECK(L.NoteVerdict(false) && L.done &&
                  L.lastPassMs == 25 && L.attempts == 8 &&
                  !L.floorAtFastest,
              "wf ladder: budget ends on a first fail, floor 25");
    }
    // A verdict fed after the ladder is done changes
    // nothing.
    {
        WfLadder L;
        L.NoteFired();
        L.NoteVerdict(false);
        L.NoteFired();
        L.NoteVerdict(false);
        CHECK(L.done && L.NoteVerdict(true) && L.lastPassMs == -1 &&
                  L.step == 0,
              "wf ladder: verdict after done is a no-op");
    }
}

static void TestAdvFormatting() {
    using namespace lab;
    // AdvJoinInts: empty renders as the visible "<none>"
    // marker (distinct from an unreadable read).
    CHECK(AdvJoinInts({}, 8) == "<none>",
          "adv fmt: join ints empty");
    CHECK(AdvJoinInts({7}, 8) == "7", "adv fmt: join ints single");
    CHECK(AdvJoinInts({1, 2, 3}, 8) == "1,2,3",
          "adv fmt: join ints multiple");
    CHECK(AdvJoinInts({1, 2, 3, 4, 5}, 3) == "1,2,3,...(+2 more)",
          "adv fmt: join ints cap tail");
    CHECK(AdvJoinInts({-4, 0, 26}, 8) == "-4,0,26",
          "adv fmt: join ints negatives");
    // AdvJoinPairs: "k:v" entries, space-joined.
    CHECK(AdvJoinPairs({}, 8) == "<none>",
          "adv fmt: join pairs empty");
    CHECK(AdvJoinPairs({{3, 9}, {4, 1}}, 8) == "3:9 4:1",
          "adv fmt: join pairs multiple");
    CHECK(AdvJoinPairs({{1, 1}, {2, 2}}, 1) == "1:1 ...(+1 more)",
          "adv fmt: join pairs cap tail");
    // AdvFloatStr: 4 decimals, trailing zeros trimmed.
    CHECK(AdvFloatStr(1.0f) == "1", "adv fmt: float one");
    CHECK(AdvFloatStr(1.5f) == "1.5", "adv fmt: float half");
    CHECK(AdvFloatStr(0.25f) == "0.25", "adv fmt: float quarter");
    CHECK(AdvFloatStr(2.0f / 3.0f) == "0.6667",
          "adv fmt: float rounds to 4dp");
    CHECK(AdvFloatStr(-0.5f) == "-0.5", "adv fmt: float negative");
    CHECK(AdvFloatStr(0.0f) == "0", "adv fmt: float zero");
}

static void TestSpecialSquares() {
    using namespace lab;
    const std::string kEmpty =
        "gen=[] flying=[] golden=[] advPremium=[] random=[] "
        "finish=[] other={}";
    // No squares at all: every group visibly empty.
    CHECK(FormatSpecialSquares({}) == kEmpty,
          "specials: empty input");
    // Default (0) and Premium (1) are the bulk and are omitted.
    CHECK(FormatSpecialSquares({{0, 0}, {1, 1}, {2, 0}, {3, 1}}) ==
              kEmpty,
          "specials: default/premium omitted");
    // Each named template lands in its own group.
    CHECK(FormatSpecialSquares({{10, 2},
                                {11, 3},
                                {12, 4},
                                {13, 5},
                                {14, 7},
                                {15, 8}}) ==
              "gen=[10] flying=[11] golden=[12] advPremium=[13] "
              "random=[14] finish=[15] other={}",
          "specials: named groups");
    // Indexes render ascending regardless of input order.
    CHECK(FormatSpecialSquares({{30, 2}, {5, 2}, {17, 2}}) ==
              "gen=[5,17,30] flying=[] golden=[] advPremium=[] "
              "random=[] finish=[] other={}",
          "specials: indexes sorted");
    // Other values group by template value, groups ascending
    // by value even when the input lists them out of order.
    CHECK(FormatSpecialSquares({{1, 9}, {2, 6}, {3, 9}, {4, 6}}) ==
              "gen=[] flying=[] golden=[] advPremium=[] "
              "random=[] finish=[] other={6:[2,4] 9:[1,3]}",
          "specials: other grouped by value");
    // A template value no current build defines still lands
    // under other=, as does a negative (corrupt) value.
    CHECK(FormatSpecialSquares({{7, 42}, {8, -1}}) ==
              "gen=[] flying=[] golden=[] advPremium=[] "
              "random=[] finish=[] other={-1:[8] 42:[7]}",
          "specials: unknown values under other");
    // Named and other groups coexist.
    CHECK(FormatSpecialSquares({{0, 4}, {1, 6}, {2, 4}}) ==
              "gen=[] flying=[] golden=[0,2] advPremium=[] "
              "random=[] finish=[] other={6:[1]}",
          "specials: named plus other");
}

static void TestAutoplayPlan() {
    using namespace lab;
    // Parser: the new id arms, like every other known id.
    {
        std::string id;
        CHECK(ParseExperimentConfig(
                  "{\"active\": \"autoplay\"}", id) ==
                      ConfigParse::kArmed &&
                  id == "autoplay",
              "parser: autoplay armed");
    }
    // A 5x5 board helper: all cells empty (-1).
    auto emptyBoard = []() {
        static int b[25];
        for (int i = 0; i < 25; ++i) b[i] = -1;
        return b;
    };
    std::vector<AutoDragStep> steps;
    std::string fail;
    // Straight placement on empty cells: CAT across row 1
    // from col 1; rack slots consumed in order.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', 'A' - 'A', 'T' - 'A',
                                 'X' - 'A'};
        CHECK(PlanMoveDrags(b, 5, 5, "CAT", 1, 1, false, "CAT",
                            rack, steps, fail) &&
                  steps.size() == 3 && steps[0].rackSlot == 0 &&
                  steps[0].boardIdx == 6 && steps[1].rackSlot == 1 &&
                  steps[1].boardIdx == 7 && steps[2].rackSlot == 2 &&
                  steps[2].boardIdx == 8 && !steps[0].blank,
              "autoplay plan: straight placement");
    }
    // Down direction: word walks rows, not columns.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'D' - 'A', 'O' - 'A', 'G' - 'A'};
        CHECK(PlanMoveDrags(b, 5, 5, "DOG", 0, 2, true, "DOG",
                            rack, steps, fail) &&
                  steps.size() == 3 && steps[0].boardIdx == 2 &&
                  steps[1].boardIdx == 7 && steps[2].boardIdx == 12,
              "autoplay plan: down direction");
    }
    // Crossing an occupied cell: the board letter consumes no
    // uses entry and no rack slot; the placed tiles map around
    // it.
    {
        int* b = emptyBoard();
        b[7] = 'A' - 'A';  // row 1, col 2 already shows A
        std::vector<int> rack = {'C' - 'A', 'T' - 'A'};
        CHECK(PlanMoveDrags(b, 5, 5, "CAT", 1, 1, false, "CT",
                            rack, steps, fail) &&
                  steps.size() == 2 && steps[0].boardIdx == 6 &&
                  steps[0].rackSlot == 0 && steps[1].boardIdx == 8 &&
                  steps[1].rackSlot == 1,
              "autoplay plan: crosses occupied cell");
    }
    // Duplicate letters consume DISTINCT slots, first-free
    // first: EEL from rack [E(slot0), X, E(slot2), L] takes
    // slots 0, 2, 3 — never slot 0 twice.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'E' - 'A', 'X' - 'A', 'E' - 'A',
                                 'L' - 'A'};
        CHECK(PlanMoveDrags(b, 5, 5, "EEL", 0, 0, false, "EEL",
                            rack, steps, fail) &&
                  steps.size() == 3 && steps[0].rackSlot == 0 &&
                  steps[1].rackSlot == 2 && steps[2].rackSlot == 3,
              "autoplay plan: duplicate letters take distinct slots");
    }
    // A blank use ('a' in uses) consumes the blank slot (-1),
    // not a letter slot, and flags the step as blank.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', -1, 'T' - 'A'};
        CHECK(PlanMoveDrags(b, 5, 5, "CAT", 0, 0, false, "CaT",
                            rack, steps, fail) &&
                  steps.size() == 3 && steps[1].blank &&
                  steps[1].rackSlot == 1 &&
                  steps[1].letter == 'A' - 'A' && !steps[0].blank &&
                  steps[2].rackSlot == 2,
              "autoplay plan: blank use takes the blank slot");
    }
    // MoveUsesBlank agrees with the uses string's case.
    CHECK(!MoveUsesBlank("CAT") && MoveUsesBlank("CaT") &&
              !MoveUsesBlank(""),
          "autoplay plan: MoveUsesBlank");
    // Failure: the rack cannot supply a needed letter.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', 'A' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CAT", 0, 0, false, "CAT",
                             rack, steps, fail) &&
                  !fail.empty(),
              "autoplay plan: missing rack letter fails");
    }
    // Failure: a blank use with no blank in the rack.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', 'A' - 'A', 'T' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CAT", 0, 0, false, "CaT",
                             rack, steps, fail),
              "autoplay plan: blank use without a blank fails");
    }
    // Failure: an occupied cell disagrees with the word.
    {
        int* b = emptyBoard();
        b[1] = 'Z' - 'A';
        std::vector<int> rack = {'C' - 'A', 'T' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CAT", 0, 0, false, "CAT",
                             rack, steps, fail),
              "autoplay plan: occupied mismatch fails");
    }
    // Failure: uses disagrees with the word letter at its cell.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', 'A' - 'A', 'T' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CAT", 0, 0, false, "CTA",
                             rack, steps, fail),
              "autoplay plan: uses/word mismatch fails");
    }
    // Failure: uses runs out before the word ends (an occupied
    // cell mid-word must NOT consume a uses entry — if it did,
    // this would wrongly pass).
    {
        int* b = emptyBoard();
        b[7] = 'A' - 'A';
        std::vector<int> rack = {'C' - 'A', 'T' - 'A', 'S' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CATS", 1, 1, false, "CT",
                             rack, steps, fail),
              "autoplay plan: uses exhausted fails");
    }
    // Failure: the word walks off the board edge.
    {
        int* b = emptyBoard();
        std::vector<int> rack = {'C' - 'A', 'A' - 'A', 'T' - 'A'};
        CHECK(!PlanMoveDrags(b, 5, 5, "CAT", 0, 3, false, "CAT",
                             rack, steps, fail),
              "autoplay plan: off-board word fails");
    }
    // Pixel drift: inside 6 px passes (incl. the 3-4-5 edge),
    // outside fails.
    CHECK(PixelDriftOk(100, 100, 103, 104, 6.0) &&
              PixelDriftOk(100, 100, 100, 100, 6.0) &&
              !PixelDriftOk(100, 100, 107, 100, 6.0) &&
              !PixelDriftOk(100, 100, 105, 105, 6.0),
          "autoplay plan: pixel drift window");
}

static void TestSpeedtest() {
    using namespace lab;
    // Parser: the new id arms, like every other known id.
    {
        std::string id;
        CHECK(ParseExperimentConfig(
                  "{\"active\": \"speedtest\"}", id) ==
                      ConfigParse::kArmed &&
                  id == "speedtest",
              "parser: speedtest armed");
    }
    // Verdict summing (the 4.7.45 fix): the device-proven
    // FIX play — main entry 39 ((4+1+8) x TW) plus the cross
    // words EF 5 and TI 2 — sums to the 46 the game awarded.
    {
        PlayedWordsCheck c = CheckPlayedWords(
            {{"FIX", 39}, {"EF", 5}, {"TI", 2}}, "FIX");
        CHECK(c.found && c.sum == 46 && c.entries == 3,
              "verdict sum: FIX 39 + EF 5 + TI 2 = 46");
    }
    // The planned-word match folds case (the parcel's word
    // case vs the solver's uppercase is not guaranteed).
    {
        PlayedWordsCheck c =
            CheckPlayedWords({{"Fix", 39}, {"ef", 5}}, "FIX");
        CHECK(c.found && c.sum == 44 && c.entries == 2,
              "verdict sum: word match folds case");
    }
    // Word absent: the sum still covers every entry, but
    // the check must not pass.
    {
        PlayedWordsCheck c =
            CheckPlayedWords({{"CAT", 10}, {"AT", 4}}, "DOG");
        CHECK(!c.found && c.sum == 14 && c.entries == 2,
              "verdict sum: absent word sums but fails");
    }
    // No entries at all.
    {
        PlayedWordsCheck c = CheckPlayedWords({}, "FIX");
        CHECK(!c.found && c.sum == 0 && c.entries == 0,
              "verdict sum: empty action");
    }
    // The rate sequence is exactly Brandon's ladder: 45
    // down to 5 in increments of 5 (50 ms is already
    // device-proven and is the starting floor).
    {
        const int want[SpeedLadder::kSteps] = {45, 40, 35, 30,
                                               25, 20, 15, 10, 5};
        bool seqOk = true;
        for (int i = 0; i < SpeedLadder::kSteps; ++i)
            seqOk = SpeedLadder::RateAt(i) == want[i] && seqOk;
        CHECK(seqOk, "speed ladder: rates 45 40 ... 5");
        CHECK(SpeedLadder::RateAt(SpeedLadder::kSteps) == -1 &&
                  SpeedLadder::RateAt(-1) == -1,
              "speed ladder: rate outside ladder is -1");
    }
    // A fresh ladder starts at 45 ms with the proven 50 ms
    // as the floor-so-far.
    {
        SpeedLadder L;
        CHECK(L.CurrentMs() == 45 && !L.done && !L.allPassed &&
                  L.lastPassMs == 50 && L.turns == 0,
              "speed ladder: fresh state");
    }
    // Fail at 45 first: the floor reports lastPass=50,
    // failedAt=45, and the ladder is done after one turn.
    {
        SpeedLadder L;
        CHECK(L.NoteTurn(), "speed ladder: first turn may play");
        CHECK(L.NoteFail() && L.done && !L.allPassed &&
                  L.lastPassMs == 50 && L.FailedAtMs() == 45 &&
                  L.turns == 1 && L.CurrentMs() == -1,
              "speed ladder: fail at 45 -> floor 50/45");
        CHECK(!L.NoteTurn() && L.turns == 1,
              "speed ladder: no turn after the fail");
    }
    // Passes advance; a mid-ladder fail keeps the floor at
    // the last passing rate.
    {
        SpeedLadder L;
        L.NoteTurn();
        CHECK(!L.NotePass() && L.CurrentMs() == 40 &&
                  L.lastPassMs == 45,
              "speed ladder: pass at 45 advances to 40");
        L.NoteTurn();
        CHECK(!L.NotePass() && L.CurrentMs() == 35 &&
                  L.lastPassMs == 40,
              "speed ladder: pass at 40 advances to 35");
        L.NoteTurn();
        CHECK(L.NoteFail() && L.done && L.lastPassMs == 40 &&
                  L.FailedAtMs() == 35 && L.turns == 3,
              "speed ladder: fail at 35 -> floor 40/35");
    }
    // All nine rates pass: the 5 ms pass ends the ladder
    // with floor <= 5, and no tenth turn ever plays.
    {
        SpeedLadder L;
        bool fin = false;
        for (int i = 0; i < SpeedLadder::kSteps; ++i) {
            CHECK(L.NoteTurn(),
                  "speed ladder: pass run may play its turn");
            fin = L.NotePass();
            if (i < SpeedLadder::kSteps - 1)
                CHECK(!fin, "speed ladder: pass advances");
        }
        CHECK(fin && L.done && L.allPassed && L.lastPassMs == 5 &&
                  L.turns == 9 && L.CurrentMs() == -1,
              "speed ladder: pass at 5 ends, floor <=5");
        CHECK(!L.NoteTurn() && L.turns == 9,
              "speed ladder: turn cap is the 9 rates");
    }
}

// Loads one of the game's shipped dictionary bundles
// (tools/dict/*.bin — the .bin bytes the lab's wordlists
// were decoded from) as a packed node array, exactly the
// layout the live check reads on device: 10-byte header
// (magic u16 0x2A, charset u32, numNodes u32), then
// numNodes little-endian u32 nodes.
static bool LoadDawgFixture(const char* name,
                            std::vector<uint32_t>& nodes,
                            uint32_t& numNodesOut) {
    std::string self = __FILE__;
    size_t slash = self.find_last_of('/');
    std::string dir =
        (slash == std::string::npos) ? "." : self.substr(0, slash);
    const std::string paths[3] = {
        dir + "/../../tools/dict/" + name,
        std::string("../../tools/dict/") + name,
        std::string("/home/hatch/workspace/scrabble-go-suggester/"
                    "tools/dict/") +
            name,
    };
    for (const std::string& p : paths) {
        FILE* f = std::fopen(p.c_str(), "rb");
        if (!f) continue;
        std::fseek(f, 0, SEEK_END);
        long sz = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        std::vector<unsigned char> buf((size_t)(sz > 0 ? sz : 0));
        bool ok = sz > 10 &&
                  std::fread(buf.data(), 1, (size_t)sz, f) ==
                      (size_t)sz;
        std::fclose(f);
        if (!ok) continue;
        uint16_t magic = (uint16_t)(buf[0] | (buf[1] << 8));
        uint32_t numNodes = (uint32_t)buf[6] | ((uint32_t)buf[7] << 8) |
                            ((uint32_t)buf[8] << 16) |
                            ((uint32_t)buf[9] << 24);
        if (magic != 0x2A || 10 + 4 * (long)numNodes != sz) continue;
        nodes.resize(numNodes);
        std::memcpy(nodes.data(), buf.data() + 10,
                    4 * (size_t)numNodes);
        numNodesOut = numNodes;
        return true;
    }
    return false;
}

static void TestLiveDict() {
    using namespace lab;
    // The shipped node-count table the fingerprint line
    // compares the loaded DAWG against.
    CHECK(ShippedDawgNumNodes(10) == 244887,
          "livedict: shipped table en_naspa = 244887");
    CHECK(ShippedDawgNumNodes(2) == 343506,
          "livedict: shipped table en_gb = 343506");
    CHECK(ShippedDawgNumNodes(1) == 206629,
          "livedict: shipped table en_us = 206629");
    CHECK(ShippedDawgNumNodes(7) == -1 &&
              ShippedDawgNumNodes(0) == -1,
          "livedict: shipped table unknown locale = -1");

    // The real shipped bundles as fixtures.
    std::vector<uint32_t> naspa, gb, us;
    uint32_t nNaspa = 0, nGb = 0, nUs = 0;
    CHECK(LoadDawgFixture("en_naspa.bin", naspa, nNaspa),
          "livedict: en_naspa fixture loads");
    CHECK(LoadDawgFixture("en_gb.bin", gb, nGb),
          "livedict: en_gb fixture loads");
    CHECK(LoadDawgFixture("en_us.bin", us, nUs),
          "livedict: en_us fixture loads");
    CHECK(nNaspa == 244887 && nGb == 343506 && nUs == 206629,
          "livedict: fixture headers match the shipped table");
    if (naspa.empty()) return;  // the load checks already failed

    auto has = [&naspa](const char* w) {
        return LiveDawgContains(naspa.data(), naspa.size(),
                                std::string(w));
    };
    // Members of the shipped en_naspa (the 4.7.47 incident
    // word, its cross, and three words device-played through
    // the solver in earlier rounds).
    CHECK(has("LOOBY") && has("EL") && has("QIGONG") &&
              has("BULIMIA") && has("BRIGHT"),
          "livedict: naspa members LOOBY EL QIGONG BULIMIA BRIGHT");
    CHECK(has("looby") && has("LoObY"),
          "livedict: membership folds case");
    // Non-members: a strict prefix, the research's case
    // control (folds to a non-word), and gibberish.
    CHECK(!has("LOOB") && !has("Loby") && !has("ZXQWV") &&
              !has("QWERTYUI"),
          "livedict: naspa non-members LOOB Loby gibberish");
    CHECK(!has("") && !has("CA7") &&
              !LiveDawgContains(nullptr, 0, "CAT", 3),
          "livedict: degenerate inputs are not members");
    CHECK(LiveDawgContains(gb.data(), gb.size(),
                            std::string("LOOBY")) &&
              LiveDawgContains(us.data(), us.size(),
                               std::string("LOOBY")),
          "livedict: LOOBY is in the gb and us fixtures too");

    // Move checks on a 15x15 board: the LOOBY incident
    // geometry — LOOBY down column 14 from row 3, with an E
    // on the board at (3,13) forming the cross EL.
    const int W = 15, H = 15;
    int board[225];
    for (int i = 0; i < 225; ++i) board[i] = -1;
    board[3 * W + 13] = 'E' - 'A';
    LiveMoveCheck looby =
        CheckMoveAgainstLiveDawg(naspa.data(), naspa.size(), board,
                                 W, H, "LOOBY", 3, 14, true);
    CHECK(looby.mainMember && looby.AllMember() &&
              looby.crosses.size() == 1 &&
              looby.crosses[0].first == "EL" &&
              looby.crosses[0].second,
          "livedict: LOOBY with cross EL passes");
    CHECK(looby.CrossesLog() == "EL:1",
          "livedict: crosses log renders EL:1");

    // The filter walk: the first candidate fails the main
    // word, the second is used.
    LiveMoveCheck loob =
        CheckMoveAgainstLiveDawg(naspa.data(), naspa.size(), board,
                                 W, H, "LOOB", 3, 14, true);
    CHECK(!loob.mainMember && !loob.AllMember(),
          "livedict: LOOB fails on the main word");
    std::vector<LiveMoveCheck> walk = {loob, looby};
    CHECK(SelectLiveCheckedMove(walk) == 1,
          "livedict: filter walk takes the second move");

    // A valid main word rejected by its cross: a Q beside
    // the top cell spells QL, which is not a word.
    int board2[225];
    for (int i = 0; i < 225; ++i) board2[i] = -1;
    board2[3 * W + 13] = 'Q' - 'A';
    LiveMoveCheck badCross =
        CheckMoveAgainstLiveDawg(naspa.data(), naspa.size(), board2,
                                 W, H, "LOOBY", 3, 14, true);
    CHECK(badCross.mainMember && !badCross.AllMember() &&
              badCross.crosses.size() == 1 &&
              badCross.crosses[0].first == "QL" &&
              !badCross.crosses[0].second,
          "livedict: a failing cross rejects the move");
    CHECK(badCross.CrossesLog() == "QL:0",
          "livedict: crosses log renders QL:0");
    std::vector<LiveMoveCheck> allFail = {loob, badCross};
    CHECK(SelectLiveCheckedMove(allFail) == -1,
          "livedict: all candidates fail -> -1 (END)");

    // A move forming no cross words at all.
    int emptyBoard[225];
    for (int i = 0; i < 225; ++i) emptyBoard[i] = -1;
    LiveMoveCheck cat =
        CheckMoveAgainstLiveDawg(naspa.data(), naspa.size(),
                                 emptyBoard, W, H, "CAT", 0, 0,
                                 false);
    CHECK(cat.mainMember && cat.AllMember() && cat.crosses.empty() &&
              cat.CrossesLog() == "-",
          "livedict: no-cross move passes, crosses log is -");
}

static void TestRackTiles() {
    using namespace lab;
    // Classification: single letters (either case) are
    // letters; the blank's encodings are blanks; anything
    // else is a genuinely unreadable entry.
    {
        RackTileClass a = ClassifyRackTile("a");
        RackTileClass z = ClassifyRackTile("Z");
        RackTileClass q = ClassifyRackTile("q");
        CHECK(a.kind == RackTileKind::kLetter && a.letter == 0 &&
                  z.kind == RackTileKind::kLetter &&
                  z.letter == 25 &&
                  q.kind == RackTileKind::kLetter &&
                  q.letter == 16,
              "racktiles: single letters classify as letters");
    }
    CHECK(ClassifyRackTile("").kind == RackTileKind::kBlank &&
              ClassifyRackTile(" ").kind == RackTileKind::kBlank &&
              ClassifyRackTile("  ").kind == RackTileKind::kBlank,
          "racktiles: empty / space strings classify as blank");
    CHECK(ClassifyRackTile("ab").kind == RackTileKind::kInvalid &&
              ClassifyRackTile("1").kind == RackTileKind::kInvalid &&
              ClassifyRackTile("?").kind == RackTileKind::kInvalid &&
              ClassifyRackTile("a ").kind == RackTileKind::kInvalid,
          "racktiles: non-letter strings stay invalid");

    // The 4.7.48 device rack, verbatim: the blank at slot 5
    // (a single-space string) converts to the solver's -1
    // wildcard instead of aborting the arm.
    {
        std::vector<std::string> rack = {"n", "n", "e", "o",
                                         "e", " ",  "e"};
        std::vector<int> tiles;
        int bad = -1;
        CHECK(RackTilesForSolver(rack, tiles, &bad) &&
                  tiles == std::vector<int>({13, 13, 4, 14, 4,
                                             -1, 4}),
              "racktiles: device rack with blank converts");
    }
    // A genuinely unreadable entry still fails the
    // conversion, naming its slot.
    {
        std::vector<std::string> rack = {"c", "at", "t"};
        std::vector<int> tiles;
        int bad = -1;
        CHECK(!RackTilesForSolver(rack, tiles, &bad) && bad == 1,
              "racktiles: unreadable entry rejected with index");
    }
    // The blank-rule pick over a ranked uses list: a top
    // move that spends the blank falls back to the next
    // blank-free move; no blank-free move -> -1 (END).
    CHECK(FirstBlankFreeMove({"CAt", "CAT"}) == 1 &&
              FirstBlankFreeMove({"CAT", "CAt"}) == 0 &&
              FirstBlankFreeMove({"CAt"}) == -1 &&
              FirstBlankFreeMove({}) == -1,
          "racktiles: FirstBlankFreeMove blank rule");

    // Solver level, on a synthetic two-word DAWG ({CAB,
    // CAT}) in the game's packed node format (letter bits
    // 0-4, last-sibling bit 5, end-of-word bit 7, child
    // bits 8-31; 0xFFFFFF child = no list):
    //   root -C-> -A-> -B (end) / -T (end).
    static const uint32_t kMiniNodes[] = {
        2u | (1u << 5) | (1u << 8),               // C, child 1
        0u | (1u << 5) | (2u << 8),               // A, child 2
        1u | (1u << 7) | (0xFFFFFFu << 8),        // B, end
        19u | (1u << 5) | (1u << 7) | (0xFFFFFFu << 8),  // T
    };
    solver::Dawg mini{kMiniNodes, 4};
    solver::BoardIn board;  // empty 15x15, premiums all 1
    board.start[7 * 15 + 7] = true;

    // Rack C A T + blank: the blank reaches the solver as
    // a wildcard (CAB exists and spends it), but the
    // blank-free CAT is the move that gets planned, and
    // planning it never touches the blank slot (slot 3).
    {
        std::vector<int> tiles;
        int bad = -1;
        CHECK(RackTilesForSolver({"c", "a", "t", " "}, tiles,
                                 &bad) &&
                  tiles == std::vector<int>({2, 0, 19, -1}),
              "racktiles: solver rack C A T blank converts");
        solver::Solver engine;
        std::vector<solver::Move> moves =
            engine.SolveWithDawg(board, tiles, 50, mini);
        CHECK(!moves.empty(), "racktiles: solver finds moves");
        bool cabUsesBlank = false;
        std::vector<std::string> usesList;
        for (auto& m : moves) {
            usesList.push_back(m.uses);
            if (m.word == "CAB" && MoveUsesBlank(m.uses))
                cabUsesBlank = true;
        }
        CHECK(cabUsesBlank,
              "racktiles: blank is a solver wildcard (CAB)");
        int pick = FirstBlankFreeMove(usesList);
        CHECK(pick >= 0 && moves[pick].word == "CAT",
              "racktiles: blank-free move is picked");
        int boardLetters[225];
        for (int i = 0; i < 225; ++i) boardLetters[i] = -1;
        std::vector<AutoDragStep> steps;
        std::string fail;
        bool planned = pick >= 0 &&
                       PlanMoveDrags(boardLetters, 15, 15,
                                     moves[pick].word,
                                     moves[pick].row,
                                     moves[pick].col,
                                     moves[pick].down,
                                     moves[pick].uses, tiles,
                                     steps, fail);
        bool blankUntouched = planned && steps.size() == 3;
        for (auto& st : steps)
            if (st.blank || st.rackSlot == 3)
                blankUntouched = false;
        CHECK(blankUntouched,
              "racktiles: picked move plans without the blank");
    }
    // Rack C A + blank only: CAB and CAT both exist but
    // every move spends the blank, so the pick is -1 —
    // the arm's "only blank moves" END path.
    {
        std::vector<int> tiles;
        int bad = -1;
        CHECK(RackTilesForSolver({"c", "a", " "}, tiles, &bad) &&
                  tiles == std::vector<int>({2, 0, -1}),
              "racktiles: solver rack C A blank converts");
        solver::Solver engine;
        std::vector<solver::Move> moves =
            engine.SolveWithDawg(board, tiles, 50, mini);
        std::vector<std::string> usesList;
        bool allBlank = !moves.empty();
        for (auto& m : moves) {
            usesList.push_back(m.uses);
            if (!MoveUsesBlank(m.uses)) allBlank = false;
        }
        CHECK(allBlank && FirstBlankFreeMove(usesList) == -1,
              "racktiles: only blank moves -> pick -1 (END)");
    }
}

// ---- Golden overrides + blocked squares in the solver
// (5.0.0-lab.4) ----
// A hand-built DAWG over {YARE, EAR, EAS, AT, CAT} in the
// game's packed node format (letter bits 0-4, last-sibling
// bit 5, end-of-word bit 7, child bits 8-31; 0xFFFFFF
// child = no list). Sibling lists are contiguous:
//   root:        Y(0) E(1) A(2) C(3,last)
//   Y -> A(4,last) -> R(5,last) -> E(6,end,last)
//   E -> A(7,last) -> R(8,end) S(9,end,last)
//   A -> T(10,end,last)
//   C -> A(11,last) -> T(12,end,last)
static void TestGoldenSolver() {
    static const uint32_t kGoldNodes[] = {
        24u | (4u << 8),                            // 0: Y
        4u | (7u << 8),                             // 1: E
        0u | (10u << 8),                            // 2: A
        2u | (1u << 5) | (11u << 8),                // 3: C
        0u | (1u << 5) | (5u << 8),                 // 4: A
        17u | (1u << 5) | (6u << 8),                // 5: R
        4u | (1u << 5) | (1u << 7) | (0xFFFFFFu << 8),   // 6: E end
        0u | (1u << 5) | (8u << 8),                 // 7: A
        17u | (1u << 7) | (0xFFFFFFu << 8),         // 8: R end
        18u | (1u << 5) | (1u << 7) | (0xFFFFFFu << 8),  // 9: S end
        19u | (1u << 5) | (1u << 7) | (0xFFFFFFu << 8),  // 10: T end
        0u | (1u << 5) | (12u << 8),                // 11: A
        19u | (1u << 5) | (1u << 7) | (0xFFFFFFu << 8),  // 12: T end
    };
    solver::Dawg gold{kGoldNodes, 13};
    CHECK(gold.HasWord("yare") && gold.HasWord("ear") &&
              gold.HasWord("eas") && gold.HasWord("at") &&
              gold.HasWord("cat") && !gold.HasWord("earl") &&
              !gold.HasWord("ca"),
          "golden: fixture DAWG membership");

    // (i) An existing board tile with override 20, crossed
    // by a new word in the main run, contributes 20 (not
    // its face value 1): EAR through the gilded E = 22.
    {
        solver::BoardIn b;
        b.letter[7 * 15 + 7] = 4;  // E
        b.scoreOverride[7 * 15 + 7] = 20;
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(b, {0, 17}, 50, gold);
        bool any = false, all22 = true;
        for (auto& m : moves) {
            if (m.word != "EAR") continue;
            any = true;
            if (m.score != 22) all22 = false;
        }
        CHECK(any && all22,
              "golden: existing-tile override scores 20 in "
              "the main word (EAR=22)");
        // Control: no override -> EAR = 1+1+1 = 3.
        solver::BoardIn b2;
        b2.letter[7 * 15 + 7] = 4;
        solver::Solver engine2;
        auto moves2 = engine2.SolveWithDawg(b2, {0, 17}, 50,
                                            gold);
        bool any3 = false;
        for (auto& m : moves2)
            if (m.word == "EAR" && m.score == 3) any3 = true;
        CHECK(any3, "golden: control without override (EAR=3)");
    }
    // (i-b) The same override inside a CROSS word: E
    // (override 20) above and S below the placed A; the
    // horizontal AT play scores main 2 + cross EAS
    // (20+1+1) = 24.
    {
        solver::BoardIn b;
        b.letter[6 * 15 + 6] = 4;   // E
        b.scoreOverride[6 * 15 + 6] = 20;
        b.letter[8 * 15 + 6] = 18;  // S
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(b, {0, 19}, 50, gold);
        CHECK(!moves.empty() && moves[0].word == "AT" &&
                  moves[0].score == 24,
              "golden: existing-tile override scores 20 in "
              "a cross word (AT=2+22)");
    }
    // (ii) The device fixture: a rack tile with override
    // 20 played as the E of YARE across a DW scores
    // exactly (4+1+1+20) x 2 = 52 ('yare', Adventure
    // level 15 capture).
    {
        solver::BoardIn b;
        b.start[7 * 15 + 7] = true;
        b.wm[7 * 15 + 5] = 2;  // DW under one placed tile
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(
            b, {24, 0, 17, 4}, {-1, -1, -1, 20}, 50, gold);
        CHECK(!moves.empty() && moves[0].word == "YARE" &&
                  moves[0].score == 52,
              "golden: rack override across DW scores 52 "
              "(device fixture)");
        CHECK(moves[0].usesOv == "0001",
              "golden: usesOv marks the override tile");
    }
    // (iv) The same play on a plain square with no
    // multipliers scores the override value flat:
    // 4+1+1+20 = 26; without the override it is 7.
    {
        solver::BoardIn b;
        b.start[7 * 15 + 7] = true;
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(
            b, {24, 0, 17, 4}, {-1, -1, -1, 20}, 50, gold);
        CHECK(!moves.empty() && moves[0].word == "YARE" &&
                  moves[0].score == 26,
              "golden: rack override on a plain square = 26");
        solver::Solver engine2;
        auto moves2 = engine2.SolveWithDawg(b, {24, 0, 17, 4},
                                            50, gold);
        CHECK(!moves2.empty() && moves2[0].word == "YARE" &&
                  moves2[0].score == 7 &&
                  moves2[0].usesOv == "0000",
              "golden: control without rack override = 7");
    }
    // (iii-a) A word may not pass through a blocked
    // square: horizontal EAR would place A on the blocked
    // (7,8); only the vertical EAR survives.
    {
        solver::BoardIn b;
        b.letter[7 * 15 + 7] = 4;  // E
        b.blocked[7 * 15 + 8] = true;
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(b, {0, 17}, 50, gold);
        bool vert = false, horiz = false;
        for (auto& m : moves) {
            if (m.word != "EAR") continue;
            if (m.down) vert = true; else horiz = true;
        }
        CHECK(vert && !horiz,
              "golden: blocked square stops pass-through "
              "(vertical EAR only)");
    }
    // (iii-b) A start square ringed by blocked squares
    // takes no first move at all; unblocked, CAT is found.
    {
        solver::BoardIn b;
        b.start[7 * 15 + 7] = true;
        b.blocked[7 * 15 + 6] = true;
        b.blocked[7 * 15 + 8] = true;
        b.blocked[6 * 15 + 7] = true;
        b.blocked[8 * 15 + 7] = true;
        solver::Solver engine;
        auto moves = engine.SolveWithDawg(b, {2, 0, 19}, 50,
                                          gold);
        CHECK(moves.empty(),
              "golden: blocked ring around start -> no moves");
        solver::BoardIn b2;
        b2.start[7 * 15 + 7] = true;
        solver::Solver engine2;
        auto moves2 = engine2.SolveWithDawg(b2, {2, 0, 19}, 50,
                                            gold);
        bool cat = false;
        for (auto& m : moves2)
            if (m.word == "CAT") cat = true;
        CHECK(cat, "golden: control — CAT found unblocked");
    }
}

// ---- Blank picker (4.7.50 probe -> 4.7.51 full path) ----
// The pure decisions: the candidate-name matcher for the
// scene walk, the routing decision over the solver's
// ranked list, the blank-assigned letters, and the
// picker drag order.
static void TestBlankProbe() {
    using namespace lab;
    // Candidate matcher: picker-shaped names and
    // single-letter button names match; ordinary footer
    // names do not.
    CHECK(ProbeCandidateName("LetterPicker"),
          "blankprobe: matcher takes LetterPicker");
    CHECK(ProbeCandidateName("BlankTileLetter_a"),
          "blankprobe: matcher takes BlankTileLetter_a");
    CHECK(ProbeCandidateName("BlankTileVM"),
          "blankprobe: matcher takes BlankTileVM");
    CHECK(ProbeCandidateName("Q"),
          "blankprobe: matcher takes single letter Q");
    CHECK(!ProbeCandidateName("ShuffleRecall") &&
              !ProbeCandidateName("Submit"),
          "blankprobe: matcher rejects ShuffleRecall/Submit");
    CHECK(!ProbeCandidateName(""),
          "blankprobe: matcher rejects the empty name");

    // Routing decision (4.7.51): only the TOP move's
    // blank spends count. Exactly one spend routes to
    // the picker path — with the live check on, only
    // when the top move passes it. Two spends never
    // route (no double picker rounds); a blank move
    // ranked second, below a blank-free top, never
    // routes either: the decision reads the top only.
    CHECK(RouteBlankTopMove(1, false, false) ==
              BlankTopRoute::kPickerPath,
          "blankpicker: one spend, livecheck off -> picker");
    CHECK(RouteBlankTopMove(1, true, true) ==
              BlankTopRoute::kPickerPath,
          "blankpicker: one spend passing livecheck -> picker");
    CHECK(RouteBlankTopMove(1, true, false) ==
              BlankTopRoute::kPlayNormally,
          "blankpicker: one spend failing livecheck -> normal");
    CHECK(RouteBlankTopMove(2, false, true) ==
              BlankTopRoute::kPlayNormally &&
              RouteBlankTopMove(2, true, true) ==
                  BlankTopRoute::kPlayNormally,
          "blankpicker: two spends -> normal (fallback)");
    CHECK(RouteBlankTopMove(0, false, true) ==
              BlankTopRoute::kPlayNormally,
          "blankpicker: no spends -> normal");
    {
        std::vector<std::string> usesList = {"CAT", "CAt"};
        int spends = (int)BlankAssignedLetters(usesList[0]).size();
        CHECK(RouteBlankTopMove(spends, false, true) ==
                  BlankTopRoute::kPlayNormally,
              "blankpicker: second-ranked blank -> normal");
    }

    // The letters the solver assigned to the blank spends.
    CHECK(BlankAssignedLetters("CAt") == "T" &&
              BlankAssignedLetters("CAT").empty() &&
              BlankAssignedLetters("cAB") == "C" &&
              BlankAssignedLetters("caB") == "CA",
          "blankprobe: assigned letters from uses strings");

    // Drag order: non-blank steps in plan order, then the
    // FIRST blank step; a second blank step is skipped.
    {
        std::vector<AutoDragStep> steps(4);
        steps[0].blank = false;
        steps[1].blank = true;
        steps[2].blank = false;
        steps[3].blank = true;
        CHECK(BlankProbeDragOrder(steps) ==
                  std::vector<int>({0, 2, 1}),
              "blankprobe: order non-blanks then first blank");
    }
    {
        std::vector<AutoDragStep> steps(2);
        steps[0].blank = false;
        steps[1].blank = false;
        CHECK(BlankProbeDragOrder(steps) ==
                  std::vector<int>({0, 1}),
              "blankprobe: blank-free order is plan order");
    }
}

// ---- Picker letter identification (4.7.51) ----
// The deep walk's candidates are Grid's direct children
// with walked pixels. Identification is name first
// (exact or delimited-token), grid order second (a clean
// 26-candidate reading-order grid), and neither firing
// means not identified — never a guess.
static void TestPickerIdentify() {
    using namespace lab;
    // Name matching: exact and delimited-token forms.
    CHECK(PickerNameMatchesLetter("G", 'G'),
          "pickerid: exact single letter");
    CHECK(PickerNameMatchesLetter(" G ", 'G'),
          "pickerid: trimmed single letter");
    CHECK(PickerNameMatchesLetter("Letter_G", 'G'),
          "pickerid: token suffix Letter_G");
    CHECK(PickerNameMatchesLetter("Tile_G", 'G'),
          "pickerid: token suffix Tile_G");
    CHECK(PickerNameMatchesLetter("G_Button", 'G'),
          "pickerid: token prefix G_Button");
    CHECK(PickerNameMatchesLetter("letter-g", 'G'),
          "pickerid: lowercase dash token");
    CHECK(PickerNameMatchesLetter("Btn.Q", 'Q'),
          "pickerid: dot-delimited token");
    // False positives: a letter that merely starts a
    // longer token, or is glued to other characters,
    // never identifies.
    CHECK(!PickerNameMatchesLetter("Gold", 'G'),
          "pickerid: Gold is not G");
    CHECK(!PickerNameMatchesLetter("Grid", 'G'),
          "pickerid: Grid is not G");
    CHECK(!PickerNameMatchesLetter("LetterG", 'G'),
          "pickerid: LetterG is not G");
    CHECK(!PickerNameMatchesLetter("G2", 'G'),
          "pickerid: G2 is not G");
    CHECK(!PickerNameMatchesLetter("BG_Image", 'G'),
          "pickerid: BG_Image is not G");
    CHECK(!PickerNameMatchesLetter("", 'G') &&
              !PickerNameMatchesLetter("   ", 'G'),
          "pickerid: empty names match nothing");
    CHECK(!PickerNameMatchesLetter("Letter_G", 'A'),
          "pickerid: Letter_G is not A");

    // Identification by name over a full named grid, in
    // a scrambled child order: every letter resolves to
    // its own button via method=name.
    {
        std::vector<PickerCandidate> cands;
        for (int i = 0; i < 26; ++i) {
            int src = (i * 7) % 26;  // a fixed scramble
            PickerCandidate c;
            c.name = std::string("Letter_") + (char)('A' + src);
            c.px = 100 + i * 10;
            c.py = 200;
            cands.push_back(c);
        }
        bool allOk = true;
        for (int l = 0; l < 26; ++l) {
            PickerPick p =
                IdentifyPickerLetter(cands, (char)('A' + l));
            if (!p.found || std::string(p.method) != "name" ||
                cands[p.index].name !=
                    std::string("Letter_") + (char)('A' + l))
                allOk = false;
        }
        CHECK(allOk,
              "pickerid: named grid resolves all letters by name");
    }
    // An ambiguous name match (two buttons claim the
    // letter) does not identify by name; with pixels that
    // form no clean grid either, the letter is not
    // identified at all.
    {
        std::vector<PickerCandidate> cands;
        PickerCandidate a{"Letter_G", 10, 10}, b{"Tile_G", 20, 10};
        cands = {a, b};
        PickerPick p = IdentifyPickerLetter(cands, 'G');
        CHECK(!p.found,
              "pickerid: ambiguous names + no grid -> not found");
    }

    // Identification by grid order: 26 generically named
    // candidates on a clean synthetic grid (5 per row,
    // Z centred), in a scrambled child order. Every
    // letter resolves via method=grid to the candidate
    // sitting at its reading-order cell.
    auto makeGrid = [](bool scramble) {
        std::vector<PickerCandidate> cells;
        for (int i = 0; i < 26; ++i) {
            int row = i / 5, col = i % 5;
            PickerCandidate c;
            c.name = "Tile";
            c.px = row == 5 ? 400.0 : 100.0 + col * 150.0;
            c.py = 200.0 + row * 150.0;
            cells.push_back(c);
        }
        if (!scramble) return cells;
        std::vector<PickerCandidate> out;
        for (int i = 0; i < 26; ++i)
            out.push_back(cells[(i * 11 + 3) % 26]);
        return out;
    };
    {
        std::vector<PickerCandidate> cells = makeGrid(false);
        std::vector<PickerCandidate> cands = makeGrid(true);
        bool allOk = true;
        for (int l = 0; l < 26; ++l) {
            PickerPick p =
                IdentifyPickerLetter(cands, (char)('A' + l));
            if (!p.found || std::string(p.method) != "grid" ||
                cands[p.index].px != cells[l].px ||
                cands[p.index].py != cells[l].py)
                allOk = false;
        }
        CHECK(allOk,
              "pickerid: clean grid resolves all letters by grid");
    }
    // Grid rejections: the set must be exactly 26, fully
    // positioned, and cleanly gridded.
    {
        std::vector<PickerCandidate> cands = makeGrid(true);
        cands.pop_back();
        int gi = -2;
        CHECK(!PickerGridPick(cands, 'A', &gi),
              "pickerid: 25 candidates -> no grid pick");
    }
    {
        std::vector<PickerCandidate> cands = makeGrid(true);
        cands[3].px = -1;  // one unpositioned button
        int gi = -2;
        CHECK(!PickerGridPick(cands, 'A', &gi),
              "pickerid: unpositioned candidate -> no grid pick");
    }
    {
        // One row-2 button pulled up into row 1: the row
        // sizes come out 6/4/... — not the picker grid.
        std::vector<PickerCandidate> cands = makeGrid(false);
        cands[5].py = cands[0].py;
        int gi = -2;
        CHECK(!PickerGridPick(cands, 'F', &gi),
              "pickerid: wrong row sizes -> no grid pick");
    }
    {
        // Everything on one line: no row spread at all.
        std::vector<PickerCandidate> cands = makeGrid(false);
        for (auto& c : cands) c.py = 200.0;
        int gi = -2;
        CHECK(!PickerGridPick(cands, 'A', &gi),
              "pickerid: single row -> no grid pick");
    }
    {
        // Z dragged off-centre: not the picker's grid.
        std::vector<PickerCandidate> cands = makeGrid(false);
        cands[25].px = 100.0;
        int gi = -2;
        CHECK(!PickerGridPick(cands, 'Z', &gi),
              "pickerid: off-centre Z -> no grid pick");
    }

    // Candidate filtering (4.7.52) over the verbatim
    // 4.7.51 device fixture: the Grid's 27 direct
    // children — 26 'Cell(Clone)' buttons on the walked
    // lattice (columns 191.9/365.9/540.0/714.1/888.1,
    // rows 751.1/911.9/1072.7/1233.5/1394.2, the Z
    // clone at (540.0,1555.0)) plus the prefab template
    // 'Cell' at (230.2,736.4), in the device's child
    // order (clones first, template last). Unfiltered,
    // the 27 identified nothing on device; filtered to
    // the clones, the letters resolve by grid.
    auto deviceCands = [](bool withTemplate, int cloneCount) {
        static const double kCols[5] = {191.9, 365.9, 540.0,
                                        714.1, 888.1};
        static const double kRows[5] = {751.1, 911.9, 1072.7,
                                        1233.5, 1394.2};
        std::vector<PickerCandidate> out;
        for (int i = 0; i < cloneCount && i < 26; ++i) {
            PickerCandidate c;
            c.name = "Cell(Clone)";
            if (i == 25) {
                c.px = 540.0;
                c.py = 1555.0;
            } else {
                c.px = kCols[i % 5];
                c.py = kRows[i / 5];
            }
            out.push_back(c);
        }
        if (withTemplate) {
            PickerCandidate t;
            t.name = "Cell";
            t.px = 230.2;
            t.py = 736.4;
            out.push_back(t);
        }
        return out;
    };
    {
        std::vector<PickerCandidate> all = deviceCands(true, 26);
        PickerCandidateFilter f = FilterPickerCandidates(all);
        CHECK(f.total == 27 && f.clones == 26 && f.using_ == 26,
              "pickerfilter: device set counts 27/26/26");
        PickerPick g = IdentifyPickerLetter(f.cands, 'G');
        CHECK(g.found && std::string(g.method) == "grid" &&
                  f.cands[g.index].px == 365.9 &&
                  f.cands[g.index].py == 911.9,
              "pickerfilter: device G by grid at (365.9,911.9)");
        PickerPick a = IdentifyPickerLetter(f.cands, 'A');
        CHECK(a.found && f.cands[a.index].px == 191.9 &&
                  f.cands[a.index].py == 751.1,
              "pickerfilter: device A at (191.9,751.1)");
        PickerPick z = IdentifyPickerLetter(f.cands, 'Z');
        CHECK(z.found && f.cands[z.index].px == 540.0 &&
                  f.cands[z.index].py == 1555.0,
              "pickerfilter: device Z at (540.0,1555.0)");
        // The unfiltered 27 (the 4.7.51 behaviour)
        // identify nothing.
        PickerPick raw = IdentifyPickerLetter(all, 'G');
        CHECK(!raw.found,
              "pickerfilter: unfiltered 27 -> not found");
    }
    {
        // No clones at all: the fallback keeps every
        // direct child, and the same lattice identifies.
        std::vector<PickerCandidate> all = deviceCands(false, 26);
        for (auto& c : all) c.name = "Cell";
        PickerCandidateFilter f = FilterPickerCandidates(all);
        CHECK(f.total == 26 && f.clones == 0 && f.using_ == 26,
              "pickerfilter: no-clone fallback keeps all");
        PickerPick g = IdentifyPickerLetter(f.cands, 'G');
        CHECK(g.found && std::string(g.method) == "grid" &&
                  f.cands[g.index].px == 365.9 &&
                  f.cands[g.index].py == 911.9,
              "pickerfilter: no-clone set still identifies G");
    }
    {
        // 25 clones + template: the filtered set is 25,
        // which is not the picker's 26 — no
        // identification, same END behaviour as before.
        std::vector<PickerCandidate> all = deviceCands(true, 25);
        PickerCandidateFilter f = FilterPickerCandidates(all);
        CHECK(f.total == 26 && f.clones == 25 && f.using_ == 25,
              "pickerfilter: 25 clones + template counts");
        PickerPick g = IdentifyPickerLetter(f.cands, 'G');
        CHECK(!g.found,
              "pickerfilter: 25 clones -> not found");
    }
}


// ---- v2 additions: generated model + Daily Puzzle solver ----

static void TestModel() {
    CHECK(model::LiveDawgNodes(10) == 244887, "model: live nodes en_naspa");
    CHECK(model::LiveDawgNodes(2) == 343506, "model: live nodes en_gb");
    CHECK(model::LiveDawgNodes(1) == 206629, "model: live nodes en_us");
    CHECK(model::LiveDawgNodes(99) == -1, "model: live nodes unknown locale");
    CHECK(model::kModeAdventure == 8 && model::kModeDailyPuzzle == 6 &&
              model::kModeSitNGo == 3 && model::kModeModern == 1 &&
              model::kModeClassic == 0,
          "model: GameMode table");
    CHECK(model::kTypeScrabble == 6 && model::kTypeTumbler == 7 &&
              model::kTypeWordFind == 8 && model::kTypeAnagram == 9,
          "model: GameType table");
    CHECK(model::kSolverDawgWordsNaspa == 196601 &&
              model::kSolverDawgWordsGb == 280887 &&
              model::kSolverDawgWordsUs == 161818,
          "model: solver dawg word counts");
    CHECK(kDawgNaspaCount == model::kSolverDawgNodesNaspa &&
              kDawgGbCount == model::kSolverDawgNodesGb &&
              kDawgUsCount == model::kSolverDawgNodesUs,
          "model: solver dawg node counts match linked tables");
}

static bool HasSugg(const std::vector<dailypuzzle::Suggestion>& v,
                    const char* w, int score) {
    for (const auto& s : v)
        if (s.word == w) return s.score == score;
    return false;
}

static void TestDailyPuzzle() {
    using namespace dailypuzzle;
    // Device fixture (2026-11-30 session): wheel i t e m s with
    // face scores 1 1 1 3 1; the 18 required words with the
    // parcel's own preset scores; accepted sizes {3,4,5}.
    Input in;
    in.wheel = {{8, 1}, {19, 1}, {4, 1}, {12, 3}, {18, 1}};  // i t e m s
    in.acceptedSizes = {3, 4, 5};
    in.required = {{"emit", 6}, {"emits", 7}, {"item", 6}, {"items", 10},
                   {"met", 6},  {"mist", 6},  {"mite", 6}, {"mites", 7},
                   {"semi", 6}, {"set", 4},   {"sim", 5},  {"sit", 6},
                   {"smite", 7}, {"stem", 6}, {"tie", 3},  {"ties", 5},
                   {"times", 7}, {"its", 5}};
    solver::Dawg dawg = solver::DawgForDict(solver::kDictNaspa);
    Result r = Solve(in, dawg);
    CHECK(r.requiredTotal == 18 && r.requiredFound == 0,
          "dp: totals with nothing played");
    CHECK((int)r.missingRequired.size() == 18,
          "dp: all required suggested when unplayed");
    CHECK(!r.missingRequired.empty() &&
              r.missingRequired[0].word == "ITEMS" &&
              r.missingRequired[0].score == 10,
          "dp: top required is ITEMS at its preset 10");
    // Bonus words the game itself accepted that day, at exactly
    // their letter sums.
    CHECK(HasSugg(r.bonus, "MES", 5), "dp: bonus MES = 5");
    CHECK(HasSugg(r.bonus, "TIME", 6), "dp: bonus TIME = 6");
    CHECK(HasSugg(r.bonus, "SITE", 4), "dp: bonus SITE = 4");
    CHECK(HasSugg(r.bonus, "MIS", 5), "dp: bonus MIS = 5");
    CHECK(HasSugg(r.bonus, "TIS", 3), "dp: bonus TIS = 3");
    CHECK(HasSugg(r.bonus, "STIM", 6), "dp: bonus STIM = 6");
    CHECK(HasSugg(r.bonus, "STIME", 7), "dp: bonus STIME = 7");
    CHECK(HasSugg(r.bonus, "EMS", 5), "dp: bonus EMS = 5");
    CHECK(HasSugg(r.bonus, "EST", 3), "dp: bonus EST = 3");
    CHECK(HasSugg(r.bonus, "ISM", 5), "dp: bonus ISM = 5");
    CHECK(HasSugg(r.bonus, "TES", 3), "dp: bonus TES = 3");
    // Required words never double as bonus suggestions.
    CHECK(!HasSugg(r.bonus, "SET", 4) && !HasSugg(r.bonus, "ITEMS", 10),
          "dp: required words excluded from bonus");
    // Played words drop out of both lists.
    in.playedRequired = {"items", "emit"};
    in.playedBonus = {"mes"};
    Result r2 = Solve(in, dawg);
    CHECK(r2.requiredFound == 2 && (int)r2.missingRequired.size() == 16,
          "dp: played required removed");
    CHECK(!HasSugg(r2.bonus, "MES", 5), "dp: played bonus removed");
    // Multiset discipline: only one S on the wheel, so no word
    // needing two S's may appear.
    bool noDoubleS = true;
    for (const auto& s : r.bonus) {
        int cnt = 0;
        for (char c : s.word) if (c == 'S') cnt++;
        if (cnt > 1) noDoubleS = false;
    }
    CHECK(noDoubleS, "dp: wheel multiset respected");
}

int main() {
    TestParser();
    TestSwitches();
    TestMapsParsing();
    TestShotGate();
    TestShotNames();
    TestSettleGate();
    TestDwellGate();
    TestStableSigGate();
    TestTapGeometry();
    TestTapHeadsReady();
    TestDragGeometry();
    TestDropTargetPick();
    TestWordDragCadence();
    TestAutoplayCadence();
    TestAutoplayLoop();
    TestSessionIdCheck();
    TestWordDragGeometry();
    TestWfWalkBudget();
    TestWfLadder();
    TestAdvFormatting();
    TestSpecialSquares();
    TestAutoplayPlan();
    TestSpeedtest();
    TestLiveDict();
    TestRackTiles();
    TestGoldenSolver();
    TestBlankProbe();
    TestPickerIdentify();
    TestModel();
    TestDailyPuzzle();
    std::printf("---\n%d passed, %d failed\n", passes, failures);
    return failures == 0 ? 0 : 1;
}
