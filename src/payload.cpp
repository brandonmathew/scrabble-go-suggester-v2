// Stage 1 CLEAN lab lib — experiment data collection ONLY.
//
// A brand-new, self-contained payload built from scratch for
// Brandon's Stage 1 experiment programme. It contains:
//   * the Unity/IL2CPP resolver (resolver.hpp — the one carry-over),
//   * a bootstrap + file logger (lab.log),
//   * remote experiment arming: it polls experiments.json on the
//     LAB repo (sgsuggest-lab) over the Java HttpsURLConnection
//     bridge — no curl, no native TLS stack,
//   * screenshot capture plumbing (eglSwapBuffers GOT hook used
//     ONLY to read frames; no UI, no overlay),
//   * the experiments, re-implemented on the resolver: census /
//     worddrop / placement / dailypuzzle are read-only; the two
//     batch-2 GATE experiments (taptest / submittest, 4.7.25) are
//     active tests — taptest synthesizes taps
//     through the original nativeInjectEvent (whose function
//     this lib inline-hooks with a pass-through hook — the
//     product's A64HookFunction mechanism; the registration-slot
//     patch the lab used at the time never intercepted, proven
//     on device in the 4.7.27–4.7.33 rounds), and
//     submittest makes the lab's ONE write invocation
//     (WordSubmission.Submit with the game's own hinter solution),
//     which Brandon explicitly opened on 2026-11-30: "The submit
//     test should also be in the experiments." The dragtest
//     (4.7.30) extends the same synthesized-input route to
//     placement drags, and worddrag (4.7.35) to WordFind path
//     drags at a config-set cadence — Brandon's direction:
//     Word Drop is timed, so the drag must be as fast as it can
//     be while staying accurate; worddrag finds the floor.
//     The wfprobe (4.7.36, v2 in 4.7.37, v3 in 4.7.38) is
//     log-only: worddrag's screenshot-fitted tile grid was
//     rejected by Brandon ("Find the positions properly,
//     not just use screenshots"), so wfprobe walks the
//     game's own scene registry (ScrabbleNavigationService
//     ._loadedScenes) to the live WordFindVM. Round 1
//     proved the registry chain on device but the board
//     VM's _rectTransform field read unreadable, so v2
//     went through the live Component.get_transform route
//     for the board's real corners and bracketed a
//     get_childCount on both the board VM and the scene
//     VM. Round 2 (device, 2026-11-30) proved the live
//     transform route AND both childCount hops, so v3
//     takes the descent itself: an iterative, budget-
//     bounded Transform walk from the board VM that finds
//     every WordFindTileVM, reads each tile's own rect
//     (the collider rect the game's drag raycast uses
//     first) and projects its centre through the game's
//     own drag camera. A tiles-present gate keeps the run
//     (and its screenshot) from firing before the tiles
//     have dropped in.
//     4.7.39 is a DIAGNOSTIC build of the v3 code, nothing
//     else changed: the v3 device run (2026-11-30) crashed
//     inside WfReadCorners on the board transform — the
//     log ended after the "boardtf" line with neither the
//     corners line nor its FAILED line written — so the
//     corners path (scratch setup, class check, gchandle
//     target, the direct GetWorldCorners call, the array
//     readback) now carries flushed "wfdiag:" checkpoints
//     around every sub-step, plus a returned-ok line at
//     the board call site. If the crash reproduces, the
//     last wfdiag line names the faulting sub-step.
//     4.7.40 (wfprobe v3.1): the 4.7.39 diagnostic ran the
//     whole corners path CLEAN with tiles present on a
//     settled board — the v3 crash is intermittent,
//     consistent with firing during the board's
//     spawn/settle animation — so the fire gate becomes a
//     board-settle gate (the board's 49 tile letters
//     unchanged for >= 3 s, lab::StableSigGate) and the
//     descent is un-guarded at last: the Transform child
//     accessor resolves under its real name, GetChild
//     (4.7.38/39 looked up "get_child", got null, and the
//     descent guard skipped every run). All wfdiag
//     checkpoints are kept exactly as-is.
//     4.7.41 adds ONE combined experiment, wffull, and
//     changes nothing else's behaviour: Word Drop arena
//     entries cost Brandon 12 gems each, so wffull is
//     designed as the LAST Word Drop run — wfprobe's
//     settle gate + scene chain + descent (now shared,
//     log-tag-parameterized code) builds the tile table
//     in phase 1, then the cadence ladder
//     (lab::WfLadder: 100/66/50/33/25/17 ms, one
//     confirmation per failed cadence, <= 8 attempts)
//     drags the hinter's current top word with worddrag's
//     gesture at each cadence inside the SAME round,
//     refreshing the table by re-descent before every
//     attempt. Every line is flushed as it is written,
//     so a crash anywhere leaves everything collected
//     up to that point on disk.
//     4.7.42 extends ONE experiment, placement, with an
//     Adventure data block, and changes nothing else's
//     behaviour: when the placement session's module list
//     contains AdventuresGameModule, the tick additionally
//     logs the Adventure parcels the placement experiment
//     never read (RESEARCH-ADVENTURE-DEEP.md §7) — the
//     AdventureDataParcel (identity, quarantine, rack
//     curation), golden tiles + board ScoreOverrides, the
//     premium-generator and random-premium parcels, the
//     win-condition parcels (conditions, target score,
//     turn limit, finish line), the daily-points scalar,
//     the metagame parcel, the game-rules TurnCount, and
//     hearts via the AdventuresService service layer.
//     Cadence: once when an Adventure session is first
//     detected, then once per completed turn (the parcel
//     Actions count changing), aligned with the v2
//     per-action lines.
//     4.7.43 extends ONE experiment, placement, with a
//     per-square Template dump, and changes nothing else's
//     behaviour: every squares dump (session start + each
//     completed turn) gains one "placement: specials" line
//     grouping the board indexes of the special
//     SquareTemplates (generator / flying / golden /
//     adventure premium / random / finish line, plus any
//     other non-default value), read from the client
//     SquareModels behind the service's DefaultSquares /
//     CustomSquares dictionaries. The generator parcel's
//     BoardIndexes read null on device even in sessions
//     where floating premiums demonstrably spawned — the
//     generator squares live in these layout templates,
//     not the parcel, so this is the grounded source for
//     ALL special squares. The Template offset resolves
//     BY NAME (dump: <Template>k__BackingField @0x18 on
//     SquareModel); if it cannot be resolved the line is
//     "placement: specials <unreadable: template field>",
//     once per session — never a guessed offset.
//     4.7.44 adds ONE new experiment, autoplay, and changes
//     nothing else's behaviour: Brandon directed a functional
//     prototype test of the Submit-button auto-play route —
//     "build a lab version that has the autoplay, and the
//     solver, and then we try to make it auto place the top
//     word and submit it" — run on a Zoey match (player vs
//     bot, free, no clock). The experiment detects a plain
//     placement game on the local turn (the dragtest gate,
//     Adventures sessions excluded), first hunts the Submit
//     button in the game's own objects (navigation service
//     -> loaded BoardScene -> ScrabbleFooterVM @0x30 on
//     BoardScene -> a bounded, bracketed Transform descent
//     logging every node's name / world position / projected
//     pixel; the node whose name contains "submit" is the
//     tap target — no match aborts the arm unfired), then
//     solves with the product solver, drags the top
//     blank-free move tile by tile with the device-proven
//     drag recipe (per-drag drop-target re-checks: list
//     count unchanged, slot pixel within 6 px of plan),
//     requires SubmitAvailable == 1, taps the hunted button,
//     and verifies from the parcel Actions log whether a
//     PlayTilesAction with the planned word landed, with
//     its awarded score. This is the lab's SECOND Brandon-
//     ordered purity exception (see below): the product
//     placement solver + DAWG tables are compiled in for
//     this experiment only.
//     4.7.45 fixes the autoplay verdict and adds ONE new
//     experiment, speedtest. The verdict fix (autoplay AND
//     speedtest): a PlayTilesAction's PlayedWord.Score is
//     only that word's own score — the 4.7.44 device run's
//     FIX entry read 39 of the 46 the game awarded, the
//     rest being the cross words (EF 5 + TI 2) — so the
//     verdict now SUMS every PlayedWord entry of the new
//     action and passes only when the planned word is among
//     the entries AND the sum equals the prediction.
//     speedtest is Brandon's drag-speed ladder on the
//     autoplay machinery: "test multiple speed rates, one
//     after the other, in increments of 5, until it couldnt
//     place the word" — one arm plays a whole ladder across
//     successive turns of one plain placement game, one
//     rate per turn (45, 40, ..., 5 ms; 50 ms is already
//     device-proven), where the rate is ONLY the drag
//     gesture's MOVE interval (18 MOVEs and the 250 ms
//     pre-UP hold are unchanged). Each turn re-hunts the
//     Submit and recall (ShuffleRecall) nodes, solves,
//     drags at the rate, and renders the fixed verdict; a
//     pass advances, the first fail recalls the placed
//     tiles, logs the FLOOR line (lastPass / failedAt) and
//     ends the arm, as does a pass at 5 ms (floor <= 5), a
//     turn wait over 240 s, a session change, or a turn
//     with no playable move.
//     4.7.46 changes ONE experiment, autoplay, and nothing
//     else's behaviour: the arm no longer stops after its
//     first play. The 4.7.45 device run fired once
//     perfectly (QIGONG, awarded 34 == predicted 34) and
//     then went silent — the verdict set the terminal
//     stage, so the next turn never fired and only a
//     relaunch re-armed it. Brandon's expectation (and
//     the product behaviour) is that autoplay plays EVERY
//     turn, so the verdict now loops back to the wait
//     state (lab::AutoplayLoop) and the arm plays
//     successive turns of the SAME game session at ONE
//     fixed drag cadence read from the config's "ms"
//     field (lab::ParseAutoplayCadenceMs: default the
//     proven 50 ms, clamp 10..500; logged once per arm —
//     changing the speed is a config flip away and back,
//     no rebuild). Stop conditions, each logged as
//     "autoplay: END reason=<...>": a failed turn (drag
//     abort, SubmitAvailable != 1, verdict word absent /
//     sum mismatch, no action after the submit tap —
//     placed-but-unsubmitted tiles are recalled via the
//     ShuffleRecall node first, speedtest's logic), the
//     game session changing or staying unfindable for
//     60 s (he left the game; a bot's turn is not gone
//     time — the session parcel still resolves then), no
//     legal / only-blank moves, or 40 turns played.
//     4.7.47 fixes ONE thing in autoplay: the session
//     identity. The 4.7.46 device run played turn 1
//     perfectly (BULIMIA, awarded 26 == predicted), logged
//     "turn 1 complete", waited correctly on the bot's
//     turn — then ended the arm with "game session
//     changed" 4 s later. The guard compared the session
//     PARCEL POINTER, but when the opponent's move lands
//     the game swaps in a fresh parcel object for the SAME
//     game, so the pointer churns mid-game. The identity
//     is now the game's stable GameId — BaseGameDto
//     .GameId, a string at <GameId>k__BackingField @0x10
//     (ProtoMember 1), reached via BoardModel.GameDto
//     @0xB8 and read in DragSnapshot ahead of the turn
//     gate — captured at the arm's first live snapshot
//     ("autoplay: session id=%s") and compared BY VALUE
//     (lab::CheckSessionId): "game session changed" fires
//     only when a snapshot resolves a DIFFERENT non-empty
//     id. Pointer changes are ignored entirely; an
//     unreadable id logs once ("autoplay: session id
//     unavailable - session-change detection off") and
//     disables the check — never a pointer fallback; the
//     60 s no-longer-live rule still protects the arm.
//     Everything else is behaviour-identical to 4.7.46.
//     4.7.48 changes ONE experiment, autoplay, and nothing
//     else's behaviour: every planned move is now verified
//     against the dictionary the game ACTUALLY LOADED
//     before any tile is dragged. The 4.7.47 device run
//     placed LOOBY — present in all three shipped
//     wordlists, which are byte-identical decodes of the
//     game's shipped bundles — and the game's local
//     validation still kept SubmitAvailable at 0. The
//     bundle system can hold a downloaded revision on the
//     device that differs from the APK snapshot, so the
//     solver's lists cannot be trusted as the game's
//     truth. Once per session the arm now walks
//     BoardModel.GameDictionary (@0x170) ->
//     DictionaryManager -> DictionaryRepository (@0x10)
//     -> DawgDictionary -> its Dawg, logs the fingerprint
//     ("autoplay: dict locale=.. dawgLocale=.. numNodes=..
//     expected=.. match=..", expected = the shipped node
//     count for the locale), and caches the Dawg's whole
//     node array. Per turn, after the solver ranks its
//     moves and the blank rule has had its say, each
//     candidate's main word AND every cross word it forms
//     are tested against the cached LIVE nodes
//     (lab::CheckMoveAgainstLiveDawg — a walk mirroring
//     the game's own Dawg.HasWord over the same packed
//     node format decode_dawg.py decodes): a failing
//     candidate is logged and skipped for the next-ranked
//     move, and if the whole list fails the arm ends with
//     "autoplay: END reason=no move passes the live
//     dictionary". If the chain cannot be read (or the
//     array length disagrees with the Dawg's node count)
//     the arm logs "autoplay: dict chain unreadable -
//     livecheck off" once and behaves exactly as 4.7.47.
//     Speedtest is untouched: it runs the shared cycle
//     with the live check off.
//     4.7.49 fixes ONE thing in the shared autoplay/
//     speedtest cycle: a blank in the rack no longer
//     aborts the arm. The 4.7.48 device run played LOOBY
//     on turn 1, then turn 2's rack read
//     [n,n,e,o,e, ,e] — the parcel encodes a blank tile
//     as a single-space string — and the cycle's rack
//     conversion accepted only an empty string or a
//     single letter, so it logged "ABORT rack tile ' '
//     unreadable" and ended the arm BEFORE solving, even
//     though blank-free moves existed. The conversion is
//     now lab::RackTilesForSolver (lab_core.hpp): an
//     empty or spaces-only string is a blank and reaches
//     the solver as -1, its wildcard encoding; only a
//     genuinely unreadable entry (anything that is
//     neither a blank nor a single letter) still aborts
//     with the same line. The blank rule then governs as
//     before: blank-free moves are playable, a top move
//     that spends the blank falls back to the best
//     blank-free move (the pick is
//     lab::FirstBlankFreeMove), and if only blank moves
//     exist the arm ends — the letter picker stays out
//     of scope. Everything else is behaviour-identical
//     to 4.7.48.
//     4.7.50 added the blank-picker PROBE to autoplay
//     (Brandon, 2026-11-30: "Teach it to use the wild
//     card too"): when the solver's top move spent the
//     blank, the cycle dragged the move's other tiles,
//     dropped the blank last, and walked the BoardScene
//     subtree to map the game's letter picker without
//     touching it. The probe's device run (2026-12-01)
//     proved the picker's live structure: BoardScene ->
//     'Scrabble_BlankTile' -> 'Content' -> 'Tiles' ->
//     'Grid', with the letter buttons as Grid's direct
//     children (below the probe walk's depth cap).
//     4.7.51 replaces the observe-only probe with the
//     full path: when the top move spends the blank
//     exactly once (and, with the 4.7.48 live check on,
//     the loaded dictionary accepts it —
//     lab::RouteBlankTopMove), the cycle drags every
//     non-blank tile in plan order, drops the blank LAST
//     (lab::BlankProbeDragOrder), waits ~1.5 s, logs
//     SubmitAvailable, deep-walks the Grid subtree
//     (AutoPickerDeepWalk; Grid's direct children are
//     the letter-button candidates, pixels from their
//     own transforms through the game's camera),
//     identifies the needed letter's button
//     (lab::IdentifyPickerLetter — by name, else by the
//     walked pixels' reading-order grid), taps it with
//     the V2 tap, and — once SubmitAvailable reads 1 —
//     taps Submit and lets the caller's verdict judge
//     the play (planned word + summed awarded score),
//     then the loop continues. Identification failure
//     ends the arm with the tiles left placed (no tap,
//     no submit, no recall). A top move spending the
//     blank TWICE keeps the old fallback: blank-free
//     alternative, else the arm ends naming the double
//     wild-card use — two picker rounds are not
//     attempted. All positions come from the game's own
//     transforms projected through its camera, as
//     everywhere in the lab; screenshots are evidence
//     only, never a measurement source. A blank-free
//     top move plays exactly as 4.7.49, and speedtest
//     never routes to the picker. Everything else is
//     behaviour-identical to 4.7.50.
//
// It contains NO product code: no licensing, no tiers, no solvers,
// no dictionaries, no menu, no highlight, no bug report — with TWO
// exceptions Brandon explicitly ordered: (1) on 2026-11-30, the
// ads pin (see the AdsPin section below), which keeps the
// profile's ads-expiration pinned to DateTime.MaxValue so no ads
// show while the lab is in use; (2) in 4.7.44, the product
// placement solver + its DAWG tables (src/solver.hpp,
// src/dawg_*.cpp), carried in ONLY so the autoplay experiment can
// solve — no menu, no licensing, no tiers ride along. Once Stage
// 1 data collection is complete this lib is disposable.
//
// Delivery ABI (unchanged): the lab stub dlopens this payload and
// calls SgPayloadInit(JavaVM*, void*).

#include <jni.h>
#include <pthread.h>

#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <sys/stat.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "got_hook.hpp"
#include "core.hpp"
#include "native_finder.hpp"
#include "And64InlineHook.hpp"
#include "resolver.hpp"
#include "sgobf.h"
#include "solver.hpp"

// ---- v2 shell forward declarations (defined in the v2
// shell section before the tick loop) ----
static void V2SetAdventureSession(bool adv);
static void V2RenderFrame(int w, int h);
static void V2FeedInput(JNIEnv* env, jobject ev);
static bool V2AutoplayWanted();
static void V2ScoreMismatchNotify();
static void V2LicenseInit();


using namespace lab;

#ifndef SG_LAB_VERSION_STR
#define SG_LAB_VERSION_STR "4.7.45"
#endif

// The lab experiment config URL is a build-time channel parameter
// (CMake SG_LAB_CONFIG_URL). This tree only ever builds the lab
// channel, so the default is the sgsuggest-lab repo.
#ifndef SG_LAB_CONFIG_URL
#define SG_LAB_CONFIG_URL \
    "https://raw.githubusercontent.com/brandonmathew/sgsuggest-lab/" \
    "main/experiments.json"
#endif

static JavaVM* g_vm = nullptr;

// ---- Experiment arming state ----

static std::mutex g_labMutex;
static std::string g_labActive = "none";
static int g_labArmGen = 0;

static std::string LabActiveId() {
    std::lock_guard<std::mutex> lock(g_labMutex);
    return g_labActive;
}
static bool LabActiveIs(const char* id) { return LabActiveId() == id; }
static int LabArmGeneration() {
    std::lock_guard<std::mutex> lock(g_labMutex);
    return g_labArmGen;
}

static std::string LabTimestamp() {
    struct timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tmv{};
    localtime_r(&ts.tv_sec, &tmv);
    char buf[40];
    std::snprintf(buf, sizeof(buf),
                  "%04d-%02d-%02d %02d:%02d:%02d.%03ld",
                  tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                  tmv.tm_hour, tmv.tm_min, tmv.tm_sec,
                  ts.tv_nsec / 1000000);
    return buf;
}

static int64_t LabNowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// Experiment data writer: appends one timestamped line to
// <files dir>/experiments/experiment-<id>.log.
static void LabWriteV(const char* id, const char* fmt, va_list ap) {
    // v2: every component writes through the one structured log
    // service (the file logger); the component id rides in the
    // line. The bug report bundles this log.
    char msg[8192];
    std::vsnprintf(msg, sizeof(msg), fmt, ap);
    LabFileLogger::Get().Write("INFO", "[%s] %s", id, msg);
}
static void LabWrite(const char* id, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    LabWriteV(id, fmt, ap);
    va_end(ap);
}

// The Word Drop experiment's data logger (its call sites live in
// the worddrop section below).
static void WdLog(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    LabWriteV("worddrop", fmt, ap);
    va_end(ap);
}

static void LabSetActive(const std::string& id, const char* why) {
    std::string prev;
    {
        std::lock_guard<std::mutex> lock(g_labMutex);
        prev = g_labActive;
        if (prev == id) return;
        g_labActive = id;
        ++g_labArmGen;
    }
    if (id == "none") {
        LABLOGI("lab: disarmed (was '%s', %s)", prev.c_str(), why);
    } else {
        LABLOGI("lab: armed '%s' (was '%s', %s)", id.c_str(),
                prev.c_str(), why);
        LabWrite(id.c_str(),
                 "=== experiment '%s' armed - lab payload %s ===",
                 id.c_str(), SG_LAB_VERSION_STR);
    }
}

// ---- Diagnostic switches (4.7.27) ----
// Parsed from the same experiments.json body as the arm state
// (lab::ParseLabSwitches). Defaults reproduce 4.7.25 behaviour;
// a config that is missing or malformed reverts to the defaults,
// a failed fetch keeps the last parsed values — mirroring the
// arm-state rules in LabFetchOnce below.

static std::atomic<int> g_swInputHook{(int)lab::InputHookMode::kPatch};
static std::atomic<bool> g_swTickMarkers{true};
static std::atomic<bool> g_swHeartbeat{true};
static std::atomic<bool> g_switchesApplied{false};

static lab::InputHookMode LabInputHookMode() {
    return (lab::InputHookMode)g_swInputHook.load();
}

static void ApplyLabSwitches(const lab::LabSwitches& sw,
                             const char* why) {
    bool changed = !g_switchesApplied.load() ||
                   g_swInputHook.load() != (int)sw.inputHook ||
                   g_swTickMarkers.load() != sw.tickMarkers ||
                   g_swHeartbeat.load() != sw.heartbeat;
    g_swInputHook.store((int)sw.inputHook);
    g_swTickMarkers.store(sw.tickMarkers);
    g_swHeartbeat.store(sw.heartbeat);
    g_switchesApplied.store(true);
    if (changed) {
        LABLOGI("lab: switches effective inputhook=%s "
                "tickmarkers=%s heartbeat=%s (%s)",
                lab::InputHookModeName(sw.inputHook),
                sw.tickMarkers ? "on" : "off",
                sw.heartbeat ? "on" : "off", why);
    }
}

// ---- Word-drag cadence (4.7.35) ----
// The optional "ms" field of the same experiments.json body
// sets the worddrag gesture cadence (lab::ParseWordDragCadenceMs).
// Mirrors the switches plumbing: a missing or malformed config
// reverts to the default, a failed fetch keeps the last value.

static std::atomic<int> g_wordDragMs{lab::kWordDragDefaultMs};
static std::atomic<bool> g_wordDragMsApplied{false};

static void ApplyWordDragCadence(int ms, const char* why) {
    bool changed = !g_wordDragMsApplied.load() ||
                   g_wordDragMs.load() != ms;
    g_wordDragMs.store(ms);
    g_wordDragMsApplied.store(true);
    if (changed)
        LABLOGI("lab: worddrag cadence effective ms=%d (%s)", ms,
                why);
}

// ---- Autoplay drag cadence (4.7.46) ----
// The same "ms" field sets the autoplay experiment's fixed
// drag cadence (lab::ParseAutoplayCadenceMs). Same plumbing
// rules as the worddrag cadence: a missing or malformed
// config reverts to the default, a failed fetch keeps the
// last value. The autoplay arm reads the value once, at arm
// start; a new speed takes effect on the next arm (a config
// flip away and back), never mid-arm.

static std::atomic<int> g_autoplayMs{lab::kAutoplayDefaultMs};
static std::atomic<bool> g_autoplayMsApplied{false};

static void ApplyAutoplayCadence(int ms, const char* why) {
    bool changed = !g_autoplayMsApplied.load() ||
                   g_autoplayMs.load() != ms;
    g_autoplayMs.store(ms);
    g_autoplayMsApplied.store(true);
    if (changed)
        LABLOGI("lab: autoplay cadence effective ms=%d (%s)", ms,
                why);
}

// ---- Remote config fetch (Java HttpsURLConnection bridge) ----
// The pattern is the stub's: java.net.URL -> openConnection ->
// getResponseCode -> getInputStream, all over JNI from a thread
// attached to the JVM. Unlike the stub's fetch (which folds every
// non-2xx into failure), the lab needs the status code itself:
//   200 -> parse the body
//   404 -> config missing -> disarm
//   anything else / transport failure -> keep last parsed config

enum class FetchResult { kOk, kNotFound, kHttpOther, kTransportFail };

static bool ClearExcJ(JNIEnv* env, const char* what) {
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        LABLOGW("lab: JNI exception cleared at %s", what);
        return true;
    }
    return false;
}

static FetchResult LabHttpGet(const std::string& urlStr,
                              std::string& outBody, long& outCode) {
    outBody.clear();
    outCode = 0;
    if (!g_vm) return FetchResult::kTransportFail;
    JNIEnv* env = nullptr;
    bool attached = false;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK || !env) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
            return FetchResult::kTransportFail;
        attached = true;
    }
    FetchResult result = FetchResult::kTransportFail;
    env->PushLocalFrame(64);
    do {
        jclass urlCls = env->FindClass("java/net/URL");
        if (!urlCls) { ClearExcJ(env, "FindClass URL"); break; }
        jmethodID ctor = env->GetMethodID(urlCls, "<init>",
                                          "(Ljava/lang/String;)V");
        if (!ctor) { ClearExcJ(env, "URL ctor"); break; }
        jstring jurl = env->NewStringUTF(urlStr.c_str());
        jobject url = env->NewObject(urlCls, ctor, jurl);
        if (ClearExcJ(env, "new URL") || !url) break;
        jmethodID open = env->GetMethodID(
            urlCls, "openConnection", "()Ljava/net/URLConnection;");
        jobject conn = open ? env->CallObjectMethod(url, open) : nullptr;
        if (ClearExcJ(env, "openConnection") || !conn) break;
        jclass connCls = env->GetObjectClass(conn);
        jmethodID setCt =
            env->GetMethodID(connCls, "setConnectTimeout", "(I)V");
        jmethodID setRt =
            env->GetMethodID(connCls, "setReadTimeout", "(I)V");
        if (setCt) env->CallVoidMethod(conn, setCt, 10000);
        if (setRt) env->CallVoidMethod(conn, setRt, 15000);
        ClearExcJ(env, "set timeouts");
        jmethodID setUa = env->GetMethodID(
            connCls, "setRequestProperty",
            "(Ljava/lang/String;Ljava/lang/String;)V");
        if (setUa) {
            jstring k = env->NewStringUTF("User-Agent");
            jstring v = env->NewStringUTF("sgsuggest-lab/1");
            env->CallVoidMethod(conn, setUa, k, v);
        }
        ClearExcJ(env, "set User-Agent");
        jmethodID getCode =
            env->GetMethodID(connCls, "getResponseCode", "()I");
        if (!getCode) { ClearExcJ(env, "getResponseCode method"); break; }
        int code = env->CallIntMethod(conn, getCode);
        if (ClearExcJ(env, "getResponseCode")) break;
        outCode = code;
        if (code == 404) { result = FetchResult::kNotFound; break; }
        if (code != 200) { result = FetchResult::kHttpOther; break; }
        jmethodID getStream = env->GetMethodID(
            connCls, "getInputStream", "()Ljava/io/InputStream;");
        if (!getStream) { ClearExcJ(env, "getInputStream method"); break; }
        jobject stream = env->CallObjectMethod(conn, getStream);
        if (ClearExcJ(env, "getInputStream") || !stream) break;
        jclass streamCls = env->GetObjectClass(stream);
        jmethodID read = env->GetMethodID(streamCls, "read", "([B)I");
        if (!read) { ClearExcJ(env, "InputStream.read method"); break; }
        jbyteArray buf = env->NewByteArray(16384);
        if (!buf) break;
        bool readOk = true;
        for (;;) {
            int n = env->CallIntMethod(stream, read, buf);
            if (ClearExcJ(env, "InputStream.read")) { readOk = false; break; }
            if (n < 0) break;
            if (n == 0) continue;
            uint8_t tmp[16384];
            env->GetByteArrayRegion(buf, 0, n, (jbyte*)tmp);
            if (ClearExcJ(env, "GetByteArrayRegion")) { readOk = false; break; }
            outBody.append((const char*)tmp, (size_t)n);
            if (outBody.size() > (1u << 20)) { readOk = false; break; }
        }
        if (readOk) result = FetchResult::kOk;
    } while (false);
    env->PopLocalFrame(nullptr);
    if (attached) g_vm->DetachCurrentThread();
    return result;
}

static void LabFetchOnce() {
    auto urlObf = SG_OBF(SG_LAB_CONFIG_URL);
    std::string url(urlObf.c_str(), urlObf.size());
    std::string body;
    long http = 0;
    FetchResult r = LabHttpGet(url, body, http);
    switch (r) {
        case FetchResult::kTransportFail:
            LABLOGI("lab: fetch failed (network) - keeping active='%s'",
                    LabActiveId().c_str());
            return;
        case FetchResult::kNotFound:
            LABLOGI("lab: fetch 404 (no config file) - disarming");
            ApplyLabSwitches(lab::LabSwitches{},
                             "config missing - defaults");
            ApplyWordDragCadence(lab::kWordDragDefaultMs,
                                 "config missing - default");
            ApplyAutoplayCadence(lab::kAutoplayDefaultMs,
                                 "config missing - default");
            LabSetActive("none", "config missing");
            return;
        case FetchResult::kHttpOther:
            LABLOGI("lab: fetch http %ld - keeping active='%s'", http,
                    LabActiveId().c_str());
            return;
        case FetchResult::kOk:
            break;
    }
    std::string id;
    lab::ConfigParse pr = lab::ParseExperimentConfig(body, id);
    if (pr == lab::ConfigParse::kMalformed) {
        LABLOGI("lab: fetch ok but config malformed - disarming");
        ApplyLabSwitches(lab::LabSwitches{},
                         "config malformed - defaults");
        ApplyWordDragCadence(lab::kWordDragDefaultMs,
                             "config malformed - default");
        ApplyAutoplayCadence(lab::kAutoplayDefaultMs,
                             "config malformed - default");
        LabSetActive("none", "config malformed");
        return;
    }
    ApplyLabSwitches(lab::ParseLabSwitches(body), "config");
    ApplyWordDragCadence(lab::ParseWordDragCadenceMs(body),
                         "config");
    ApplyAutoplayCadence(lab::ParseAutoplayCadenceMs(body),
                         "config");
    LABLOGI("lab: fetch ok active='%s'", id.c_str());
    LabSetActive(id, "config");
}

static void LabConfigLoop() {
    for (;;) {
        LabFetchOnce();
        std::this_thread::sleep_for(std::chrono::seconds(60));
    }
}

// 4.7.27: one early config fetch, run BEFORE the input hook is
// installed so a config-supplied "inputhook" switch is already
// in effect at patch time. Bounded wait (~3 s): a slow network
// must not stall the bootstrap — the fetch thread keeps running
// detached either way, and the regular 60 s poll loop follows.
static std::atomic<bool> g_firstFetchDone{false};
static void LabFirstFetch() {
    std::thread([] {
        LabFetchOnce();
        g_firstFetchDone.store(true);
    }).detach();
    for (int i = 0; i < 30 && !g_firstFetchDone.load(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!g_firstFetchDone.load())
        LABLOGI("lab: first config fetch still in flight after "
                "~3 s - continuing with current switch values");
}

// ---- Screenshot capture (plumbing only, no UI) ----
// The eglSwapBuffers GOT hook exists ONLY to read frames. There is
// no overlay and no menu in the lab, so every capture is the clean
// game screen. Experiments request a screenshot when they log a new
// data block (LabShotRequest carries the block's signature); the
// SETTLE gate then waits until that signature has been stable
// ~1 s and ~2.5 s have passed since the change before the capture
// may fire — 4.7.22 fired at the moment of change and produced
// mid-transition frames (device-proven). Guards (lab::ShotGate):
// min 2 s between captures, max 60 per session, one failure line
// then capture latches off for the session.

struct FrameShot {
    std::vector<uint8_t> rgba;
    int w = 0;
    int h = 0;
    bool ok = false;
};

static void CaptureFrame(FrameShot& shot, int w, int h) {
    shot.w = w;
    shot.h = h;
    shot.ok = false;
    if (w <= 0 || h <= 0) return;
    shot.rgba.assign((size_t)w * (size_t)h * 4, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, shot.rgba.data());
    shot.ok = glGetError() == GL_NO_ERROR;
    if (!shot.ok) shot.rgba.clear();
}

static void FlipVertical(FrameShot& s) {
    if (!s.ok || s.w <= 0 || s.h <= 0) return;
    size_t rowBytes = (size_t)s.w * 4;
    std::vector<uint8_t> tmp(rowBytes);
    for (int y = 0; y < s.h / 2; ++y) {
        uint8_t* top = s.rgba.data() + (size_t)y * rowBytes;
        uint8_t* bot = s.rgba.data() + (size_t)(s.h - 1 - y) * rowBytes;
        std::memcpy(tmp.data(), top, rowBytes);
        std::memcpy(top, bot, rowBytes);
        std::memcpy(bot, tmp.data(), rowBytes);
    }
}

static void AppendPng(void* ctx, void* data, int len) {
    auto* out = (std::vector<uint8_t>*)ctx;
    const uint8_t* p = (const uint8_t*)data;
    out->insert(out->end(), p, p + len);
}

static bool EncodePng(FrameShot& shot, std::vector<uint8_t>& out) {
    if (!shot.ok) return false;
    FlipVertical(shot);
    out.clear();
    int rc = stbi_write_png_to_func(AppendPng, &out, shot.w, shot.h, 4,
                                    shot.rgba.data(), shot.w * 4);
    return rc != 0 && !out.empty();
}

static void DownscaleShot(FrameShot& s) {
    if (!s.ok || s.w <= 1080) return;
    int f = (s.w + 1079) / 1080;
    if (f < 2) return;
    int nw = s.w / f, nh = s.h / f;
    if (nw <= 0 || nh <= 0) return;
    std::vector<uint8_t> out((size_t)nw * (size_t)nh * 4);
    for (int y = 0; y < nh; ++y) {
        for (int x = 0; x < nw; ++x) {
            int r = 0, g = 0, b = 0, a = 0;
            for (int dy = 0; dy < f; ++dy) {
                for (int dx = 0; dx < f; ++dx) {
                    const uint8_t* p =
                        &s.rgba[((size_t)(y * f + dy) * (size_t)s.w +
                                 (size_t)(x * f + dx)) *
                                4];
                    r += p[0];
                    g += p[1];
                    b += p[2];
                    a += p[3];
                }
            }
            uint8_t* q = &out[((size_t)y * (size_t)nw + (size_t)x) * 4];
            int n = f * f;
            q[0] = (uint8_t)(r / n);
            q[1] = (uint8_t)(g / n);
            q[2] = (uint8_t)(b / n);
            q[3] = (uint8_t)(a / n);
        }
    }
    s.rgba.swap(out);
    s.w = nw;
    s.h = nh;
}

struct LabShotState {
    lab::ShotGate gate;
    lab::SettleGate settle;
    std::string expId;
    int armGen = -1;
    const void* sessionKey = nullptr;
    bool reqPending = false;
    std::string reqExpId;
    std::string reqBase;
};
static LabShotState g_shot;  // guarded by g_labMutex

// Called by an experiment tick right after it logs a new data
// block: registers the block's signature with the settle gate. A
// changed session identity (experiment / arm generation / session
// object) resets both gates, exactly as in 4.7.22.
static void LabShotRequest(const char* expId, const void* sessionKey,
                           const std::string& dataSig) {
    int gen = LabArmGeneration();
    std::lock_guard<std::mutex> lock(g_labMutex);
    LabShotState& S = g_shot;
    if (S.expId != expId || S.armGen != gen ||
        S.sessionKey != sessionKey) {
        S.gate.ResetSession();
        S.settle.Reset();
        S.expId = expId;
        S.armGen = gen;
        S.sessionKey = sessionKey;
        S.reqPending = false;
    }
    S.settle.Observe(dataSig, LabNowMs());
}

// Called every tick: fires the pending capture once the settle
// gate is due and the shot gate allows an event now.
static void LabShotPoll() {
    std::lock_guard<std::mutex> lock(g_labMutex);
    LabShotState& S = g_shot;
    if (S.reqPending) return;
    int64_t now = LabNowMs();
    if (!S.settle.Due(now)) return;
    if (!S.gate.TryBegin(now)) return;
    S.settle.MarkFired();
    struct timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tmv{};
    localtime_r(&ts.tv_sec, &tmv);
    char ymd[16], hms[16];
    std::snprintf(ymd, sizeof(ymd), "%04d%02d%02d", tmv.tm_year + 1900,
                  tmv.tm_mon + 1, tmv.tm_mday);
    std::snprintf(hms, sizeof(hms), "%02d%02d%02d", tmv.tm_hour,
                  tmv.tm_min, tmv.tm_sec);
    S.reqBase = lab::ShotBaseName(S.expId, ymd, hms,
                                  S.gate.sessionCount);
    S.reqExpId = S.expId;
    S.reqPending = true;
}

static void LabShotMarkFailed(const std::string& expId) {
    std::lock_guard<std::mutex> lock(g_labMutex);
    if (g_shot.expId == expId) g_shot.gate.disabled = true;
}

static void LabShotWorker(std::string expId, std::string base,
                          FrameShot shot) {
    std::string dir = LabFileLogger::Get().Dir();
    bool ok = false;
    if (!dir.empty()) {
        std::string expDir = dir + "/experiments";
        mkdir(expDir.c_str(), 0770);
        DownscaleShot(shot);
        std::vector<uint8_t> png;
        if (EncodePng(shot, png)) {
            std::string path = expDir + "/" +
                               lab::ShotFileName(base);
            FILE* f = std::fopen(path.c_str(), "wb");
            if (f) {
                ok = std::fwrite(png.data(), 1, png.size(), f) ==
                     png.size();
                std::fclose(f);
            }
        }
    }
    if (!ok) {
        LabShotMarkFailed(expId);
        LabWrite(expId.c_str(),
                 "screenshot failed stage=write file=%s - capture "
                 "disabled for this session",
                 lab::ShotFileName(base).c_str());
        return;
    }
    LabWrite(expId.c_str(), "screenshot file=%s",
             lab::ShotFileName(base).c_str());
}

// Render thread, at swap-hook entry: the back buffer still holds
// the game's own frame. Picks up at most one pending request.
static void LabShotServiceEntry(int w, int h) {
    std::string expId, base;
    {
        std::lock_guard<std::mutex> lock(g_labMutex);
        if (!g_shot.reqPending) return;
        expId = g_shot.reqExpId;
        base = g_shot.reqBase;
        g_shot.reqPending = false;
    }
    FrameShot shot;
    CaptureFrame(shot, w, h);
    if (!shot.ok) {
        LabShotMarkFailed(expId);
        LabWrite(expId.c_str(),
                 "screenshot failed stage=capture - capture disabled "
                 "for this session");
        return;
    }
    std::thread(LabShotWorker, expId, base, std::move(shot)).detach();
}

// ---- eglSwapBuffers hook (capture plumbing only) ----

using SwapFn = EGLBoolean (*)(EGLDisplay, EGLSurface);
static SwapFn g_origSwap = nullptr;
static std::atomic<bool> g_firstFrameSeen{false};
// Last known surface size, refreshed on every swap; the taptest
// geometry maps canvas units onto these pixels.
static std::atomic<int> g_surfaceW{0}, g_surfaceH{0};

static EGLBoolean HookSwap(EGLDisplay dpy, EGLSurface surf) {
    EGLint w = 0, h = 0;
    eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    if (w > 0 && h > 0) {
        g_firstFrameSeen.store(true);
        g_surfaceW.store((int)w);
        g_surfaceH.store((int)h);
        LabShotServiceEntry((int)w, (int)h);
        V2RenderFrame((int)w, (int)h);
    }
    return g_origSwap(dpy, surf);
}

static bool InstallSwapHook() {
    if (g_origSwap) return true;
    void* orig = gothook::PatchImport("libunity.so", "eglSwapBuffers",
                                      (void*)HookSwap);
    if (!orig) return false;
    g_origSwap = (SwapFn)orig;
    LABLOGI("lab: eglSwapBuffers GOT hook installed (orig %p) - "
            "capture only, no overlay",
            orig);
    return true;
}

// ---- Input hook ----
// UnityPlayer.nativeInjectEvent is the game's single input
// funnel (device-proven in the product). This lib hooks the
// FUNCTION itself with A64HookFunction (And64InlineHook, the
// product's mechanism): the function's machine code is patched
// to detour through a pass-through hook, and the trampoline it
// hands back runs the original body — so every caller reaches
// the hook, including ART, which copied the bare fnPtr into
// the ArtMethod at RegisterNatives time. The lab's earlier
// approach — patching the fnPtr SLOT in the registration
// table — never intercepted anything when installed after
// registration (device-proven: the hook counter stayed 0
// through whole sessions of real play), so the table is now
// only READ: the finder locates the fnPtr + signature, and
// the stub-supplied pointer (SgPayloadInit arg 2) is
// cross-checked against it. The hook bodies feed the v2 menu
// (V2FeedInput) and forward to the trampoline; the trampoline
// pointers are also what autoplay's synthesized events are
// handed to — exactly the route the product proved.
//
// The two registered signatures are the product-proven pair:
//   (Landroid/view/InputEvent;)Z    -> JNIEnv*, jobject, jobject
//   (Landroid/view/InputEvent;I)Z   -> + jint
// Entries with any other signature are logged and NOT hooked.

using InjectFn3 = jboolean (*)(JNIEnv*, jobject, jobject);
using InjectFn4 = jboolean (*)(JNIEnv*, jobject, jobject, jint);
static InjectFn3 g_origInject3 = nullptr;
static InjectFn4 g_origInject4 = nullptr;
static std::atomic<long> g_injectCalls{0};
static void* g_stubInjectFn = nullptr;  // SgPayloadInit arg 2
static bool g_inputHookInstalled = false;
static bool g_inputHookDone = false;  // patched OR deliberately skipped

// 4.7.27 checkpoint 3: one-time brackets around the FIRST real
// forward through the hook, so the crash log shows whether the
// hook was ever entered and whether the original returned.
static std::atomic<bool> g_hookFirstIn{false};
static std::atomic<bool> g_hookFirstOut{false};

static jboolean HookInject3(JNIEnv* env, jobject thiz, jobject ev) {
    V2FeedInput(env, ev);
    g_injectCalls.fetch_add(1);
    if (!g_hookFirstIn.exchange(true))
        LABLOGI("hook: first call - forwarding");
    jboolean r = g_origInject3 ? g_origInject3(env, thiz, ev)
                               : JNI_FALSE;
    if (!g_hookFirstOut.exchange(true))
        LABLOGI("hook: first forward returned %d", (int)r);
    return r;
}
static jboolean HookInject4(JNIEnv* env, jobject thiz, jobject ev,
                            jint extra) {
    V2FeedInput(env, ev);
    g_injectCalls.fetch_add(1);
    if (!g_hookFirstIn.exchange(true))
        LABLOGI("hook: first call - forwarding");
    jboolean r = g_origInject4 ? g_origInject4(env, thiz, ev, extra)
                               : JNI_FALSE;
    if (!g_hookFirstOut.exchange(true))
        LABLOGI("hook: first forward returned %d", (int)r);
    return r;
}

static void LabFinderEmit(void*, const char* line) {
    LABLOGI("lab: input: %s", line);
}
static const finder::FinderLog kLabFinderLog{nullptr, &LabFinderEmit};

// Installs the pass-through hook on the nativeInjectEvent
// FUNCTION itself (the product's HookInjectAt): A64HookFunction
// patches the function's machine code and hands back a
// trampoline that runs the original body, so interception
// works no matter when the hook is installed — ART copied the
// fnPtr into the ArtMethod at RegisterNatives time, which is
// why the lab's table-slot patch never fired (device-proven:
// the hook counter stayed 0 through whole sessions of real
// play). The registration table is only READ here (to find the
// fnPtr + signature, and to cross-check the stub-supplied
// pointer); nothing writes to it, so the mprotect/permissions
// hazard of the slot patch is gone with it.
static bool HookInjectAt(uintptr_t fnPtr, const std::string& signature) {
    if (signature == "(Landroid/view/InputEvent;)Z") {
        A64HookFunction((void*)fnPtr, (void*)HookInject3,
                        (void**)&g_origInject3);
        return g_origInject3 != nullptr;
    }
    if (signature == "(Landroid/view/InputEvent;I)Z") {
        A64HookFunction((void*)fnPtr, (void*)HookInject4,
                        (void**)&g_origInject4);
        return g_origInject4 != nullptr;
    }
    LABLOGW("v2: input: unexpected nativeInjectEvent signature, "
            "NOT hooking: %s",
            signature.c_str());
    return false;
}

static void InstallInputHook() {
    if (g_inputHookDone) return;
    // Diagnostic switch kept from the lab: "off" skips the input
    // hook entirely; "logonly" (handled below) finds and logs
    // the entries but never hooks. (v2 never starts the lab's
    // remote-config machinery, so in practice the mode is the
    // compiled default, kPatch.)
    if (LabInputHookMode() == lab::InputHookMode::kOff) {
        LABLOGI("v2: input: hook SKIPPED - inputhook=off "
                "(diagnostic switch)");
        g_inputHookDone = true;
        return;
    }
    auto entries = finder::FindAllRegisterNatives(
        "libunity.so", "nativeInjectEvent", &kLabFinderLog);
    // Candidate (fnPtr, signature) pairs, deduped by fnPtr: the
    // same function must never be inline-hooked twice.
    std::vector<finder::FoundNative> candidates;
    auto addCandidate = [&candidates](const finder::FoundNative& f) {
        for (auto& c : candidates)
            if (c.fnPtr == f.fnPtr) return;
        candidates.push_back(f);
    };
    for (auto& e : entries) addCandidate(e);
    if (g_stubInjectFn) {
        bool match = false;
        for (auto& c : candidates)
            if (c.fnPtr == (uintptr_t)g_stubInjectFn) match = true;
        LABLOGI("v2: input: stub-supplied fnPtr %p %s the "
                "registration table originals",
                g_stubInjectFn, match ? "matches" : "does NOT match");
        if (!match) {
            // The product's behaviour: the stub-supplied pointer
            // is authoritative when it validates. Locate its
            // registration entry to recover the signature, then
            // hook that very function as well.
            auto ranges = finder::RangesFor("libunity.so");
            static const char kName[] = "nativeInjectEvent";
            bool recovered = false;
            for (auto& r : ranges) {
                if (!r.read || r.end - r.start < 24) continue;
                for (uintptr_t at = r.start; at <= r.end - 24;
                     at += sizeof(void*)) {
                    void** entry = (void**)at;
                    if ((uintptr_t)entry[2] != (uintptr_t)g_stubInjectFn)
                        continue;
                    auto namePtr = (uintptr_t)entry[0];
                    auto sigPtr = (uintptr_t)entry[1];
                    if (!finder::Readable(ranges, namePtr,
                                          sizeof(kName)))
                        continue;
                    if (std::memcmp((const char*)namePtr, kName,
                                    sizeof(kName)) != 0)
                        continue;
                    if (!finder::Readable(ranges, sigPtr, 2)) continue;
                    const char* sig = (const char*)sigPtr;
                    if (sig[0] != '(') continue;
                    char sigBuf[128] = {0};
                    size_t k = 0;
                    while (k < sizeof(sigBuf) - 1 &&
                           finder::Readable(ranges, sigPtr + k, 1) &&
                           sig[k]) {
                        sigBuf[k] = sig[k];
                        ++k;
                    }
                    finder::FoundNative f;
                    f.valid = true;
                    f.fnPtr = (uintptr_t)g_stubInjectFn;
                    f.signature = sigBuf;
                    addCandidate(f);
                    recovered = true;
                    LABLOGI("v2: input: stub-supplied fnPtr %p "
                            "validated against its registration "
                            "entry (signature '%s') - hooking it, "
                            "as the product does",
                            g_stubInjectFn, sigBuf);
                    break;
                }
                if (recovered) break;
            }
            if (!recovered)
                LABLOGW("v2: input: stub-supplied fnPtr %p has no "
                        "locatable registration entry - NOT "
                        "hooking it",
                        g_stubInjectFn);
        }
    }
    for (auto& e : candidates) {
        LABLOGI("v2: input: entry fnPtr=0x%lx sig='%s'",
                (unsigned long)e.fnPtr, e.signature.c_str());
    }
    if (LabInputHookMode() == lab::InputHookMode::kLogOnly) {
        LABLOGI("v2: input: logonly mode - %zu entries logged, "
                "NOT hooking (diagnostic switch)",
                candidates.size());
        g_inputHookDone = true;
        return;
    }
    int hooked3 = 0, hooked4 = 0, skipped = 0;
    for (auto& e : candidates) {
        bool is3 = e.signature == "(Landroid/view/InputEvent;)Z";
        bool is4 = e.signature == "(Landroid/view/InputEvent;I)Z";
        if (!is3 && !is4) {
            ++skipped;
            LABLOGW("v2: input: unknown nativeInjectEvent "
                    "signature '%s' - entry NOT hooked",
                    e.signature.c_str());
            continue;
        }
        if (HookInjectAt(e.fnPtr, e.signature)) {
            if (is3) ++hooked3; else ++hooked4;
        } else {
            ++skipped;
        }
    }
    LABLOGI("v2: input hook: entries=%zu hooked(3-arg)=%d "
            "hooked(4-arg)=%d skipped=%d orig3=%p orig4=%p "
            "(inline hook on the function itself)",
            candidates.size(), hooked3, hooked4, skipped,
            (void*)g_origInject3, (void*)g_origInject4);
    g_inputHookInstalled = (hooked3 + hooked4) > 0;
    g_inputHookDone = g_inputHookInstalled;
}

// ---- taptest v2 event synthesis (4.7.29) ----
// The 4.7.28 device run (clean hands-off round, 2026-11-30)
// proved the basic MotionEvent.obtain(downTime, eventTime,
// action, x, y, metaState) pair does NOT register: both calls
// into the original nativeInjectEvent returned true, yet the
// game state and the screen were completely unchanged. The
// basic obtain leaves the event's source at 0 (SOURCE_UNKNOWN)
// and carries no pointer properties, and the 4.7.28 build never
// logged the event's own properties, so what was actually sent
// is unknown. taptest v2 fires TWO variants at the same target
// in one arm so a single device round discriminates:
//   V1: the basic obtain pair exactly as 4.7.28 built it, plus
//       setSource(SOURCE_TOUCHSCREEN = 0x1002) on both events.
//   V2: the full obtain overload — one PointerProperties
//       (id 0, toolType TOOL_TYPE_FINGER) and one PointerCoords
//       (x/y at the target, pressure 1.0, size 1.0), deviceId
//       0, source SOURCE_TOUCHSCREEN.
// Both variants log a JNI readback of the DOWN event's own
// properties BEFORE firing, so the log records what was
// actually sent. downTime/eventTime come from
// SystemClock.uptimeMillis() via JNI (the clock MotionEvent
// timestamps live on). A construction failure logs the failing
// step and skips that variant — never crashes, and never
// leaves a pending JNI exception (checked and cleared after
// every JNI call below).

static bool TapExc(JNIEnv* env) {
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return true;
    }
    return false;
}

static int64_t TapUptimeMillis(JNIEnv* env) {
    jclass sc = env->FindClass("android/os/SystemClock");
    if (!TapExc(env) && sc) {
        jmethodID m =
            env->GetStaticMethodID(sc, "uptimeMillis", "()J");
        if (!TapExc(env) && m) {
            jlong r = env->CallStaticLongMethod(sc, m);
            if (!TapExc(env)) return (int64_t)r;
        }
    }
    // Fallback: CLOCK_MONOTONIC is the same clock.
    struct timespec ts {};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

struct TapEventInfo {
    int source = -1;
    int device = -1;
    int toolType = -1;
    int action = -1;
    long long downTime = -1;
    long long eventTime = -1;
};

// Reads the event's own properties back through the JNI
// getters. Diagnostic only: a getter that fails leaves its
// field at -1 and never aborts the fire.
static TapEventInfo TapEventReadback(JNIEnv* env, jclass me,
                                     jobject ev) {
    TapEventInfo info;
    if (!ev) return info;
    jmethodID mSource = env->GetMethodID(me, "getSource", "()I");
    if (!TapExc(env) && mSource) {
        jint v = env->CallIntMethod(ev, mSource);
        if (!TapExc(env)) info.source = (int)v;
    }
    jmethodID mDevice = env->GetMethodID(me, "getDeviceId", "()I");
    if (!TapExc(env) && mDevice) {
        jint v = env->CallIntMethod(ev, mDevice);
        if (!TapExc(env)) info.device = (int)v;
    }
    jmethodID mTool = env->GetMethodID(me, "getToolType", "(I)I");
    if (!TapExc(env) && mTool) {
        jint v = env->CallIntMethod(ev, mTool, (jint)0);
        if (!TapExc(env)) info.toolType = (int)v;
    }
    jmethodID mAction = env->GetMethodID(me, "getAction", "()I");
    if (!TapExc(env) && mAction) {
        jint v = env->CallIntMethod(ev, mAction);
        if (!TapExc(env)) info.action = (int)v;
    }
    jmethodID mDown = env->GetMethodID(me, "getDownTime", "()J");
    if (!TapExc(env) && mDown) {
        jlong v = env->CallLongMethod(ev, mDown);
        if (!TapExc(env)) info.downTime = (long long)v;
    }
    jmethodID mEvent = env->GetMethodID(me, "getEventTime", "()J");
    if (!TapExc(env) && mEvent) {
        jlong v = env->CallLongMethod(ev, mEvent);
        if (!TapExc(env)) info.eventTime = (long long)v;
    }
    return info;
}

static bool TapInject(JNIEnv* env, jobject ev) {
    if (g_origInject3)
        return g_origInject3(env, nullptr, ev) == JNI_TRUE;
    return g_origInject4(env, nullptr, ev, 0) == JNI_TRUE;
}

struct TapFireResult {
    bool constructed = false;  // pair built AND fired
    bool downRet = false;
    bool upRet = false;
};

// Builds and fires one variant's DOWN/UP pair (60 ms apart) at
// pixel (px, py) through the ORIGINAL nativeInjectEvent — the
// exact route the rebuild's auto-play would take. Logs the
// readback line (before firing) or the construction FAILED
// line to the taptest experiment log.
static TapFireResult SynthTapVariant(int variant, float px,
                                     float py) {
    TapFireResult R;
    if (!g_origInject3 && !g_origInject4) {
        LabWrite("taptest",
                 "taptest: V%d construction FAILED at %s",
                 variant, "no original nativeInjectEvent known");
        return R;
    }
    if (!g_vm) {
        LabWrite("taptest",
                 "taptest: V%d construction FAILED at %s",
                 variant, "no JavaVM");
        return R;
    }
    JNIEnv* env = nullptr;
    bool attached = false;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK ||
        !env) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK ||
            !env) {
            LabWrite("taptest",
                     "taptest: V%d construction FAILED at %s",
                     variant, "attach thread");
            return R;
        }
        attached = true;
    }
    env->PushLocalFrame(64);
    const char* fail = nullptr;
    do {
        jclass me = env->FindClass("android/view/MotionEvent");
        if (TapExc(env) || !me) {
            fail = "FindClass MotionEvent";
            break;
        }
        int64_t t = TapUptimeMillis(env);
        if (variant == 1) {
            jmethodID obtain = env->GetStaticMethodID(
                me, "obtain", "(JJIFFI)Landroid/view/MotionEvent;");
            if (TapExc(env) || !obtain) {
                fail = "MotionEvent.obtain (basic)";
                break;
            }
            jmethodID setSource =
                env->GetMethodID(me, "setSource", "(I)V");
            if (TapExc(env) || !setSource) {
                fail = "MotionEvent.setSource";
                break;
            }
            jobject evDown = env->CallStaticObjectMethod(
                me, obtain, (jlong)t, (jlong)t,
                (jint)0 /*ACTION_DOWN*/, (jfloat)px, (jfloat)py,
                (jint)0);
            if (TapExc(env) || !evDown) {
                fail = "obtain DOWN";
                break;
            }
            env->CallVoidMethod(evDown, setSource,
                                (jint)0x1002 /*SOURCE_TOUCHSCREEN*/);
            if (TapExc(env)) {
                fail = "setSource DOWN";
                break;
            }
            TapEventInfo info = TapEventReadback(env, me, evDown);
            LabWrite("taptest",
                     "taptest: V1 event source=%d device=%d "
                     "toolType=%d downTime=%lld eventTime=%lld",
                     info.source, info.device, info.toolType,
                     info.downTime, info.eventTime);
            R.downRet = TapInject(env, evDown);
            env->DeleteLocalRef(evDown);
            std::this_thread::sleep_for(
                std::chrono::milliseconds(60));
            jobject evUp = env->CallStaticObjectMethod(
                me, obtain, (jlong)t, (jlong)(t + 60),
                (jint)1 /*ACTION_UP*/, (jfloat)px, (jfloat)py,
                (jint)0);
            if (TapExc(env) || !evUp) {
                fail = "obtain UP";
                break;
            }
            env->CallVoidMethod(evUp, setSource,
                                (jint)0x1002 /*SOURCE_TOUCHSCREEN*/);
            if (TapExc(env)) {
                fail = "setSource UP";
                break;
            }
            R.upRet = TapInject(env, evUp);
            env->DeleteLocalRef(evUp);
            R.constructed = true;
        } else {
            jclass ppCls = env->FindClass(
                "android/view/MotionEvent$PointerProperties");
            if (TapExc(env) || !ppCls) {
                fail = "FindClass PointerProperties";
                break;
            }
            jclass pcCls = env->FindClass(
                "android/view/MotionEvent$PointerCoords");
            if (TapExc(env) || !pcCls) {
                fail = "FindClass PointerCoords";
                break;
            }
            jmethodID ppCtor =
                env->GetMethodID(ppCls, "<init>", "()V");
            if (TapExc(env) || !ppCtor) {
                fail = "PointerProperties ctor";
                break;
            }
            jmethodID pcCtor =
                env->GetMethodID(pcCls, "<init>", "()V");
            if (TapExc(env) || !pcCtor) {
                fail = "PointerCoords ctor";
                break;
            }
            jfieldID fPpId = env->GetFieldID(ppCls, "id", "I");
            if (TapExc(env) || !fPpId) {
                fail = "PointerProperties.id";
                break;
            }
            jfieldID fPpTool =
                env->GetFieldID(ppCls, "toolType", "I");
            if (TapExc(env) || !fPpTool) {
                fail = "PointerProperties.toolType";
                break;
            }
            jfieldID fPcX = env->GetFieldID(pcCls, "x", "F");
            if (TapExc(env) || !fPcX) {
                fail = "PointerCoords.x";
                break;
            }
            jfieldID fPcY = env->GetFieldID(pcCls, "y", "F");
            if (TapExc(env) || !fPcY) {
                fail = "PointerCoords.y";
                break;
            }
            jfieldID fPcPressure =
                env->GetFieldID(pcCls, "pressure", "F");
            if (TapExc(env) || !fPcPressure) {
                fail = "PointerCoords.pressure";
                break;
            }
            jfieldID fPcSize = env->GetFieldID(pcCls, "size", "F");
            if (TapExc(env) || !fPcSize) {
                fail = "PointerCoords.size";
                break;
            }
            jobject pp = env->NewObject(ppCls, ppCtor);
            if (TapExc(env) || !pp) {
                fail = "new PointerProperties";
                break;
            }
            env->SetIntField(pp, fPpId, (jint)0);
            env->SetIntField(pp, fPpTool,
                             (jint)1 /*TOOL_TYPE_FINGER*/);
            if (TapExc(env)) {
                fail = "set PointerProperties fields";
                break;
            }
            jobject pc = env->NewObject(pcCls, pcCtor);
            if (TapExc(env) || !pc) {
                fail = "new PointerCoords";
                break;
            }
            env->SetFloatField(pc, fPcX, (jfloat)px);
            env->SetFloatField(pc, fPcY, (jfloat)py);
            env->SetFloatField(pc, fPcPressure, (jfloat)1.0f);
            env->SetFloatField(pc, fPcSize, (jfloat)1.0f);
            if (TapExc(env)) {
                fail = "set PointerCoords fields";
                break;
            }
            jobjectArray ppArr =
                env->NewObjectArray(1, ppCls, nullptr);
            if (TapExc(env) || !ppArr) {
                fail = "new PointerProperties array";
                break;
            }
            env->SetObjectArrayElement(ppArr, 0, pp);
            if (TapExc(env)) {
                fail = "fill PointerProperties array";
                break;
            }
            jobjectArray pcArr =
                env->NewObjectArray(1, pcCls, nullptr);
            if (TapExc(env) || !pcArr) {
                fail = "new PointerCoords array";
                break;
            }
            env->SetObjectArrayElement(pcArr, 0, pc);
            if (TapExc(env)) {
                fail = "fill PointerCoords array";
                break;
            }
            jmethodID obtain = env->GetStaticMethodID(
                me, "obtain",
                "(JJII[Landroid/view/MotionEvent$PointerProperties;"
                "[Landroid/view/MotionEvent$PointerCoords;IIFFIIII)"
                "Landroid/view/MotionEvent;");
            if (TapExc(env) || !obtain) {
                fail = "MotionEvent.obtain (full)";
                break;
            }
            jobject evDown = env->CallStaticObjectMethod(
                me, obtain, (jlong)t, (jlong)t,
                (jint)0 /*ACTION_DOWN*/, (jint)1 /*pointerCount*/,
                ppArr, pcArr, (jint)0 /*metaState*/,
                (jint)0 /*buttonState*/, (jfloat)1.0f,
                (jfloat)1.0f, (jint)0 /*deviceId*/,
                (jint)0 /*edgeFlags*/,
                (jint)0x1002 /*SOURCE_TOUCHSCREEN*/, (jint)0);
            if (TapExc(env) || !evDown) {
                fail = "obtain DOWN (full)";
                break;
            }
            TapEventInfo info = TapEventReadback(env, me, evDown);
            LabWrite("taptest",
                     "taptest: V2 event source=%d device=%d "
                     "toolType=%d downTime=%lld eventTime=%lld",
                     info.source, info.device, info.toolType,
                     info.downTime, info.eventTime);
            R.downRet = TapInject(env, evDown);
            env->DeleteLocalRef(evDown);
            std::this_thread::sleep_for(
                std::chrono::milliseconds(60));
            jobject evUp = env->CallStaticObjectMethod(
                me, obtain, (jlong)t, (jlong)(t + 60),
                (jint)1 /*ACTION_UP*/, (jint)1 /*pointerCount*/,
                ppArr, pcArr, (jint)0 /*metaState*/,
                (jint)0 /*buttonState*/, (jfloat)1.0f,
                (jfloat)1.0f, (jint)0 /*deviceId*/,
                (jint)0 /*edgeFlags*/,
                (jint)0x1002 /*SOURCE_TOUCHSCREEN*/, (jint)0);
            if (TapExc(env) || !evUp) {
                fail = "obtain UP (full)";
                break;
            }
            R.upRet = TapInject(env, evUp);
            env->DeleteLocalRef(evUp);
            R.constructed = true;
        }
    } while (false);
    if (fail)
        LabWrite("taptest",
                 "taptest: V%d construction FAILED at %s",
                 variant, fail);
    env->PopLocalFrame(nullptr);
    if (attached) g_vm->DetachCurrentThread();
    return R;
}

// ---- Name-first offset resolution ----
// Resolves by name at first use; falls back to the dump offset and
// reports any disagreement on the framework log (diagnostics, not
// experiment data).

static int LabOff(void* klass, const char* name, int fallback,
                  const char* what) {
    int off = klass ? Api().FieldOffsetQuiet(klass, name) : -1;
    if (off < 0) return fallback;
    if (off != fallback)
        LABLOGI("lab: offset %s = 0x%x (research said 0x%x)", what, off,
                fallback);
    return off;
}

// Multi-name variant of LabOff for fields whose exact managed
// name is not dump-confirmed: tries each candidate name in order,
// then falls back. A negative fallback means "no known offset" —
// an unresolved field then reports -1 instead of a guess.
static int LabOffAny(void* klass, const char* const* names, int n,
                     int fallback, const char* what) {
    if (klass) {
        for (int i = 0; i < n; ++i) {
            int off = Api().FieldOffsetQuiet(klass, names[i]);
            if (off >= 0) {
                if (fallback >= 0 && off != fallback)
                    LABLOGI("lab: offset %s = 0x%x (research said "
                            "0x%x)",
                            what, off, fallback);
                return off;
            }
        }
    }
    return fallback;
}

// ---- Core classes/offsets shared by the experiments ----

struct Core {
    bool done = false;
    void* imgScrabble = nullptr, *imgCommon = nullptr,
        *imgWithBuddies = nullptr;
    void* kBoardModel = nullptr, *kGameService = nullptr,
        *kSvcInterface = nullptr, *kParcel = nullptr,
        *kBoardLayout = nullptr, *kTile = nullptr,
        *kGameHeader = nullptr;
    void* kCommonFactory = nullptr, *kScopelyFactory = nullptr;
    void* kCommonContainer = nullptr, *kScopelyContainer = nullptr;
    void* kCommonRegistry = nullptr, *kScopelyRegistry = nullptr;
    int oSvcBoardModel = -1, oBmGameHeader = -1, oBmScrabbleData = -1,
        oBmProgress = -1, oParcelLayout = -1, oTileContent = -1,
        oHeaderLocale = -1, oHeaderGameMode = -1;
};
static Core g_core;

static Core& CoreRef() {
    if (g_core.done) return g_core;
    auto& api = Api();
    Core& R = g_core;
    R.imgScrabble = api.FindImageExact("Scrabble.dll");
    R.imgCommon = api.FindImageExact("Scrabble.Common.dll");
    R.imgWithBuddies = api.FindImageExact("WithBuddies.Common.dll");
    R.kBoardModel = api.FindClass(R.imgScrabble,
                                  "Scrabble.Client.Modules.Board.Logic",
                                  "BoardModel");
    R.kGameService = api.FindClass(R.imgScrabble, "Scrabble.Client.Game",
                                   "ScrabbleGameService");
    R.kSvcInterface = api.FindClass(R.imgScrabble, "Scrabble.Client.Game",
                                    "IScrabbleGameService");
    R.kParcel = api.FindClass(R.imgCommon,
                              "Scrabble.Common.Game.Scrabble.DataParcels",
                              "ClassicScrabbleDataParcel");
    R.kBoardLayout = api.FindClass(R.imgCommon,
                                   "Scrabble.Common.Models.Game",
                                   "BoardLayout");
    R.kTile = api.FindClass(R.imgCommon, "Scrabble.Common.Models.Game",
                            "Tile");
    R.kGameHeader = api.FindClass(
        R.imgCommon, "Scrabble.Common.Game.Core.DataParcels",
        "GameHeaderDataParcel");
    R.kCommonFactory = api.FindClass(R.imgWithBuddies,
                                     "WithBuddies.Common",
                                     "CommonServiceFactory");
    R.kScopelyFactory = api.FindClassInAnyImage(
        "Scopely.Common", "ScopelyServiceFactory");
    R.kCommonContainer = api.FindNestedClass(R.kCommonFactory,
                                             "ServiceContainer`1");
    R.kScopelyContainer = api.FindNestedClass(R.kScopelyFactory,
                                              "ServiceContainer`1");
    R.kCommonRegistry = api.FindClass(R.imgWithBuddies,
                                      "WithBuddies.Common",
                                      "CommonServiceFactoryRegistry");
    R.kScopelyRegistry = api.FindClassInAnyImage(
        "Scopely.Common", "ScopelyServiceFactoryRegistry");
    R.oSvcBoardModel = LabOff(R.kGameService,
                              "<BoardModel>k__BackingField", 0x48,
                              "ScrabbleGameService.BoardModel");
    R.oBmGameHeader = LabOff(R.kBoardModel, "_gameHeader", 0x150,
                             "BoardModel._gameHeader");
    R.oBmScrabbleData = LabOff(R.kBoardModel, "_scrabbleData", 0x158,
                               "BoardModel._scrabbleData");
    R.oBmProgress = LabOff(R.kBoardModel, "_gameProgress", 0x168,
                           "BoardModel._gameProgress");
    R.oParcelLayout = LabOff(R.kParcel, "<BoardLayout>k__BackingField",
                             0x48, "ClassicScrabbleDataParcel.BoardLayout");
    R.oTileContent = LabOff(R.kTile, "<Content>k__BackingField", 0x18,
                            "Tile.Content");
    R.oHeaderLocale = LabOff(R.kGameHeader, "<Locale>k__BackingField",
                             0x10, "GameHeaderDataParcel.Locale");
    R.oHeaderGameMode = LabOff(R.kGameHeader,
                               "<GameMode>k__BackingField", 0x50,
                               "GameHeaderDataParcel.GameMode");
    R.done = true;
    LABLOGI("lab: core classes boardModel=%p gameSvc=%p parcel=%p "
            "layout=%p tile=%p header=%p registries=%p/%p",
            R.kBoardModel, R.kGameService, R.kParcel, R.kBoardLayout,
            R.kTile, R.kGameHeader, R.kCommonRegistry, R.kScopelyRegistry);
    return R;
}

// ---- Service discovery (shared) ----
// Every experiment finds its services the proven way: walk both
// service registries' _containers sets and classify each registered
// container's static _service; fall back to inflating
// ServiceContainer<T> for the target types and reading its _service.

template <typename F>
static void WalkRegistries(F&& cb) {
    auto& api = Api();
    Core& R = CoreRef();
    void* regs[2] = {R.kCommonRegistry, R.kScopelyRegistry};
    for (int i = 0; i < 2; ++i) {
        if (!regs[i]) continue;
        void* set = nullptr;
        if (!api.StaticFieldValue(regs[i], "_containers", &set)) continue;
        if (!PtrOk(set)) continue;
        ForEachEntry(set, false, SetLayout(),
                     [&](int, void*, void* typeObj) {
            if (!typeObj) return;
            void* kc = api.TypeObjectClass(typeObj);
            if (!kc || !api.class_get_name) return;
            const char* nm = api.class_get_name(kc);
            if (!nm || std::string(nm) != "ServiceContainer`1") return;
            void* v = nullptr;
            api.StaticFieldValue(kc, "_service", &v);
            if (PtrOk(v)) cb(v);
        });
    }
}

static void* InflatedService(void* containerDef, void* argClass,
                             const std::string& label) {
    if (!containerDef || !argClass) return nullptr;
    void* closed = Api().InflateGenericClass(containerDef, argClass,
                                             label.c_str());
    if (!closed) return nullptr;
    void* v = nullptr;
    Api().StaticFieldValue(closed, "_service", &v);
    return PtrOk(v) ? v : nullptr;
}

struct SvcSlot {
    void* obj = nullptr;
    int attempts = 0;
    bool noneLogged = false;
};

// classify(obj) -> true when obj is the service being hunted.
template <typename Classify>
static void* HuntService(SvcSlot& slot, Classify&& classify,
                         void* const* inflateArgs, int nArgs,
                         const char* const* argNames, const char* tag) {
    if (PtrOk(slot.obj) && classify(slot.obj)) return slot.obj;
    slot.obj = nullptr;
    ++slot.attempts;
    if (slot.attempts > 25 && (slot.attempts % 12) != 0) return nullptr;
    WalkRegistries([&](void* v) {
        if (!slot.obj && classify(v)) {
            slot.obj = v;
            LABLOGI("lab: %s resolved at %p via registry walk", tag, v);
        }
    });
    if (!slot.obj) {
        Core& R = CoreRef();
        void* defs[2] = {R.kCommonContainer, R.kScopelyContainer};
        const char* tags[2] = {"Common", "Scopely"};
        for (int d = 0; d < 2 && !slot.obj; ++d) {
            for (int i = 0; i < nArgs && !slot.obj; ++i) {
                if (!defs[d] || !inflateArgs[i]) continue;
                std::string label = std::string(tags[d]) +
                                    ".ServiceContainer<" + argNames[i] +
                                    ">";
                void* v = InflatedService(defs[d], inflateArgs[i], label);
                if (v && classify(v)) {
                    slot.obj = v;
                    LABLOGI("lab: %s resolved at %p via inflated %s", tag,
                            v, label.c_str());
                }
            }
        }
    }
    if (!slot.obj) {
        if (!slot.noneLogged) {
            slot.noneLogged = true;
            LABLOGI("lab: %s not resolved yet (registry walk and "
                    "inflated containers found nothing) - hunt retries "
                    "periodically",
                    tag);
        }
    } else {
        slot.noneLogged = false;
    }
    return slot.obj;
}

// The placement (Scrabble) game service.
static SvcSlot g_gameSvcSlot;
static bool IsGameServiceObj(void* obj) {
    auto& api = Api();
    Core& R = CoreRef();
    if (!obj || !api.object_get_class || !R.kGameService) return false;
    void* oc = api.object_get_class(obj);
    if (api.ClassIsOrDerives(oc, R.kGameService)) return true;
    if (R.kSvcInterface && api.class_is_assignable_from)
        return api.class_is_assignable_from(R.kSvcInterface, oc);
    return false;
}
static void* GameService() {
    Core& R = CoreRef();
    void* args[2] = {R.kGameService, R.kSvcInterface};
    const char* names[2] = {"ScrabbleGameService", "IScrabbleGameService"};
    return HuntService(g_gameSvcSlot,
                       [](void* o) { return IsGameServiceObj(o); }, args,
                       2, names, "ScrabbleGameService");
}

// ---- Ads pin (Brandon-ordered exception to lab purity) ----
// Brandon, 2026-11-30: "Add back the ad remove so there is no ads
// again." This is the product version's ads pin, carried over at
// his explicit direction — the ONLY product behaviour in the lab.
// While the lab payload is loaded, the profile model's
// ads-expiration DateTime is pinned to DateTime.MaxValue ticks, so
// the game treats ads as permanently removed. Always on: NO
// licensing, NO tiers, NO gating of any kind, and no restore — the
// pin is an in-memory write that lives and dies with the process.
// Resolution is the product-proven path: ScrabbleProfileService
// (registry walk / inflated ServiceContainer<T>, classified
// against the service class or its interface) -> its _self field
// @0x28 -> ScrabbleProfileModel -> the ads-expiration DateTime
// field @0x100 (dump-verified). The name literals for this block
// are SG_OBF-encrypted so the pinned field's name never appears in
// the binary. Re-checked every tick: if the game overwrites the
// value it is re-pinned on the next tick.

struct AdsPinState {
    bool classesDone = false;
    void* kSvc = nullptr, *kISvc = nullptr, *kModel = nullptr;
    int oSelf = -1, oExpiry = -1;
    SvcSlot svcSlot;
    bool pinLogged = false;
    bool failLogged = false;
};
static AdsPinState g_adsPin;

static constexpr int64_t kAdsPinMaxTicks = 3155378975999999999LL;

static void AdsPinResolveClasses() {
    if (g_adsPin.classesDone) return;
    auto& api = Api();
    auto& P = g_adsPin;
    Core& R = CoreRef();
    auto nsSvc = SG_OBF("Scrabble.Client.Player.Services");
    auto nmSvc = SG_OBF("ScrabbleProfileService");
    auto nsClient = SG_OBF("Scrabble.Client");
    auto nmISvc = SG_OBF("IScrabbleProfileService");
    auto nmModel = SG_OBF("ScrabbleProfileModel");
    auto fSelf = SG_OBF("_self");
    auto fExpiry = SG_OBF("<NoAdsExpiration>k__BackingField");
    P.kSvc = api.FindClassInAnyImage(nsSvc.c_str(), nmSvc.c_str());
    P.kISvc = api.FindClass(R.imgScrabble, nsClient.c_str(),
                            nmISvc.c_str());
    P.kModel = api.FindClass(R.imgScrabble, nsClient.c_str(),
                             nmModel.c_str());
    P.oSelf = LabOff(P.kSvc, fSelf.c_str(), 0x28,
                     "ProfileService._self");
    P.oExpiry = LabOff(P.kModel, fExpiry.c_str(), 0x100,
                       "ProfileModel.AdsExpiration");
    P.classesDone = true;
    LABLOGI("lab: ads pin classes svc=%p iSvc=%p model=%p", P.kSvc,
            P.kISvc, P.kModel);
}

static void* AdsPinService() {
    AdsPinResolveClasses();
    auto& P = g_adsPin;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kSvc && api.ClassIsOrDerives(oc, P.kSvc)) return true;
        if (P.kISvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kISvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kSvc, P.kISvc};
    const char* names[2] = {"ProfileService", "IProfileService"};
    return HuntService(P.svcSlot, classify, args, 2, names,
                       "ProfileService");
}

static void AdsPinTick() {
    auto& P = g_adsPin;
    AdsPinResolveClasses();
    void* svc = AdsPinService();
    void* model = nullptr;
    if (PtrOk(svc) && P.oSelf >= 0) {
        void* m = ReadPtr(svc, P.oSelf);
        if (PtrOk(m) && (!P.kModel || IsObjOf(m, P.kModel)))
            model = m;
    }
    if (!model || P.oExpiry < 0) {
        if (!P.failLogged) {
            P.failLogged = true;
            LABLOGI("lab: ads pin not active yet (service=%p "
                    "model=%p) - retrying quietly on later ticks",
                    svc, model);
        }
        return;
    }
    P.failLogged = false;
    int64_t cur = *(int64_t*)((char*)model + P.oExpiry);
    if (cur != kAdsPinMaxTicks) {
        if (!P.pinLogged) {
            P.pinLogged = true;
            LABLOGI("noads: pinned (was %lld)", (long long)cur);
        }
        *(int64_t*)((char*)model + P.oExpiry) = kAdsPinMaxTicks;
    }
}

// ---- Shared experiment helpers ----

struct LabShared {
    bool done = false;
    void* kPPManager = nullptr, *kMiniNet = nullptr, *kSitNGo = nullptr;
    int oPPModules = -1, oMiniProgress = -1;
    int oHdrType = -1, oHdrFtue = -1;
    int oSitTier = -1, oSitRoom = -1, oSitExt = -1;
};
static LabShared g_shared;

static void LabResolveShared() {
    if (g_shared.done) return;
    auto& api = Api();
    auto& S = g_shared;
    Core& R = CoreRef();
    S.kPPManager = api.FindClassInAnyImage(
        "Scrabble.Common.Models.TurnBased", "PPGameProgressManager");
    S.kMiniNet = api.FindClassInAnyImage(
        "Scrabble.Client.Minigames.Services", "MinigameNetworkingService");
    S.kSitNGo = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Core.DataParcels", "SitNGoDataParcel");
    S.oPPModules = LabOff(S.kPPManager, "<Modules>k__BackingField",
                          0x20, "PPGameProgressManager.Modules");
    S.oMiniProgress = LabOff(S.kMiniNet, "_gameProgressManager", 0x68,
                             "MinigameNetworkingService._gameProgressManager");
    S.oHdrType = LabOff(R.kGameHeader, "<GameType>k__BackingField",
                        0x58, "GameHeaderDataParcel.GameType");
    S.oHdrFtue = LabOff(R.kGameHeader, "<IsFtueGame>k__BackingField",
                        0x20, "GameHeaderDataParcel.IsFtueGame");
    S.oSitTier = LabOff(S.kSitNGo, "<TierId>k__BackingField", 0x10,
                        "SitNGoDataParcel.TierId");
    S.oSitRoom = LabOff(S.kSitNGo, "<RoomId>k__BackingField", 0x18,
                        "SitNGoDataParcel.RoomId");
    S.oSitExt = LabOff(S.kSitNGo, "<ExtensionsRemaining>k__BackingField",
                       0x24, "SitNGoDataParcel.ExtensionsRemaining");
    S.done = true;
}

static bool LabHeaderOk(void* header) {
    Core& R = CoreRef();
    return PtrOk(header) &&
           (!R.kGameHeader || IsObjOf(header, R.kGameHeader));
}

static std::string LabHeaderStr(void* header) {
    Core& R = CoreRef();
    if (!LabHeaderOk(header)) return "<no-header>";
    int locale = ReadInt(header, R.oHeaderLocale >= 0
                                     ? R.oHeaderLocale
                                     : 0x10);
    bool mHas = false;
    int mVal = -1;
    if (R.oHeaderGameMode >= 0) {
        mHas = *(const unsigned char*)((const char*)header +
                                       R.oHeaderGameMode) != 0;
        mVal = ReadInt(header, R.oHeaderGameMode + 4);
    }
    bool tHas = false;
    int tVal = -1;
    if (g_shared.oHdrType >= 0) {
        tHas = *(const unsigned char*)((const char*)header +
                                       g_shared.oHdrType) != 0;
        tVal = ReadInt(header, g_shared.oHdrType + 4);
    }
    bool ftue = g_shared.oHdrFtue >= 0
                    ? ReadBool(header, g_shared.oHdrFtue)
                    : false;
    char buf[192];
    std::snprintf(buf, sizeof(buf),
                  "locale=%d mode has=%d val=%d type has=%d val=%d "
                  "ftue=%d",
                  locale, mHas ? 1 : 0, mVal, tHas ? 1 : 0, tVal,
                  ftue ? 1 : 0);
    return buf;
}

static std::vector<std::string> LabModuleNames(void* progressMgr) {
    std::vector<std::string> names;
    if (!PtrOk(progressMgr) || g_shared.oPPModules < 0)
        return names;
    void* list = ReadPtr(progressMgr, g_shared.oPPModules);
    int size = 0;
    void* items = ListItems(list, &size);
    if (!items) return names;
    for (int i = 0; i < size && i < 64; ++i) {
        void* m = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(m)) continue;
        std::string n = Api().ObjClassFullName(m);
        names.push_back(n.empty() ? std::string("?") : n);
    }
    std::sort(names.begin(), names.end());
    return names;
}

static void* LabFindModule(void* progressMgr, void* moduleClass) {
    if (!PtrOk(progressMgr) || !moduleClass ||
        !Api().object_get_class || g_shared.oPPModules < 0)
        return nullptr;
    void* list = ReadPtr(progressMgr, g_shared.oPPModules);
    int size = 0;
    void* items = ListItems(list, &size);
    if (!items) return nullptr;
    for (int i = 0; i < size && i < 64; ++i) {
        void* m = ArrayElemPtr(items, (uint32_t)i);
        if (PtrOk(m) &&
            Api().ClassIsOrDerives(Api().object_get_class(m), moduleClass))
            return m;
    }
    return nullptr;
}

static const char* GameLocaleName(int loc) {
    switch (loc) {
        case 0: return "Unknown";
        case 1: return "English_US";
        case 2: return "English_GB";
        case 3: return "Spanish";
        case 4: return "Spanish_MX";
        case 5: return "Portuguese";
        case 6: return "Italian";
        case 7: return "German";
        case 8: return "Turkish";
        case 9: return "French";
        case 10: return "English_NASPA";
        case 11: return "Italian_Zanichelli";
        case 12: return "Dutch";
        case 13: return "Catalan";
        default: return "?";
    }
}

// ---- Tumbler networking service (census source only) ----

struct TumState {
    bool classesDone = false;
    void* kNetSvc = nullptr, *kINetSvc = nullptr, *kModule = nullptr;
    int oNetModule = -1, oNetMini = -1, oModHeader = -1,
        oModSitNGo = -1;
    SvcSlot netSlot;
};
static TumState g_tum;

static void TumResolveClasses() {
    if (g_tum.classesDone) return;
    auto& api = Api();
    auto& P = g_tum;
    P.kNetSvc = api.FindClassInAnyImage("Scrabble.Client.Tumbler.Services",
                                        "TumblerNetworkingService");
    P.kINetSvc = api.FindClassInAnyImage("Scrabble.Client.Tumbler.Services",
                                         "ITumblerNetworkingService");
    P.kModule = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Tumbler.Modules", "TumblerGameModule");
    P.oNetModule = LabOff(P.kNetSvc, "_gameModule", 0x58,
                          "TumblerNetworkingService._gameModule");
    P.oNetMini = LabOff(P.kNetSvc, "_minigameNetworking", 0x40,
                        "TumblerNetworkingService._minigameNetworking");
    P.oModHeader = LabOff(P.kModule, "_gameHeader", 0x30,
                          "TumblerGameModule._gameHeader");
    P.oModSitNGo = LabOff(P.kModule, "_sitNGoData", 0x40,
                          "TumblerGameModule._sitNGoData");
    P.classesDone = true;
}

static void* TumNetService() {
    TumResolveClasses();
    auto& P = g_tum;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kNetSvc && api.ClassIsOrDerives(oc, P.kNetSvc)) return true;
        if (P.kINetSvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kINetSvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kNetSvc, P.kINetSvc};
    const char* names[2] = {"TumblerNetworkingService",
                            "ITumblerNetworkingService"};
    return HuntService(P.netSlot, classify, args, 2, names,
                       "TumblerNetworkingService");
}


// ---- Daily Puzzle (shared state + experiment) ----
// Detection: DailyPuzzleService -> _gameProgress -> Modules list
// -> DailyPuzzleGameModule -> GameData parcel. The experiment logs
// the parcel inventory (tiles, required words, generator config)
// on session start and on any change, plus the progress
// observables (words played / scores). Two detector limits are
// recorded in the experiment file itself: parcel tiles carry list
// order only (PositionIndex lives on the client
// DailyPuzzleTileModel, not on parcel tiles), and direct selection
// indices are not parcel state.

struct DpState {
    bool classesDone = false;
    void* kSvc = nullptr, *kISvc = nullptr, *kModule = nullptr,
        *kParcel = nullptr, *kTileColl = nullptr, *kGenCfg = nullptr,
        *kPremiumTile = nullptr, *kPlayerParcel = nullptr;
    int oSvcProgress = -1, oModData = -1, oModHeader = -1,
        oModWordScore = -1, oModPieces = -1;
    int oParcelTiles = -1, oParcelReq = -1, oParcelGen = -1,
        oParcelPlayer = -1, oParcelAccepted = -1, oParcelKey = -1,
        oParcelMinScore = -1;
    int oCollTiles = -1, oGenPremium = -1, oGenWordLen = -1;
    int oPtType = -1, oPtScore = -1;
    int oPlScore = -1, oPlReq = -1, oPlBonus = -1, oPlBonusScore = -1;
    SvcSlot svcSlot;
    std::string lastSig;
    void* sigParcel = nullptr;
    int gen = -1;
    bool limitedLogged = false;
    CollLayout wordsSetLayout;
};
static DpState g_dp;

static void DpResolveClasses() {
    if (g_dp.classesDone) return;
    auto& api = Api();
    auto& P = g_dp;
    P.kSvc = api.FindClassInAnyImage(
        "Scrabble.Client.DailyPuzzle.Services", "DailyPuzzleService");
    P.kISvc = api.FindClassInAnyImage(
        "Scrabble.Client.DailyPuzzle.Services", "IDailyPuzzleService");
    P.kModule = api.FindClassInAnyImage(
        "Scrabble.Common.Game.DailyPuzzle.Modules",
        "DailyPuzzleGameModule");
    P.kParcel = api.FindClassInAnyImage(
        "Scrabble.Common.Game.DailyPuzzle.DataParcels",
        "DailyPuzzleDataParcel");
    P.kTileColl = api.FindClassInAnyImage("Scrabble.Common.Game.DailyPuzzle",
                                          "DailyPuzzleTileCollection");
    P.kGenCfg = api.FindClassInAnyImage(
        "Scrabble.Common.Game.DailyPuzzle.Configurations",
        "PremiumTileGeneratorConfiguration");
    P.kPremiumTile = api.FindClassInAnyImage(
        "Scrabble.Common.Models.WordPuzzles", "PremiumTile");
    P.kPlayerParcel = api.FindClassInAnyImage(
        "Scrabble.Common.Game.DailyPuzzle.DataParcels",
        "DailyPuzzlePlayerStateDataParcel");
    P.oSvcProgress = LabOff(P.kSvc, "_gameProgress", 0xD8,
                            "DailyPuzzleService._gameProgress");
    P.oModData = LabOff(P.kModule, "<GameData>k__BackingField", 0x30,
                        "DailyPuzzleGameModule.GameData");
    P.oModHeader = LabOff(P.kModule, "_gameHeader", 0x60,
                          "DailyPuzzleGameModule._gameHeader");
    P.oModWordScore = LabOff(P.kModule, "<WordScore>k__BackingField",
                             0x40, "DailyPuzzleGameModule.WordScore");
    P.oModPieces = LabOff(P.kModule,
                          "<ObtainedPuzzlePieces>k__BackingField", 0x3C,
                          "DailyPuzzleGameModule.ObtainedPuzzlePieces");
    P.oParcelTiles = LabOff(P.kParcel, "<TilesCollection>k__BackingField",
                            0x58, "DailyPuzzleDataParcel.TilesCollection");
    P.oParcelReq = LabOff(P.kParcel, "<RequiredWords>k__BackingField",
                          0x68, "DailyPuzzleDataParcel.RequiredWords");
    P.oParcelGen = LabOff(
        P.kParcel, "<PremiumTileGeneratorConfiguration>k__BackingField",
        0x90, "DailyPuzzleDataParcel.PremiumTileGeneratorConfiguration");
    P.oParcelPlayer = LabOff(P.kParcel, "<CurrentPlayer>k__BackingField",
                             0xC8, "DailyPuzzleDataParcel.CurrentPlayer");
    P.oParcelAccepted = LabOff(P.kParcel, "<AcceptedSizes>k__BackingField",
                               0xD0, "DailyPuzzleDataParcel.AcceptedSizes");
    P.oParcelKey = LabOff(P.kParcel, "<DailyPuzzleKey>k__BackingField",
                          0xA0, "DailyPuzzleDataParcel.DailyPuzzleKey");
    P.oParcelMinScore = LabOff(P.kParcel,
                               "<MinScoreToComplete>k__BackingField",
                               0xD8,
                               "DailyPuzzleDataParcel.MinScoreToComplete");
    P.oCollTiles = LabOff(P.kTileColl, "<Tiles>k__BackingField", 0x10,
                          "DailyPuzzleTileCollection.Tiles");
    P.oGenPremium = LabOff(P.kGenCfg, "<PremiumWeights>k__BackingField",
                           0x10, "PremiumTileGeneratorConfiguration."
                                 "PremiumWeights");
    P.oGenWordLen = LabOff(P.kGenCfg,
                           "<WordLengthWeights>k__BackingField", 0x18,
                           "PremiumTileGeneratorConfiguration."
                           "WordLengthWeights");
    P.oPtType = LabOff(P.kPremiumTile, "<Type>k__BackingField", 0x38,
                       "PremiumTile.Type");
    P.oPtScore = LabOff(P.kPremiumTile, "<Score>k__BackingField", 0x40,
                        "PremiumTile.Score");
    P.oPlScore = LabOff(P.kPlayerParcel, "<TotalScore>k__BackingField",
                        0x1C, "DailyPuzzlePlayerState.TotalScore");
    P.oPlReq = LabOff(P.kPlayerParcel,
                      "<RequiredWordsPlayed>k__BackingField", 0x20,
                      "DailyPuzzlePlayerState.RequiredWordsPlayed");
    P.oPlBonus = LabOff(P.kPlayerParcel,
                        "<BonusWordsPlayed>k__BackingField", 0x28,
                        "DailyPuzzlePlayerState.BonusWordsPlayed");
    P.oPlBonusScore = LabOff(P.kPlayerParcel,
                             "<BonusWordsScore>k__BackingField", 0x38,
                             "DailyPuzzlePlayerState.BonusWordsScore");
    P.classesDone = true;
    LABLOGI("lab: dailypuzzle classes svc=%p iSvc=%p module=%p parcel=%p "
           "tileColl=%p genCfg=%p playerParcel=%p",
           P.kSvc, P.kISvc, P.kModule, P.kParcel, P.kTileColl, P.kGenCfg,
           P.kPlayerParcel);
}

static void* DpService() {
    DpResolveClasses();
    auto& P = g_dp;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kSvc && api.ClassIsOrDerives(oc, P.kSvc)) return true;
        if (P.kISvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kISvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kSvc, P.kISvc};
    const char* names[2] = {"DailyPuzzleService", "IDailyPuzzleService"};
    return HuntService(P.svcSlot, classify, args, 2, names,
                       "DailyPuzzleService");
}

static void DailyPuzzleTick() {
    // 4.7.27 checkpoint 4: stage markers on the framework log, so
    // a crash inside this tick names the last completed stage.
    auto mark = [](const char* stage) {
        if (g_swTickMarkers.load())
            LABLOGI("tickmark: dailypuzzle %s", stage);
    };
    LabResolveShared();
    auto& P = g_dp;
    DpResolveClasses();
    int gen = LabArmGeneration();
    if (P.gen != gen) {
        P.gen = gen;
        P.lastSig.clear();
        P.sigParcel = nullptr;
        P.limitedLogged = false;
    }
    void* svc = DpService();
    void* progress =
        PtrOk(svc) ? ReadPtr(svc, P.oSvcProgress) : nullptr;
    void* module = LabFindModule(progress, P.kModule);
    if (!module) {
        if (!P.limitedLogged) {
            P.limitedLogged = true;
            LabWrite(
                "dailypuzzle",
                "dailypuzzle: detector limited - no Daily Puzzle "
                "session resolved yet (service=%p progress=%p); the "
                "parcel inventory logs when a session is live. "
                "Notes: parcel tiles carry list order only - "
                "PositionIndex lives on the client "
                "DailyPuzzleTileModel (0x34), not on parcel tiles; "
                "direct selection indices are not parcel state, so "
                "progress observables (words played, scores) are "
                "logged instead.",
                svc, progress);
        }
        P.lastSig.clear();
        P.sigParcel = nullptr;
        return;
    }
    P.limitedLogged = false;
    void* parcel = ReadPtr(module, P.oModData);
    if (!PtrOk(parcel) ||
        (P.kParcel && Api().object_get_class &&
         !Api().ClassIsOrDerives(Api().object_get_class(parcel),
                                 P.kParcel))) {
        if (P.sigParcel != module) {
            P.sigParcel = module;
            LabWrite("dailypuzzle",
                     "dailypuzzle: module=%p present but GameData "
                     "parcel unreadable (parcel=%p)",
                     module, parcel);
        }
        return;
    }

    std::string sig;
    std::string block;
    auto addLine = [&](const std::string& line) {
        sig += line;
        sig += "\n";
        if (!block.empty()) block += "\n";
        block += line;
    };

    void* keyStr = ReadPtr(parcel, P.oParcelKey);
    std::string key = keyStr ? Api().ReadString(keyStr) : "";
    int minScore = ReadInt(parcel, P.oParcelMinScore);
    std::vector<int> accepted;
    ReadIntListColl(ReadPtr(parcel, P.oParcelAccepted), accepted, 64);
    {
        std::string line = "dailypuzzle: session parcel=";
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%p key='%s' minScore=%d "
                                        "acceptedSizes=[",
                      parcel, key.c_str(), minScore);
        line += buf;
        for (size_t i = 0; i < accepted.size(); ++i) {
            if (i) line += ",";
            line += std::to_string(accepted[i]);
        }
        line += "]";
        addLine(line);
    }
    mark("post-ListItems(AcceptedSizes)");

    std::vector<std::string> reqWords;
    int reqTotal = 0;
    void* reqObj = ReadPtr(parcel, P.oParcelReq);
    if (PtrOk(reqObj))
        ReadStringsColl(reqObj, reqWords, 512, &reqTotal,
                        P.wordsSetLayout);
    {
        std::string line = "dailypuzzle: requiredWords=[";
        for (size_t i = 0; i < reqWords.size(); ++i) {
            if (i) line += " ";
            line += reqWords[i].empty() ? std::string("?") : reqWords[i];
        }
        line += "] total=" + std::to_string(reqTotal);
        addLine(line);
    }
    mark("post-RequiredWords");

    void* genCfg = ReadPtr(parcel, P.oParcelGen);
    if (PtrOk(genCfg)) {
        auto weightsStr = [&](void* arr, const char* firstField,
                              int firstFb) {
            std::string out = "[";
            if (PtrOk(arr) && IsArrayObj(arr)) {
                uint32_t n = ArrayLen(arr);
                if (n > 64) n = 64;
                void* ec = Api().ElementClassOfArrayObject(arr);
                int oFirst = ec ? Api().FieldOffsetQuiet(ec, firstField)
                                : -1;
                if (oFirst < 0) oFirst = firstFb;
                int oWeight = ec ? Api().FieldOffsetQuiet(
                                       ec, "<Weight>k__BackingField")
                                 : -1;
                if (oWeight < 0) oWeight = 0x14;
                bool firstOut = true;
                for (uint32_t i = 0; i < n; ++i) {
                    void* e = ArrayElemPtr(arr, i);
                    if (!PtrOk(e)) continue;
                    if (!firstOut) out += " ";
                    firstOut = false;
                    out += std::to_string(ReadInt(e, oFirst));
                    out += ":";
                    out += std::to_string(ReadInt(e, oWeight));
                }
            }
            out += "]";
            return out;
        };
        addLine("dailypuzzle: genConfig premiumWeights(type:weight)=" +
                weightsStr(ReadPtr(genCfg, P.oGenPremium),
                           "<PremiumType>k__BackingField", 0x10) +
                " wordLengthWeights(len:weight)=" +
                weightsStr(ReadPtr(genCfg, P.oGenWordLen),
                           "<WordLength>k__BackingField", 0x10));
    } else {
        addLine("dailypuzzle: genConfig <unreadable>");
    }

    void* coll = ReadPtr(parcel, P.oParcelTiles);
    void* tilesList = PtrOk(coll) ? ReadPtr(coll, P.oCollTiles)
                                  : nullptr;
    int tSize = 0;
    void* tItems = tilesList ? ListItems(tilesList, &tSize) : nullptr;
    if (tItems) {
        addLine("dailypuzzle: tiles count=" + std::to_string(tSize));
        for (int i = 0; i < tSize && i < 64; ++i) {
            void* tile = ArrayElemPtr(tItems, (uint32_t)i);
            std::string letter;
            if (PtrOk(tile) && CoreRef().oTileContent >= 0) {
                void* ls = *(void**)((char*)tile +
                                     CoreRef().oTileContent + 8);
                if (PtrOk(ls)) letter = Api().ReadString(ls);
            }
            char buf[160];
            std::snprintf(buf, sizeof(buf),
                          "dailypuzzle: tile pos=%d letter='%s' "
                          "type=%d score=%d",
                          i, letter.c_str(),
                          PtrOk(tile) ? ReadInt(tile, P.oPtType) : -999,
                          PtrOk(tile) ? ReadInt(tile, P.oPtScore)
                                      : -999);
            addLine(buf);
        }
    } else {
        addLine("dailypuzzle: tiles <unreadable>");
    }
    mark("post-tiles");

    void* player = ReadPtr(parcel, P.oParcelPlayer);
    {
        std::string line = "dailypuzzle: player ";
        if (PtrOk(player)) {
            char buf[160];
            std::snprintf(buf, sizeof(buf),
                          "totalScore=%d bonusWordsScore=%d ",
                          ReadInt(player, P.oPlScore),
                          ReadInt(player, P.oPlBonusScore));
            line += buf;
            std::vector<std::pair<std::string, int>> played;
            if (ReadStringIntDict(ReadPtr(player, P.oPlReq), played)) {
                std::sort(played.begin(), played.end());
                line += "requiredPlayed={";
                for (size_t i = 0; i < played.size(); ++i) {
                    if (i) line += " ";
                    line += played[i].first;
                    line += ":";
                    line += std::to_string(played[i].second);
                }
                line += "} ";
            }
            if (ReadStringIntDict(ReadPtr(player, P.oPlBonus), played)) {
                std::sort(played.begin(), played.end());
                line += "bonusPlayed={";
                for (size_t i = 0; i < played.size(); ++i) {
                    if (i) line += " ";
                    line += played[i].first;
                    line += ":";
                    line += std::to_string(played[i].second);
                }
                line += "}";
            }
        } else {
            line += "<unreadable>";
        }
        char buf[128];
        std::snprintf(buf, sizeof(buf),
                      " moduleWordScore=%d pieces=%d",
                      ReadInt(module, P.oModWordScore),
                      ReadInt(module, P.oModPieces));
        line += buf;
        addLine(line);
    }
    mark("post-player-dicts");

    if (P.sigParcel == parcel && sig == P.lastSig) {
        mark("tick-exit");
        return;
    }
    P.sigParcel = parcel;
    P.lastSig = sig;
    LabWrite("dailypuzzle", "%s", block.c_str());
    LabShotRequest("dailypuzzle", parcel, sig);
    mark("tick-exit");
}

// ---- placement experiment ----
// During placement-family sessions: on each turn/board change, log
// the BoardLayout.Extra dynamic premiums (FloatingMultipliers +
// ChangingMultipliers), plus ScrabbleFooterModel.SubmitAvailable
// transitions. The footer Submit RectTransform is NOT logged: the
// dump proves ScrabbleFooterVM._submitButton is an
// Observable<Action> (0xA0), not a RectTransform, and the live
// Submit RectTransform is not reachable via existing reader
// patterns (scene traversal is outside the approved invocation
// set) - the limitation is recorded in the experiment file itself.

struct PlaceState {
    bool resolved = false;
    int oLayoutExtra = -1, oSvcFooter = -1;
    void* footerClass = nullptr;
    int oFooterSubmit = -1;
    std::string lastSig;
    void* sigLayout = nullptr;
    int lastSubmit = -1;
    void* lastFooter = nullptr;
    void* rectNoteLayout = nullptr;
    int gen = -1;
    // v2 (4.7.25): per-completed-turn action + board logging.
    bool v2resolved = false;
    int oParcelBoardState = -1, oParcelActions = -1,
        oParcelPlayers = -1;
    int oLayoutW = -1, oLayoutH = -1, oLayoutSquares = -1;
    void* v2Parcel = nullptr;
    int v2ActionCount = -1;
    // specials (4.7.43): SquareModel Template dump state.
    bool sqTried = false;
    void* kSquareModel = nullptr;
    int oSqTemplate = -1;
    int oSvcDefSquares = -1, oSvcCusSquares = -1;
    void* specialsFailParcel = nullptr;
};
static PlaceState g_place;

// v2: the board as letter rows (Width x Height from the layout;
// '.' = empty square, '?' = a tile whose letter did not read).
static std::string PlaceBoardStr(void* parcel, void* layout) {
    auto& P = g_place;
    void* bs = ReadPtr(parcel, P.oParcelBoardState);
    if (!PtrOk(bs)) return "placement: board <no BoardState>";
    void* bc = Api().object_get_class(bs);
    static const char* kTilesNames[] = {"<Tiles>k__BackingField",
                                        "_tiles"};
    int oTiles = bc ? LabOffAny(bc, kTilesNames, 2, 0x20,
                                "BoardState.Tiles")
                    : 0x20;
    void* tiles = ReadPtr(bs, oTiles);
    int size = 0;
    void* items = ListItems(tiles, &size);
    int W = ReadShort(layout, P.oLayoutW);
    int H = ReadShort(layout, P.oLayoutH);
    if (!items || W <= 0 || H <= 0 || W > 32 || H > 32)
        return "placement: board <unreadable>";
    std::string out;
    for (int r = 0; r < H; ++r) {
        std::string row;
        for (int c = 0; c < W; ++c) {
            int idx = r * W + c;
            void* t = idx < size ? ArrayElemPtr(items, (uint32_t)idx)
                                 : nullptr;
            char ch = '.';
            if (PtrOk(t) && CoreRef().oTileContent >= 0) {
                void* ls = ReadPtr(t, CoreRef().oTileContent + 8);
                std::string s = ls ? Api().ReadString(ls) : "";
                ch = s.empty() ? '?' : s[0];
            }
            row += ch;
        }
        if (!out.empty()) out += "\n";
        out += "placement: board row " + std::to_string(r) + ": " +
               row;
    }
    return out;
}

// v2: the layout's base squares — every square whose
// (TileMultiplier, WordMultiplier) is not both zero, as
// idx:tileMult/wordMult (capped; the full count is logged).
static std::string PlaceSquaresStr(void* layout) {
    auto& P = g_place;
    void* sq = ReadPtr(layout, P.oLayoutSquares);
    std::vector<void*> elems;
    if (PtrOk(sq) && IsArrayObj(sq)) {
        uint32_t n = ArrayLen(sq);
        if (n > 4096) n = 4096;
        for (uint32_t i = 0; i < n; ++i)
            elems.push_back(ArrayElemPtr(sq, i));
    } else if (PtrOk(sq)) {
        int sz = 0;
        void* it = ListItems(sq, &sz);
        if (it)
            for (int i = 0; i < sz; ++i)
                elems.push_back(ArrayElemPtr(it, (uint32_t)i));
    }
    if (elems.empty()) return "<unreadable>";
    static const char* kTmNames[] = {"<TileMultiplier>k__BackingField",
                                     "_tileMultiplier"};
    static const char* kWmNames[] = {"<WordMultiplier>k__BackingField",
                                     "_wordMultiplier"};
    std::string out;
    void* sqClass = nullptr;
    int oTM = -1, oWM = -1, nonzero = 0;
    for (size_t i = 0; i < elems.size(); ++i) {
        void* s = elems[i];
        if (!PtrOk(s)) continue;
        void* sc = Api().object_get_class(s);
        if (sc && sc != sqClass) {
            sqClass = sc;
            oTM = LabOffAny(sc, kTmNames, 2, 0x14,
                            "Square.TileMultiplier");
            oWM = LabOffAny(sc, kWmNames, 2, 0x18,
                            "Square.WordMultiplier");
        }
        int tm = ReadInt(s, oTM), wm = ReadInt(s, oWM);
        if (tm == 0 && wm == 0) continue;
        ++nonzero;
        if (nonzero > 96) continue;
        if (!out.empty()) out += " ";
        out += std::to_string(i);
        out += ":";
        out += std::to_string(tm);
        out += "/";
        out += std::to_string(wm);
    }
    if (nonzero > 96)
        out += " ...(+" + std::to_string(nonzero - 96) + " more)";
    char tail[48];
    std::snprintf(tail, sizeof(tail), " [nonzero=%d of %zu]", nonzero,
                  elems.size());
    return out.empty() ? std::string("<all zero>") + tail : out + tail;
}

// specials (4.7.43): the per-square Template census of the
// client SquareModels behind the service's DefaultSquares /
// CustomSquares dictionaries — the grounded source for every
// special square. (The PremiumSquareGeneratorDataParcel's own
// BoardIndexes read null on device even in sessions where
// floating premiums demonstrably spawned; the generator
// squares live in these layout templates, not the parcel.)
// Dictionary choice follows the product rule the dragtest
// geometry uses: the dictionary whose live entry count equals
// the board size (want = Width * Height) wins, CustomSquares
// only when it alone matches. The Template offset resolves
// BY NAME on SquareModel (dump: <Template>k__BackingField
// @0x18); a disagreement with the dump value is reported on
// the framework log and the by-name offset is used. When the
// field cannot be resolved at all, returns the
// "<unreadable: template field>" line ONCE per session
// (keyed on the parcel) and "" afterwards — never a guess.
// One-time resolution of the SquareModel Template field
// (by name; dump offset 0x18) and the service's squares
// dictionary offsets, shared by PlaceSpecialsStr and the
// solver's blocked-square walk.
static void PlaceResolveSquares() {
    auto& P = g_place;
    if (P.sqTried) return;
    P.sqTried = true;
    Core& R = CoreRef();
    P.kSquareModel = Api().FindClassInAnyImage(
        "Scrabble.Client.Modules.Board.Logic", "SquareModel");
    if (P.kSquareModel) {
        P.oSqTemplate = Api().FieldOffsetQuiet(
            P.kSquareModel, "<Template>k__BackingField");
        if (P.oSqTemplate >= 0 && P.oSqTemplate != 0x18)
            LABLOGW("lab: offset SquareModel.Template = "
                    "0x%x (dump said 0x18) - using the "
                    "by-name offset",
                    P.oSqTemplate);
    }
    if (R.kGameService) {
        P.oSvcDefSquares = LabOff(
            R.kGameService, "<DefaultSquares>k__BackingField",
            0x50, "svc DefaultSquares");
        P.oSvcCusSquares = LabOff(
            R.kGameService, "<CustomSquares>k__BackingField",
            0x58, "svc CustomSquares");
    }
}

static std::string PlaceSpecialsStr(void* svc, void* parcel,
                                    int want) {
    auto& P = g_place;
    PlaceResolveSquares();
    if (P.oSqTemplate < 0 || !PtrOk(svc)) {
        if (P.specialsFailParcel != parcel) {
            P.specialsFailParcel = parcel;
            return "placement: specials <unreadable: template "
                   "field>";
        }
        return "";
    }
    auto collect = [&](int off,
                       std::vector<std::pair<int, int>>& out) {
        out.clear();
        if (off < 0) return;
        void* dict = ReadPtr(svc, off);
        if (!PtrOk(dict)) return;
        ForEachEntry(dict, true, DictLayout(),
                     [&](int, void* keyPtr, void* valObj) {
                         if (!PtrOk(valObj)) return;
                         int idx = (int)(uintptr_t)keyPtr;
                         int tmpl = ReadInt(valObj, P.oSqTemplate);
                         out.push_back({idx, tmpl});
                     });
    };
    std::vector<std::pair<int, int>> defPairs, cusPairs;
    collect(P.oSvcDefSquares, defPairs);
    collect(P.oSvcCusSquares, cusPairs);
    const std::vector<std::pair<int, int>>& chosen =
        ((int)cusPairs.size() == want &&
         (int)defPairs.size() != want)
            ? cusPairs
            : defPairs;
    return "placement: specials " + FormatSpecialSquares(chosen);
}

// ---- Adventure data block (placement experiment, 4.7.42) ----
// When the placement session's module list contains the
// Adventures module, additionally log the Adventure parcels
// the placement experiment never read (RESEARCH-ADVENTURE-
// DEEP.md §7). Detection reuses the census machinery: the
// live module instances hang off PPGameProgressManager
// .Modules (reached via BoardModel._gameProgress), and each
// module carries its parcel on the field the report names.
// Hearts are NOT game state — they live in the client
// service layer (AdventuresService.HeartsController._model)
// and are hunted through the registries like every other
// service. Cadence (AdvMaybeLog, called at the end of
// PlacementTick): the full block logs once when an Adventure
// session is first detected, then again whenever the parcel
// Actions count changes — one block per completed turn,
// aligned with the v2 per-action lines. Every read is
// defensive: a missing module/parcel/field logs <absent> or
// <unreadable> and never aborts the block or the tick. All
// lines go to experiment-placement.log, "adventure:"-prefixed.

struct AdvState {
    bool classesDone = false;
    void* kAdvModule = nullptr, *kGoldenModule = nullptr,
        *kGenModule = nullptr, *kRandModule = nullptr,
        *kWinModule = nullptr, *kTargetModule = nullptr,
        *kTurnLimitModule = nullptr, *kFinishModule = nullptr,
        *kDailyModule = nullptr, *kMetaModule = nullptr,
        *kBoostModule = nullptr;
    void* kAdvSvc = nullptr, *kAdvISvc = nullptr;
    SvcSlot svcSlot;
    int gen = -1;
    void* sessionModule = nullptr;
    int lastActions = -1;
    bool heartsFailLogged = false;
};
static AdvState g_adv;

static void AdvResolveClasses() {
    auto& A = g_adv;
    if (A.classesDone) return;
    A.classesDone = true;
    auto& api = Api();
    Core& R = CoreRef();
    LabResolveShared();
    const char* kCoreNs = "Scrabble.Common.Game.Core.Modules";
    const char* kScrNs = "Scrabble.Common.Game.Scrabble.Modules";
    A.kAdvModule = api.FindClass(R.imgCommon, kCoreNs,
                                 "AdventuresGameModule");
    A.kGoldenModule = api.FindClass(R.imgCommon, kCoreNs,
                                    "GoldenTileGameModule");
    A.kGenModule = api.FindClass(R.imgCommon, kCoreNs,
                                 "PremiumSquareGeneratorGameModule");
    A.kRandModule = api.FindClass(R.imgCommon, kCoreNs,
                                  "RandomPremiumSquareGameModule");
    A.kWinModule = api.FindClass(R.imgCommon, kCoreNs,
                                 "WinningConditionsModule");
    A.kTargetModule = api.FindClass(R.imgCommon, kCoreNs,
                                    "TargetScoreModule");
    A.kTurnLimitModule = api.FindClass(R.imgCommon, kCoreNs,
                                       "TurnLimitGameModule");
    A.kFinishModule = api.FindClass(R.imgCommon, kCoreNs,
                                    "FinishLineModule");
    A.kDailyModule = api.FindClass(R.imgCommon, kCoreNs,
                                   "DailyPointsModule");
    A.kMetaModule = api.FindClass(R.imgCommon, kScrNs,
                                  "MetagameGameModule");
    A.kBoostModule = api.FindClass(R.imgCommon, kScrNs,
                                   "ScrabbleBoostModule");
    A.kAdvSvc = api.FindClass(
        R.imgScrabble, "Scrabble.Client.Adventures.Services",
        "AdventuresService");
    A.kAdvISvc = api.FindClass(
        R.imgScrabble, "Scrabble.Client.Adventures.Services",
        "IAdventuresService");
    LABLOGI("lab: adventure classes adv=%p golden=%p gen=%p "
            "rand=%p win=%p target=%p turnLimit=%p finish=%p "
            "daily=%p meta=%p boost=%p advSvc=%p advISvc=%p",
            A.kAdvModule, A.kGoldenModule, A.kGenModule,
            A.kRandModule, A.kWinModule, A.kTargetModule,
            A.kTurnLimitModule, A.kFinishModule, A.kDailyModule,
            A.kMetaModule, A.kBoostModule, A.kAdvSvc, A.kAdvISvc);
}

// Name-first field offset on a live object's own class, with
// the report's dump offset as fallback (LabOff semantics).
static int AdvOff(void* obj, const char* name, int fallback,
                  const char* what) {
    if (!PtrOk(obj) || !Api().object_get_class) return fallback;
    return LabOff(Api().object_get_class(obj), name, fallback,
                  what);
}

static std::string AdvReadStr(void* obj, int off) {
    if (!PtrOk(obj) || off < 0) return "";
    void* s = ReadPtr(obj, off);
    return s ? Api().ReadString(s) : "";
}

static float AdvReadFloat(const void* obj, int off) {
    if (!obj || off < 0) return 0.0f;
    float f = 0.0f;
    std::memcpy(&f, (const char*)obj + off, sizeof(f));
    return f;
}

static int64_t AdvReadI64(const void* obj, int off) {
    if (!obj || off < 0) return 0;
    int64_t v = 0;
    std::memcpy(&v, (const char*)obj + off, sizeof(v));
    return v;
}

// Raw dictionary walk, following ReadIntDict's proven entry
// layout resolution, generalised over the key/value shapes
// the Adventure parcels use (ushort or int keys, object
// values). Entries with a negative hashCode are free slots.
struct AdvDict {
    const char* base = nullptr;
    uint32_t arrLen = 0;
    int count = 0;
    size_t stride = 0;
    int hashOff = -1, keyOff = -1, valOff = -1;
};

static bool AdvDictOpen(void* dict, AdvDict& D) {
    D = AdvDict();
    auto& api = Api();
    if (!PtrOk(dict) || !api.object_get_class) return false;
    void* dc = api.object_get_class(dict);
    int entriesOff = api.FieldOffsetQuiet(dc, "_entries");
    int countOff = api.FieldOffsetQuiet(dc, "_count");
    if (entriesOff < 0 || countOff < 0) return false;
    void* entries = ReadPtr(dict, entriesOff);
    int count = ReadInt(dict, countOff);
    if (!PtrOk(entries) || count < 0 || count > 512) return false;
    uint32_t arrLen = ArrayLen(entries);
    if (arrLen == 0 || arrLen > 4096) return false;
    void* elemClass = api.ElementClassOfArrayObject(entries);
    if (!elemClass) return false;
    int h = api.FieldOffsetQuiet(elemClass, "hashCode");
    int k = api.FieldOffsetQuiet(elemClass, "key");
    int v = api.FieldOffsetQuiet(elemClass, "value");
    if (h < 0x10 || k < 0x10 || v < 0x10) return false;
    size_t stride = api.class_array_element_size
                        ? api.class_array_element_size(elemClass)
                        : 0;
    if (stride == 0 || stride > 64) return false;
    D.base = (const char*)entries + 0x20;
    D.arrLen = arrLen;
    D.count = count;
    D.stride = stride;
    D.hashOff = h - 0x10;
    D.keyOff = k - 0x10;
    D.valOff = v - 0x10;
    return true;
}

static bool AdvDictIntPtr(void* dict,
                          std::vector<std::pair<int, void*>>& out) {
    AdvDict D;
    if (!AdvDictOpen(dict, D)) return false;
    out.clear();
    int seen = 0;
    for (uint32_t i = 0; i < D.arrLen && seen < D.count; ++i) {
        const char* e = D.base + (size_t)i * D.stride;
        if (*(const int*)(e + D.hashOff) < 0) continue;
        ++seen;
        out.push_back({*(const int*)(e + D.keyOff),
                       *(void* const*)(e + D.valOff)});
    }
    std::sort(out.begin(), out.end(),
              [](const std::pair<int, void*>& a,
                 const std::pair<int, void*>& b) {
                  return a.first < b.first;
              });
    return true;
}

static bool AdvDictShortPtr(
    void* dict, std::vector<std::pair<int, void*>>& out) {
    AdvDict D;
    if (!AdvDictOpen(dict, D)) return false;
    out.clear();
    int seen = 0;
    for (uint32_t i = 0; i < D.arrLen && seen < D.count; ++i) {
        const char* e = D.base + (size_t)i * D.stride;
        if (*(const int*)(e + D.hashOff) < 0) continue;
        ++seen;
        out.push_back(
            {(int)(*(const unsigned short*)(e + D.keyOff)),
             *(void* const*)(e + D.valOff)});
    }
    std::sort(out.begin(), out.end(),
              [](const std::pair<int, void*>& a,
                 const std::pair<int, void*>& b) {
                  return a.first < b.first;
              });
    return true;
}

// Item 1: AdventureDataParcel via AdventuresGameModule
// ._adventureDataParcel @0x28 — level/stage/retry identity,
// QuarantinedLetters, QuarantineTurns, rack modifiers.
static void AdvLogSession(void* advModule) {
    void* p = ReadPtr(advModule,
                      AdvOff(advModule, "_adventureDataParcel",
                             0x28,
                             "AdventuresGameModule._adventureDataParcel"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: session module=%p parcel=<absent>",
                 advModule);
        return;
    }
    std::string key = AdvReadStr(
        p, AdvOff(p, "<TreeClimbKey>k__BackingField", 0x10,
                  "AdventureDataParcel.TreeClimbKey"));
    std::string levelId = AdvReadStr(
        p, AdvOff(p, "<LevelId>k__BackingField", 0x40,
                  "AdventureDataParcel.LevelId"));
    int purchased = ReadInt(
        p, AdvOff(p, "<PurchasedExtensions>k__BackingField",
                  0x18, "AdventureDataParcel.PurchasedExtensions"));
    int run = ReadInt(p, AdvOff(p, "<Run>k__BackingField", 0x1C,
                                "AdventureDataParcel.Run"));
    int level = ReadInt(p, AdvOff(p, "<Level>k__BackingField",
                                  0x20, "AdventureDataParcel.Level"));
    int qTurns = ReadInt(
        p, AdvOff(p, "<QuarantineTurns>k__BackingField", 0x38,
                  "AdventureDataParcel.QuarantineTurns"));
    int stage = ReadInt(
        p, AdvOff(p, "<StageNumber>k__BackingField", 0x48,
                  "AdventureDataParcel.StageNumber"));
    int retry = ReadInt(
        p, AdvOff(p, "<RetryNumber>k__BackingField", 0x4C,
                  "AdventureDataParcel.RetryNumber"));
    LabWrite("placement",
             "adventure: session module=%p parcel=%p "
             "treeClimbKey='%s' levelId='%s' level=%d stage=%d "
             "run=%d retry=%d purchasedExtensions=%d "
             "quarantineTurns=%d",
             advModule, p, key.c_str(), levelId.c_str(), level,
             stage, run, retry, purchased, qTurns);
    void* qdict = ReadPtr(
        p, AdvOff(p, "<QuarantinedLetters>k__BackingField", 0x28,
                  "AdventureDataParcel.QuarantinedLetters"));
    if (!PtrOk(qdict)) {
        LabWrite("placement", "adventure: quarantine <absent>");
    } else {
        std::vector<std::pair<int, void*>> q;
        if (!AdvDictShortPtr(qdict, q)) {
            LabWrite("placement",
                     "adventure: quarantine <unreadable>");
        } else {
            std::string entries;
            size_t n = q.size() < 64 ? q.size() : 64;
            for (size_t i = 0; i < n; ++i) {
                void* lt = q[i].second;
                std::string letter =
                    PtrOk(lt)
                        ? AdvReadStr(
                              lt,
                              AdvOff(lt,
                                     "<Letter>k__BackingField",
                                     0x10,
                                     "QuarantineTurnLetter.Letter"))
                        : "";
                int turn =
                    PtrOk(lt)
                        ? ReadInt(lt,
                                  AdvOff(lt,
                                         "<Turn>k__BackingField",
                                         0x18,
                                         "QuarantineTurnLetter.Turn"))
                        : -1;
                if (i) entries += " ";
                entries += std::to_string(q[i].first);
                entries += ":'" + letter + "'@";
                entries += std::to_string(turn);
            }
            if (q.size() > n)
                entries += " ...(+" +
                           std::to_string(q.size() - n) + " more)";
            LabWrite("placement",
                     "adventure: quarantine entries=%zu {%s}",
                     q.size(), entries.c_str());
        }
    }
    void* mods = ReadPtr(
        p, AdvOff(p, "<AdventuresRackModifiers>k__BackingField",
                  0x30, "AdventureDataParcel.AdventuresRackModifiers"));
    if (!PtrOk(mods)) {
        LabWrite("placement",
                 "adventure: rackModifiers <absent>");
        return;
    }
    int maxRetries = ReadInt(
        mods, AdvOff(mods, "<MaxRackRetries>k__BackingField",
                     0x10, "AdventuresRackModifiers.MaxRackRetries"));
    void* rt = ReadPtr(
        mods, AdvOff(mods, "<RackType>k__BackingField", 0x18,
                     "AdventuresRackModifiers.RackType"));
    if (!PtrOk(rt)) {
        LabWrite("placement",
                 "adventure: rackModifiers maxRetries=%d "
                 "rackType=<absent>",
                 maxRetries);
        return;
    }
    std::string label = AdvReadStr(
        rt, AdvOff(rt, "<Label>k__BackingField", 0x10,
                   "AdventuresRackTypeConfig.Label"));
    int pw = ReadInt(rt, AdvOff(rt, "<PossibleWords>k__BackingField",
                                0x18,
                                "AdventuresRackTypeConfig.PossibleWords"));
    int was = ReadInt(
        rt, AdvOff(rt, "<WordsAvgScore>k__BackingField", 0x1C,
                   "AdventuresRackTypeConfig.WordsAvgScore"));
    int wal = ReadInt(
        rt, AdvOff(rt, "<WordsAvgLength>k__BackingField", 0x20,
                   "AdventuresRackTypeConfig.WordsAvgLength"));
    LabWrite("placement",
             "adventure: rackModifiers maxRetries=%d "
             "rackType={label='%s' possibleWords=%d "
             "wordsAvgScore=%d wordsAvgLength=%d}",
             maxRetries, label.c_str(), pw, was, wal);
}

// Item 2: GoldenTileDataParcel via GoldenTileGameModule
// ._goldenTiles @0x28.
static void AdvLogGolden(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kGoldenModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: golden <absent: module not in "
                 "session>");
        return;
    }
    void* p = ReadPtr(mod, AdvOff(mod, "_goldenTiles", 0x28,
                                  "GoldenTileGameModule._goldenTiles"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: golden module=%p parcel=<absent>",
                 mod);
        return;
    }
    int score = ReadInt(
        p, AdvOff(p, "<GoldenTileScore>k__BackingField", 0x20,
                  "GoldenTileDataParcel.GoldenTileScore"));
    std::vector<int> idx;
    void* idxList = ReadPtr(
        p, AdvOff(p, "<BoardIndexes>k__BackingField", 0x10,
                  "GoldenTileDataParcel.BoardIndexes"));
    bool idxOk = PtrOk(idxList) && ReadIntListColl(idxList, idx, 256);
    void* genDict = ReadPtr(
        p, AdvOff(p, "<GeneratedTilesPerPlayer>k__BackingField",
                  0x18,
                  "GoldenTileDataParcel.GeneratedTilesPerPlayer"));
    std::vector<std::pair<int, void*>> players;
    bool genOk = PtrOk(genDict) && AdvDictIntPtr(genDict, players);
    LabWrite("placement",
             "adventure: golden module=%p parcel=%p "
             "goldenTileScore=%d boardIndexes=[%s] "
             "generatedPlayers=%s",
             mod, p, score,
             idxOk ? AdvJoinInts(idx, 128).c_str() : "<unreadable>",
             genOk ? std::to_string(players.size()).c_str()
                   : "<unreadable>");
    if (!genOk) return;
    for (auto& kv : players) {
        int tsz = 0;
        void* items = ListItems(kv.second, &tsz);
        std::string entries;
        if (items) {
            int cap = tsz < 32 ? tsz : 32;
            for (int i = 0; i < cap; ++i) {
                void* t = ArrayElemPtr(items, (uint32_t)i);
                if (!PtrOk(t)) continue;
                int src = ReadInt(
                    t, AdvOff(t, "<SourceBoardIndex>k__BackingField",
                              0x10, "GoldenTile.SourceBoardIndex"));
                std::string letter = AdvReadStr(
                    t, AdvOff(t, "<Letter>k__BackingField", 0x18,
                              "GoldenTile.Letter"));
                int sc = ReadInt(
                    t, AdvOff(t, "<Score>k__BackingField", 0x20,
                              "GoldenTile.Score"));
                if (!entries.empty()) entries += " ";
                entries += std::to_string(src) + ":'" + letter +
                           "':" + std::to_string(sc);
            }
        }
        LabWrite("placement",
                 "adventure: golden player=%d tiles=%d {%s}",
                 kv.first, tsz, entries.c_str());
    }
}

// Item 3: BoardState.ScoreOverrides @0x28 + per-tile
// Tile.ScoreOverride @0x34 (Nullable<ushort>: hasValue byte
// at +0, value at +2), alongside the board the placement
// experiment already logs.
static void AdvLogOverrides(void* parcel) {
    void* bs = (g_place.oParcelBoardState >= 0)
                   ? ReadPtr(parcel, g_place.oParcelBoardState)
                   : nullptr;
    if (!PtrOk(bs)) {
        LabWrite("placement",
                 "adventure: scoreOverrides <unreadable: no "
                 "BoardState>");
        return;
    }
    void* dict = ReadPtr(
        bs, AdvOff(bs, "<ScoreOverrides>k__BackingField", 0x28,
                   "BoardState.ScoreOverrides"));
    std::string dictStr;
    if (!PtrOk(dict)) {
        dictStr = "<absent>";
    } else {
        std::vector<std::pair<int, int>> pairs;
        if (ReadIntDict(dict, pairs)) {
            std::sort(pairs.begin(), pairs.end());
            dictStr = std::to_string(pairs.size()) + " {" +
                      AdvJoinPairs(pairs, 128) + "}";
        } else {
            dictStr = "<unreadable>";
        }
    }
    std::vector<std::pair<int, int>> tilePairs;
    bool tilesOk = false;
    void* bc = Api().object_get_class(bs);
    static const char* kTilesNames[] = {"<Tiles>k__BackingField",
                                        "_tiles"};
    int oTiles = bc ? LabOffAny(bc, kTilesNames, 2, 0x20,
                                "BoardState.Tiles")
                    : 0x20;
    void* tiles = ReadPtr(bs, oTiles);
    int tsz = 0;
    void* items = ListItems(tiles, &tsz);
    if (items) {
        tilesOk = true;
        void* tileClass = nullptr;
        int oBoardIdx = -1, oOverride = -1;
        for (int i = 0; i < tsz; ++i) {
            void* t = ArrayElemPtr(items, (uint32_t)i);
            if (!PtrOk(t)) continue;
            void* tc = Api().object_get_class(t);
            if (tc && tc != tileClass) {
                tileClass = tc;
                oBoardIdx = LabOff(tc, "<BoardIndex>k__BackingField",
                                   0x30, "Tile.BoardIndex");
                oOverride = LabOff(tc, "<ScoreOverride>k__BackingField",
                                   0x34, "Tile.ScoreOverride");
            }
            if (oOverride < 0) continue;
            const unsigned char* raw =
                (const unsigned char*)t + oOverride;
            if (!raw[0]) continue;  // Nullable hasValue
            int val = (int)(raw[2] | (raw[3] << 8));
            int bidx = oBoardIdx >= 0 ? ReadInt(t, oBoardIdx) : i;
            tilePairs.push_back({bidx, val});
        }
        std::sort(tilePairs.begin(), tilePairs.end());
    }
    LabWrite("placement",
             "adventure: scoreOverrides dict=%s tileOverrides=%s "
             "{%s}",
             dictStr.c_str(),
             tilesOk ? std::to_string(tilePairs.size()).c_str()
                     : "<unreadable>",
             AdvJoinPairs(tilePairs, 128).c_str());
}

// Item 4: PremiumSquareGeneratorDataParcel via
// PremiumSquareGeneratorGameModule._generators @0x38.
static void AdvLogGenerators(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kGenModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: generators <absent: module not in "
                 "session>");
        return;
    }
    void* p = ReadPtr(
        mod, AdvOff(mod, "_generators", 0x38,
                    "PremiumSquareGeneratorGameModule._generators"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: generators module=%p parcel=<absent>",
                 mod);
        return;
    }
    std::vector<int> idx;
    void* idxList = ReadPtr(
        p, AdvOff(p, "<BoardIndexes>k__BackingField", 0x10,
                  "PremiumSquareGeneratorDataParcel.BoardIndexes"));
    bool idxOk = PtrOk(idxList) && ReadIntListColl(idxList, idx, 256);
    int bonus = ReadInt(
        p, AdvOff(p, "<BonusAmount>k__BackingField", 0x18,
                  "PremiumSquareGeneratorDataParcel.BonusAmount"));
    void* pgDict = ReadPtr(
        p, AdvOff(p, "<PlayerGenerated>k__BackingField", 0x20,
                  "PremiumSquareGeneratorDataParcel.PlayerGenerated"));
    std::vector<std::pair<int, void*>> players;
    bool pgOk = PtrOk(pgDict) && AdvDictIntPtr(pgDict, players);
    LabWrite("placement",
             "adventure: generators module=%p parcel=%p "
             "boardIndexes=[%s] bonusAmount=%d playerGenerated=%s",
             mod, p,
             idxOk ? AdvJoinInts(idx, 128).c_str() : "<unreadable>",
             bonus,
             pgOk ? std::to_string(players.size()).c_str()
                  : (PtrOk(pgDict) ? "<unreadable>" : "<absent>"));
    if (!pgOk) return;
    for (auto& kv : players) {
        void* ssg =
            PtrOk(kv.second)
                ? ReadPtr(kv.second,
                          AdvOff(kv.second,
                                 "<SourceSquareGenerated>k__BackingField",
                                 0x10,
                                 "PlayerGeneratedPremiumSquares."
                                 "SourceSquareGenerated"))
                : nullptr;
        std::vector<std::pair<int, void*>> srcs;
        std::string entries;
        if (PtrOk(ssg) && AdvDictIntPtr(ssg, srcs)) {
            for (auto& skv : srcs) {
                std::vector<int> gen;
                bool gOk = PtrOk(skv.second) &&
                           ReadIntListColl(skv.second, gen, 128);
                if (!entries.empty()) entries += " ";
                entries += std::to_string(skv.first) + ":[";
                entries += gOk ? AdvJoinInts(gen, 64)
                               : std::string("<unreadable>");
                entries += "]";
            }
        } else {
            entries = "<unreadable>";
        }
        LabWrite("placement",
                 "adventure: generators player=%d {%s}",
                 kv.first, entries.c_str());
    }
}

// Item 5: RandomPremiumSquareDataParcel via
// RandomPremiumSquareGameModule._randomSquares @0x38.
static void AdvLogRandomSquares(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kRandModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: randomSquares <absent: module not "
                 "in session>");
        return;
    }
    void* p = ReadPtr(
        mod, AdvOff(mod, "_randomSquares", 0x38,
                    "RandomPremiumSquareGameModule._randomSquares"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: randomSquares module=%p "
                 "parcel=<absent>",
                 mod);
        return;
    }
    void* dict = ReadPtr(
        p, AdvOff(p, "<PremiumSquares>k__BackingField", 0x10,
                  "RandomPremiumSquareDataParcel.PremiumSquares"));
    std::vector<std::pair<int, void*>> squares;
    if (!PtrOk(dict) || !AdvDictIntPtr(dict, squares)) {
        LabWrite("placement",
                 "adventure: randomSquares module=%p parcel=%p "
                 "squares=<unreadable>",
                 mod, p);
        return;
    }
    std::string entries;
    size_t n = squares.size() < 96 ? squares.size() : 96;
    for (size_t i = 0; i < n; ++i) {
        void* sq = squares[i].second;
        int type = PtrOk(sq)
                       ? ReadInt(sq,
                                 AdvOff(sq, "<Type>k__BackingField",
                                        0x10,
                                        "BoardRandomPremiumSquare.Type"))
                       : -1;
        int spinning =
            PtrOk(sq) ? (ReadBool(sq,
                                  AdvOff(sq,
                                         "<IsSpinning>k__BackingField",
                                         0x14,
                                         "BoardRandomPremiumSquare."
                                         "IsSpinning"))
                             ? 1
                             : 0)
                      : -1;
        if (i) entries += " ";
        entries += std::to_string(squares[i].first) +
                   ":type=" + std::to_string(type) +
                   " spinning=" + std::to_string(spinning);
    }
    if (squares.size() > n)
        entries += " ...(+" +
                   std::to_string(squares.size() - n) + " more)";
    LabWrite("placement",
             "adventure: randomSquares module=%p parcel=%p "
             "squares=%zu {%s}",
             mod, p, squares.size(), entries.c_str());
}

// Item 6: WinningConditionsDataParcel via
// WinningConditionsModule._winningConditionsData @0x28.
static void AdvLogWinning(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kWinModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: winning <absent: module not in "
                 "session>");
        return;
    }
    void* p = ReadPtr(
        mod, AdvOff(mod, "_winningConditionsData", 0x28,
                    "WinningConditionsModule._winningConditionsData"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: winning module=%p parcel=<absent>",
                 mod);
        return;
    }
    int oT = AdvOff(p, "<TargetConditions>k__BackingField", 0x10,
                    "WinningConditionsDataParcel.TargetConditions");
    int oR = AdvOff(p, "<ReachedConditions>k__BackingField",
                    0x11,
                    "WinningConditionsDataParcel.ReachedConditions");
    int target = oT >= 0
                     ? (int)(*(const unsigned char*)((const char*)p +
                                                     oT))
                     : -1;
    int reached = oR >= 0
                      ? (int)(*(const unsigned char*)((const char*)p +
                                                      oR))
                      : -1;
    int all = ReadBool(p, AdvOff(p, "<AllConditions>k__BackingField",
                                 0x12,
                                 "WinningConditionsDataParcel."
                                 "AllConditions"))
                  ? 1
                  : 0;
    LabWrite("placement",
             "adventure: winning module=%p parcel=%p "
             "targetConditions=%d reachedConditions=%d "
             "allConditions=%d",
             mod, p, target, reached, all);
}

// Item 7: the goal parcels. TargetScoreDataParcel rides the
// TargetScoreModule's handler (TargetScoreModule
// ._targetScoreHandler @0x28 -> TargetScoreHandler
// ._targetScoreData @0x10); TurnLimitDataParcel rides
// TurnLimitGameModule._turnLimitData @0x28; FinishLineDataParcel
// rides the FinishLineModule's handler (FinishLineModule
// ._finishLineHandler @0x30 -> FinishLineHandler
// ._finishLineData @0x10).
static void AdvLogGoals(void* progressMgr) {
    void* tsMod = LabFindModule(progressMgr, g_adv.kTargetModule);
    void* tsHandler =
        tsMod ? ReadPtr(tsMod,
                        AdvOff(tsMod, "_targetScoreHandler", 0x28,
                               "TargetScoreModule._targetScoreHandler"))
              : nullptr;
    void* tsParcel =
        PtrOk(tsHandler)
            ? ReadPtr(tsHandler,
                      AdvOff(tsHandler, "_targetScoreData", 0x10,
                             "TargetScoreHandler._targetScoreData"))
            : nullptr;
    if (!PtrOk(tsParcel)) {
        LabWrite("placement",
                 "adventure: targetScore <absent>");
    } else {
        int target = ReadInt(
            tsParcel,
            AdvOff(tsParcel, "<TargetScore>k__BackingField", 0x10,
                   "TargetScoreDataParcel.TargetScore"));
        int status = ReadInt(
            tsParcel,
            AdvOff(tsParcel, "<StatusOnExpire>k__BackingField",
                   0x14, "TargetScoreDataParcel.StatusOnExpire"));
        LabWrite("placement",
                 "adventure: targetScore parcel=%p targetScore=%d "
                 "statusOnExpire=%d",
                 tsParcel, target, status);
    }
    void* tlMod = LabFindModule(progressMgr, g_adv.kTurnLimitModule);
    void* tlParcel =
        tlMod ? ReadPtr(tlMod,
                        AdvOff(tlMod, "_turnLimitData", 0x28,
                               "TurnLimitGameModule._turnLimitData"))
              : nullptr;
    if (!PtrOk(tlParcel)) {
        LabWrite("placement", "adventure: turnLimit <absent>");
    } else {
        int limit = ReadInt(
            tlParcel,
            AdvOff(tlParcel, "<TurnLimit>k__BackingField", 0x10,
                   "TurnLimitDataParcel.TurnLimit"));
        int status = ReadInt(
            tlParcel,
            AdvOff(tlParcel, "<StatusOnExpire>k__BackingField",
                   0x14, "TurnLimitDataParcel.StatusOnExpire"));
        LabWrite("placement",
                 "adventure: turnLimit parcel=%p turnLimit=%d "
                 "statusOnExpire=%d",
                 tlParcel, limit, status);
    }
    void* flMod = LabFindModule(progressMgr, g_adv.kFinishModule);
    void* flHandler =
        flMod ? ReadPtr(flMod,
                        AdvOff(flMod, "_finishLineHandler", 0x30,
                               "FinishLineModule._finishLineHandler"))
              : nullptr;
    void* flParcel =
        PtrOk(flHandler)
            ? ReadPtr(flHandler,
                      AdvOff(flHandler, "_finishLineData", 0x10,
                             "FinishLineHandler._finishLineData"))
            : nullptr;
    if (!PtrOk(flParcel)) {
        LabWrite("placement", "adventure: finishLine <absent>");
    } else {
        std::vector<int> lines;
        void* list = ReadPtr(
            flParcel,
            AdvOff(flParcel, "<FinishLines>k__BackingField", 0x10,
                   "FinishLineDataParcel.FinishLines"));
        bool ok = PtrOk(list) && ReadIntListColl(list, lines, 256);
        LabWrite("placement",
                 "adventure: finishLine parcel=%p "
                 "finishLines=[%s]",
                 flParcel,
                 ok ? AdvJoinInts(lines, 128).c_str()
                    : "<unreadable>");
    }
}

// Item 8: DailyPointsDataParcel.ScoreScalar via
// DailyPointsModule._config @0x38 (the field's managed name
// is the compiler-generated <_config>k__BackingField).
static void AdvLogDailyPoints(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kDailyModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: dailyPoints <absent: module not in "
                 "session>");
        return;
    }
    void* p = ReadPtr(mod, AdvOff(mod, "<_config>k__BackingField",
                                  0x38, "DailyPointsModule._config"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: dailyPoints module=%p "
                 "parcel=<absent>",
                 mod);
        return;
    }
    float scalar = AdvReadFloat(
        p, AdvOff(p, "<ScoreScalar>k__BackingField", 0x10,
                  "DailyPointsDataParcel.ScoreScalar"));
    LabWrite("placement",
             "adventure: dailyPoints module=%p parcel=%p "
             "scoreScalar=%s",
             mod, p, AdvFloatStr(scalar).c_str());
}

// Item 9: MetagameDataParcel via MetagameGameModule._data
// @0x28 — presence + key fields only.
static void AdvLogMetagame(void* progressMgr) {
    void* mod = LabFindModule(progressMgr, g_adv.kMetaModule);
    if (!mod) {
        LabWrite("placement",
                 "adventure: metagame <absent: module not in "
                 "session>");
        return;
    }
    void* p = ReadPtr(mod, AdvOff(mod, "_data", 0x28,
                                  "MetagameGameModule._data"));
    if (!PtrOk(p)) {
        LabWrite("placement",
                 "adventure: metagame module=%p parcel=<absent>",
                 mod);
        return;
    }
    std::vector<int> users;
    void* players = ReadPtr(
        p, AdvOff(p, "<Players>k__BackingField", 0x10,
                  "MetagameDataParcel.Players"));
    int psz = 0;
    void* items = ListItems(players, &psz);
    if (items) {
        for (int i = 0; i < psz && i < 16; ++i) {
            void* pl = ArrayElemPtr(items, (uint32_t)i);
            if (!PtrOk(pl)) continue;
            users.push_back(ReadInt(
                pl, AdvOff(pl, "<UserId>k__BackingField", 0x10,
                           "ScrabblePlayerMetagameState.UserId")));
        }
    }
    int random = ReadBool(p, AdvOff(p, "<IsRandomGame>k__BackingField",
                                    0x18,
                                    "MetagameDataParcel.IsRandomGame"))
                     ? 1
                     : 0;
    LabWrite("placement",
             "adventure: metagame module=%p parcel=%p "
             "players=%d isRandomGame=%d users=[%s]",
             mod, p, items ? psz : -1, random,
             AdvJoinInts(users, 16).c_str());
}

// Item 10: GameRulesDataParcel.TurnCount — the quarantine
// timing reference. The parcel rides whichever composed
// module carries it (TurnLimitGameModule._gameRulesData
// @0x30, DailyPointsModule._gameRules @0x28, or the boost
// module's BaseBoostModule._gameRulesData @0x28). TurnCount
// is a get-only property in the dump with no visible
// backing field, so the offset is resolved by name and the
// value logs <unreadable> when no field resolves — never a
// guessed offset.
static void AdvLogGameRules(void* progressMgr) {
    void* rules = nullptr;
    void* tlMod = LabFindModule(progressMgr, g_adv.kTurnLimitModule);
    if (tlMod)
        rules = ReadPtr(tlMod,
                        AdvOff(tlMod, "_gameRulesData", 0x30,
                               "TurnLimitGameModule._gameRulesData"));
    if (!PtrOk(rules)) {
        void* dMod = LabFindModule(progressMgr, g_adv.kDailyModule);
        if (dMod)
            rules = ReadPtr(dMod,
                            AdvOff(dMod, "<_gameRules>k__BackingField",
                                   0x28, "DailyPointsModule._gameRules"));
    }
    if (!PtrOk(rules)) {
        void* bMod = LabFindModule(progressMgr, g_adv.kBoostModule);
        if (bMod)
            rules = ReadPtr(bMod,
                            AdvOff(bMod, "_gameRulesData", 0x28,
                                   "BaseBoostModule._gameRulesData"));
    }
    if (!PtrOk(rules)) {
        LabWrite("placement", "adventure: gameRules <absent>");
        return;
    }
    static const char* kTcNames[] = {"<TurnCount>k__BackingField",
                                     "_turnCount"};
    void* rc = Api().object_get_class(rules);
    int oTc = rc ? LabOffAny(rc, kTcNames, 2, -1,
                             "GameRulesDataParcel.TurnCount")
                 : -1;
    std::string tc = oTc >= 0
                         ? std::to_string(ReadInt(rules, oTc))
                         : "<unreadable>";
    LabWrite("placement",
             "adventure: gameRules parcel=%p turnCount=%s",
             rules, tc.c_str());
}

// Item 11: hearts. AdventuresService (registry hunt) ->
// HeartsController @0x30 -> AdventuresHeartsController
// ._model @0x40 -> AdventuresHeartsModel fields. Any failed
// hop names itself in the returned failure string; the
// caller logs that line once per Adventure session.
static std::string AdvHeartsRead(std::string& fail) {
    fail.clear();
    auto& A = g_adv;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (A.kAdvSvc && api.ClassIsOrDerives(oc, A.kAdvSvc))
            return true;
        if (A.kAdvISvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(A.kAdvISvc, oc))
            return true;
        return false;
    };
    void* args[2] = {A.kAdvSvc, A.kAdvISvc};
    const char* names[2] = {"AdventuresService",
                            "IAdventuresService"};
    void* svc = HuntService(A.svcSlot, classify, args, 2, names,
                            "AdventuresService");
    if (!PtrOk(svc)) {
        fail = "service not resolved";
        return "";
    }
    int oHC = AdvOff(svc, "<HeartsController>k__BackingField",
                     0x30, "AdventuresService.HeartsController");
    void* hc = oHC >= 0 ? ReadPtr(svc, oHC) : nullptr;
    if (!PtrOk(hc)) {
        fail = "HeartsController hop failed";
        return "";
    }
    int oModel = AdvOff(hc, "_model", 0x40,
                        "AdventuresHeartsController._model");
    void* model = oModel >= 0 ? ReadPtr(hc, oModel) : nullptr;
    if (!PtrOk(model)) {
        fail = "hearts _model hop failed";
        return "";
    }
    int cur = ReadInt(
        model, AdvOff(model, "<CurrentAmount>k__BackingField",
                      0x18, "AdventuresHeartsModel.CurrentAmount"));
    int max = ReadInt(
        model, AdvOff(model, "<MaxAmount>k__BackingField", 0x1C,
                      "AdventuresHeartsModel.MaxAmount"));
    int64_t next = AdvReadI64(
        model,
        AdvOff(model, "<NextGeneratedDateTime>k__BackingField",
               0x20, "AdventuresHeartsModel.NextGeneratedDateTime"));
    int64_t refr = AdvReadI64(
        model, AdvOff(model, "<RefreshInterval>k__BackingField",
                      0x28, "AdventuresHeartsModel.RefreshInterval"));
    char buf[192];
    std::snprintf(buf, sizeof(buf),
                  "current=%d max=%d nextGenTicks=%lld "
                  "refreshTicks=%lld",
                  cur, max, (long long)next, (long long)refr);
    return buf;
}

static void AdvLogHeartsLine() {
    std::string fail;
    std::string line = AdvHeartsRead(fail);
    if (!fail.empty()) {
        if (!g_adv.heartsFailLogged) {
            g_adv.heartsFailLogged = true;
            LabWrite("placement",
                     "adventure: hearts <unreadable: %s>",
                     fail.c_str());
        }
        return;
    }
    LabWrite("placement", "adventure: hearts %s", line.c_str());
}

static void AdvLogBlock(void* progressMgr, void* parcel,
                        void* advModule, const char* reason,
                        int aCount) {
    LabWrite("placement",
             "adventure: block reason=%s actions=%d", reason,
             aCount);
    AdvLogSession(advModule);
    AdvLogGolden(progressMgr);
    AdvLogOverrides(parcel);
    AdvLogGenerators(progressMgr);
    AdvLogRandomSquares(progressMgr);
    AdvLogWinning(progressMgr);
    AdvLogGoals(progressMgr);
    AdvLogDailyPoints(progressMgr);
    AdvLogMetagame(progressMgr);
    AdvLogGameRules(progressMgr);
    AdvLogHeartsLine();
}

// Cadence driver: called at the end of every PlacementTick
// with the session's progress manager and classic parcel.
static void AdvMaybeLog(void* progressMgr, void* parcel) {
    auto& A = g_adv;
    int gen = LabArmGeneration();
    if (A.gen != gen) {
        A.gen = gen;
        A.sessionModule = nullptr;
        A.lastActions = -1;
        A.heartsFailLogged = false;
    }
    AdvResolveClasses();
    if (!PtrOk(progressMgr) || !A.kAdvModule) return;
    void* mod = LabFindModule(progressMgr, A.kAdvModule);
    if (!mod) {
        if (A.sessionModule) {
            A.sessionModule = nullptr;
            A.lastActions = -1;
            A.heartsFailLogged = false;
        }
        return;
    }
    int aCount = -1;
    if (g_place.oParcelActions >= 0) {
        void* actions = ReadPtr(parcel, g_place.oParcelActions);
        if (PtrOk(actions)) {
            int sz = 0;
            if (ListItems(actions, &sz)) aCount = sz;
        }
    }
    bool first = (A.sessionModule != mod);
    if (!first && (aCount < 0 || aCount == A.lastActions))
        return;
    A.sessionModule = mod;
    A.lastActions = aCount;
    AdvLogBlock(progressMgr, parcel, mod,
                first ? "first-detected" : "actions-changed",
                aCount);
}

static void PlacementTick(void* svc, void* parcel, void* layout,
                          void* progressMgr) {
    Core& R = CoreRef();
    auto& P = g_place;
    int gen = LabArmGeneration();
    if (P.gen != gen) {
        P.gen = gen;
        P.lastSig.clear();
        P.sigLayout = nullptr;
        P.lastSubmit = -1;
        P.lastFooter = nullptr;
        P.rectNoteLayout = nullptr;
        P.v2Parcel = nullptr;
        P.v2ActionCount = -1;
        P.specialsFailParcel = nullptr;
    }
    if (!P.resolved) {
        P.resolved = true;
        P.oLayoutExtra = LabOff(R.kBoardLayout,
                                "<Extra>k__BackingField", 0x30,
                                "BoardLayout.Extra");
        P.oSvcFooter = LabOff(R.kGameService,
                              "<FooterModel>k__BackingField", 0x68,
                              "ScrabbleGameService.FooterModel");
    }
    if (!P.v2resolved) {
        P.v2resolved = true;
        P.oParcelBoardState = LabOff(
            R.kParcel, "<BoardState>k__BackingField", 0x50,
            "ClassicScrabbleDataParcel.BoardState");
        P.oParcelActions = LabOff(R.kParcel,
                                  "<Actions>k__BackingField", 0x60,
                                  "ClassicScrabbleDataParcel.Actions");
        P.oParcelPlayers = LabOff(R.kParcel,
                                  "<Players>k__BackingField", 0x68,
                                  "ClassicScrabbleDataParcel.Players");
        static const char* kWNames[] = {"<Width>k__BackingField",
                                        "_width"};
        static const char* kHNames[] = {"<Height>k__BackingField",
                                        "_height"};
        static const char* kSqNames[] = {"<Squares>k__BackingField",
                                         "_squares"};
        P.oLayoutW = LabOffAny(R.kBoardLayout, kWNames, 2, 0x10,
                               "BoardLayout.Width");
        P.oLayoutH = LabOffAny(R.kBoardLayout, kHNames, 2, 0x12,
                               "BoardLayout.Height");
        P.oLayoutSquares = LabOffAny(R.kBoardLayout, kSqNames, 2,
                                     0x18, "BoardLayout.Squares");
    }

    void* extra = (P.oLayoutExtra >= 0) ? ReadPtr(layout, P.oLayoutExtra)
                                        : nullptr;
    std::string floatingStr = "<unreadable>";
    std::string changingStr = "<unreadable>";
    std::string dynSig;
    if (PtrOk(extra) && Api().object_get_class) {
        void* ec = Api().object_get_class(extra);
        int oFloat = Api().FieldOffsetQuiet(
            ec, "<FloatingMultipliers>k__BackingField");
        if (oFloat < 0) oFloat = 0x18;
        int oChange = Api().FieldOffsetQuiet(
            ec, "<ChangingMultipliers>k__BackingField");
        if (oChange < 0) oChange = 0x20;
        void* floating = ReadPtr(extra, oFloat);
        if (PtrOk(floating) && IsArrayObj(floating)) {
            uint32_t n = ArrayLen(floating);
            if (n <= 4096) {
                floatingStr.clear();
                const char* base = (const char*)floating + 0x20;
                for (uint32_t i = 0; i < n; ++i) {
                    int v = *(const int*)(base + (size_t)i * 4);
                    if (v == 0) continue;
                    if (!floatingStr.empty()) floatingStr += " ";
                    floatingStr += std::to_string(i);
                    floatingStr += ":";
                    floatingStr += std::to_string(v);
                }
                if (floatingStr.empty()) floatingStr = "<none>";
                dynSig += "F" + floatingStr;
            }
        }
        void* changing = ReadPtr(extra, oChange);
        std::vector<std::pair<int, int>> pairs;
        if (PtrOk(changing) && ReadIntDict(changing, pairs)) {
            std::sort(pairs.begin(), pairs.end());
            changingStr.clear();
            for (auto& kv : pairs) {
                if (!changingStr.empty()) changingStr += " ";
                changingStr += std::to_string(kv.first);
                changingStr += ":";
                changingStr += std::to_string(kv.second);
            }
            if (changingStr.empty()) changingStr = "<none>";
            dynSig += "C" + changingStr;
        }
    }
    if (P.sigLayout != layout || dynSig != P.lastSig) {
        P.sigLayout = layout;
        P.lastSig = dynSig;
        LabWrite("placement",
                 "placement: layout=%p parcel=%p floating={%s} "
                 "changing={%s} (BoardSquareMultiplier: 1=DL 2=TL "
                 "3=DW 4=TW 5=Remove)",
                 layout, parcel, floatingStr.c_str(),
                 changingStr.c_str());
        char sigBuf[64];
        std::snprintf(sigBuf, sizeof(sigBuf), "%p|", layout);
        LabShotRequest("placement", layout,
                       std::string(sigBuf) + dynSig);
    }

    void* footer = nullptr;
    int submit = -1;
    if (PtrOk(svc) && P.oSvcFooter >= 0) {
        footer = ReadPtr(svc, P.oSvcFooter);
        if (PtrOk(footer) && Api().object_get_class) {
            void* fc = Api().object_get_class(footer);
            if (fc != P.footerClass) {
                P.footerClass = fc;
                P.oFooterSubmit = Api().FieldOffsetQuiet(
                    fc, "<SubmitAvailable>k__BackingField");
                if (P.oFooterSubmit < 0) P.oFooterSubmit = 0x19;
            }
            if (P.oFooterSubmit >= 0)
                submit = ReadBool(footer, P.oFooterSubmit) ? 1 : 0;
        }
    }
    if (footer != P.lastFooter || submit != P.lastSubmit) {
        P.lastFooter = footer;
        P.lastSubmit = submit;
        LabWrite("placement",
                 "placement: submitAvailable=%d footerModel=%p",
                 submit, footer);
    }
    if (P.rectNoteLayout != layout) {
        P.rectNoteLayout = layout;
        LabWrite("placement",
                 "placement: submit-rect not logged - "
                 "ScrabbleFooterVM._submitButton is "
                 "Observable<Action> (dump 0xA0), not a "
                 "RectTransform, and the live Submit RectTransform "
                 "is not reachable via existing reader patterns; "
                 "submit availability is tracked via "
                 "ScrabbleFooterModel.SubmitAvailable instead");
    }

    // v2: per-completed-turn logging. The parcel's Actions list
    // only grows within a game; each NEW PlayTilesAction is one
    // completed turn. For each, log the played words with the
    // game's own awarded Score per word, then the full board and
    // the layout's base squares — together with the Floating /
    // Changing lines above, this settles how a changing premium
    // on a base-premium square is actually scored.
    {
        void* actions = (P.oParcelActions >= 0)
                            ? ReadPtr(parcel, P.oParcelActions)
                            : nullptr;
        int aCount = -1;
        void* aItems = nullptr;
        if (PtrOk(actions)) aItems = ListItems(actions, &aCount);
        // specials (4.7.43): one Template census line rides
        // every squares dump below (session start + each
        // completed turn). specSuffix is empty when the
        // unreadable line was already emitted this session.
        int sqWant = -1;
        {
            int W = ReadShort(layout, P.oLayoutW);
            int H = ReadShort(layout, P.oLayoutH);
            if (W > 0 && H > 0) sqWant = W * H;
        }
        std::string specLine =
            PlaceSpecialsStr(svc, parcel, sqWant);
        std::string specSuffix =
            specLine.empty() ? std::string() : "\n" + specLine;
        if (parcel != P.v2Parcel) {
            P.v2Parcel = parcel;
            P.v2ActionCount = aCount;
            int pCount = -1;
            void* players = (P.oParcelPlayers >= 0)
                                ? ReadPtr(parcel, P.oParcelPlayers)
                                : nullptr;
            if (PtrOk(players)) {
                int psz = 0;
                if (ListItems(players, &psz)) pCount = psz;
            }
            LabWrite("placement",
                     "placement: v2 session parcel=%p actions=%d "
                     "players=%d layout=%p\n%s\nplacement: squares "
                     "base(tm/wm) {%s}%s",
                     parcel, aCount, pCount, layout,
                     PlaceBoardStr(parcel, layout).c_str(),
                     PlaceSquaresStr(layout).c_str(),
                     specSuffix.c_str());
        } else if (aItems && P.v2ActionCount >= 0 &&
                   aCount > P.v2ActionCount) {
            static const char* kUserNames[] = {
                "<UserId>k__BackingField", "_userId"};
            static const char* kTilesNames[] = {
                "<Tiles>k__BackingField", "_tiles"};
            static const char* kWordsNames[] = {
                "<WordsPlayed>k__BackingField", "_wordsPlayed"};
            static const char* kWordNames[] = {
                "<Word>k__BackingField", "_word"};
            static const char* kScoreNames[] = {
                "<Score>k__BackingField", "_score"};
            static const char* kFlagsNames[] = {
                "<SquareFlags>k__BackingField", "_squareFlags"};
            for (int i = P.v2ActionCount; i < aCount; ++i) {
                void* a = ArrayElemPtr(aItems, (uint32_t)i);
                if (!PtrOk(a)) continue;
                std::string cn = Api().ObjClassFullName(a);
                if (cn.find("PlayTilesAction") == std::string::npos) {
                    LabWrite("placement",
                             "placement: v2 action[%d] class=%s "
                             "(not a tile play - skipped)",
                             i, cn.c_str());
                    continue;
                }
                void* ac = Api().object_get_class(a);
                int oUser = LabOffAny(ac, kUserNames, 2, 0x10,
                                      "ActionBase.UserId");
                void* userPtr = ReadPtr(a, oUser);
                std::string user;
                if (PtrOk(userPtr) &&
                    Api().ObjClassFullName(userPtr) == "System.String")
                    user = "'" + Api().ReadString(userPtr) + "'";
                else
                    user = "int=" + std::to_string(ReadInt(a, oUser));
                int oATiles = LabOffAny(ac, kTilesNames, 2, 0x58,
                                        "PlayTilesAction.Tiles");
                int aTiles = -1;
                {
                    int tsz = 0;
                    if (ListItems(ReadPtr(a, oATiles), &tsz))
                        aTiles = tsz;
                }
                int oWords = LabOffAny(ac, kWordsNames, 2, 0x60,
                                       "PlayTilesAction.WordsPlayed");
                void* words = ReadPtr(a, oWords);
                int wCount = 0;
                void* wItems = ListItems(words, &wCount);
                std::string line;
                char head[256];
                std::snprintf(head, sizeof(head),
                              "placement: v2 turn action[%d] "
                              "user=%s actionTiles=%d words=%d",
                              i, user.c_str(), aTiles,
                              wItems ? wCount : -1);
                line = head;
                if (wItems) {
                    for (int wi = 0; wi < wCount && wi < 32; ++wi) {
                        void* w = ArrayElemPtr(wItems, (uint32_t)wi);
                        if (!PtrOk(w)) continue;
                        void* wc = Api().object_get_class(w);
                        int oWord = LabOffAny(wc, kWordNames, 2,
                                              0x10, "PlayedWord.Word");
                        int oScore = LabOffAny(wc, kScoreNames, 2,
                                               0x28,
                                               "PlayedWord.Score");
                        int oWTiles = LabOffAny(wc, kTilesNames, 2,
                                                0x18,
                                                "PlayedWord.Tiles");
                        int oFlags = LabOffAny(wc, kFlagsNames, 2,
                                               0x20,
                                               "PlayedWord.SquareFlags");
                        void* ws = ReadPtr(w, oWord);
                        std::string word =
                            ws ? Api().ReadString(ws) : "";
                        int score = ReadInt(w, oScore);
                        int tCount = -1;
                        {
                            int tsz = 0;
                            if (ListItems(ReadPtr(w, oWTiles), &tsz))
                                tCount = tsz;
                        }
                        std::string flags;
                        void* fl = ReadPtr(w, oFlags);
                        if (PtrOk(fl) && IsArrayObj(fl)) {
                            uint32_t fn = ArrayLen(fl);
                            if (fn > 32) fn = 32;
                            flags = "[";
                            for (uint32_t fi = 0; fi < fn; ++fi) {
                                if (fi) flags += ",";
                                flags += std::to_string(
                                    *(const int*)((const char*)fl +
                                                  0x20 + fi * 4));
                            }
                            flags += "]";
                        } else {
                            flags = "scalar=" +
                                    std::to_string(ReadInt(w, oFlags));
                        }
                        line += "\nplacement: v2 playedWord word='";
                        line += word.empty() ? std::string("?")
                                             : word;
                        line += "' awardedScore=" +
                                std::to_string(score);
                        line += " tiles=" + std::to_string(tCount);
                        line += " squareFlags=" + flags;
                    }
                }
                LabWrite("placement", "%s\n%s\nplacement: squares "
                                      "base(tm/wm) {%s}%s",
                         line.c_str(),
                         PlaceBoardStr(parcel, layout).c_str(),
                         PlaceSquaresStr(layout).c_str(),
                         specSuffix.c_str());
            }
            P.v2ActionCount = aCount;
        } else if (aItems && aCount >= 0 &&
                   aCount < P.v2ActionCount) {
            // The list shrank under the same parcel (a new game
            // reusing it) — resync without logging.
            P.v2ActionCount = aCount;
        }
    }

    // Adventure data block (4.7.42): no-op unless this
    // session's module list contains the Adventures module.
    AdvMaybeLog(progressMgr, parcel);
}

static void PlacementTickEntry() {
    Core& R = CoreRef();
    void* svc = GameService();
    if (!PtrOk(svc)) return;
    void* bm = ReadPtr(svc, R.oSvcBoardModel);
    if (!PtrOk(bm) ||
        (R.kBoardModel && !IsObjOf(bm, R.kBoardModel)))
        return;
    void* parcel = ReadPtr(bm, R.oBmScrabbleData);
    if (!PtrOk(parcel) ||
        (R.kParcel && !IsObjOf(parcel, R.kParcel)))
        return;
    void* layout = ReadPtr(parcel, R.oParcelLayout);
    if (!PtrOk(layout) ||
        (R.kBoardLayout && !IsObjOf(layout, R.kBoardLayout)))
        return;
    void* progress = (R.oBmProgress >= 0)
                         ? ReadPtr(bm, R.oBmProgress)
                         : nullptr;
    PlacementTick(svc, parcel, layout, progress);
}

// ---- Word Drop experiment (see RESEARCH-WORDDROP.md) ----
// "Word Drop" is the WordFind engine (GameType WORD_FIND = 8) with
// Word Drop branding. Read-only field reads only; no il2cpp
// invocations. Its data lines write to experiment-worddrop.log via
// WdLog; service-resolution and offset diagnostics stay on the
// framework log.

struct WdState {
    bool classesDone = false;
    void* kGameSvc = nullptr, *kNetSvc = nullptr, *kINetSvc = nullptr;
    void* kModule = nullptr, *kDataParcel = nullptr, *kPlayerParcel = nullptr;
    void* kTileColl = nullptr, *kScanner = nullptr, *kTopWord = nullptr;
    void* kSelectedModel = nullptr, *kTileModel = nullptr;
    int oSvcSelected = -1, oSvcBonus = -1, oSvcSm = -1;
    int oNetMini = -1, oNetConfig = -1, oNetModule = -1, oNetInProgress = -1;
    int oMiniEnded = -1;
    int oModHeader = -1, oModData = -1, oModSitNGo = -1, oModScanner = -1;
    int oParcelPlayers = -1, oParcelLayout = -1, oParcelBonuses = -1;
    int oBonusWordLen = -1, oBonusUnique = -1;
    int oPsTiles = -1, oPsScore = -1, oPsWords = -1, oPsLastWord = -1;
    int oCollTiles = -1, oCollPremium = -1, oCollVowels = -1,
        oCollCons = -1, oCollWordPrem = -1;
    int oScanHas = -1, oScanMinLen = -1, oScanMaxLen = -1,
        oScanTopCount = -1, oScanLower = -1;
    int oTopWord = -1, oTopIndices = -1, oTopBetter = -1, oTopScore = -1;
    int oSelModels = -1, oSelPositions = -1;
    int oTmColumn = -1, oTmRow = -1, oTmPos = -1, oTmIndex = -1;
    int oTmPremium = -1;
    int oTileBlank = -1;
    int oPtType = -1, oPtScore = -1;
    SvcSlot gameSlot, netSlot;
    bool lifeInit = false;
    void* lastModule = nullptr, *lastConfig = nullptr, *lastSelModel = nullptr,
        *lastBonusModel = nullptr, *lastSm = nullptr;
    int lastSmState = -9999;
    bool lastEnded = false, lastInProgress = false;
    void* smStateClass = nullptr;
    int oSmState = -1;
    void* hdrModule = nullptr, *hdrBadModule = nullptr;
    void* layoutModule = nullptr;
    void* bonusModule = nullptr;
    void* sigModule = nullptr;
    std::string boardSig;
    std::string scanSig;
    std::string psSig;
    std::string selSig;
    void* obsModelsClass = nullptr;
    int oObsModels = -1;
    CollLayout wordsSetLayout;
};
static WdState g_wd;

static void WdResolveClasses() {
    if (g_wd.classesDone) return;
    auto& api = Api();
    auto& P = g_wd;
    Core& R = CoreRef();
    P.kGameSvc = api.FindClassInAnyImage("Scrabble.Client.WordFind.Services",
                                         "WordFindGameService");
    P.kNetSvc = api.FindClassInAnyImage("Scrabble.Client.WordFind.Services",
                                        "WordFindNetworkingService");
    P.kINetSvc = api.FindClassInAnyImage("Scrabble.Client.WordFind.Services",
                                         "IWordFindNetworkingService");
    P.kModule = api.FindClassInAnyImage(
        "Scrabble.Common.Game.WordFind.Modules", "WordFindGameModule");
    P.kDataParcel = api.FindClassInAnyImage(
        "Scrabble.Common.Game.WordFind.DataParcels", "WordFindDataParcel");
    P.kPlayerParcel = api.FindClassInAnyImage(
        "Scrabble.Common.Game.WordFind.DataParcels",
        "WordFindPlayerStateDataParcel");
    P.kTileColl = api.FindClassInAnyImage("Scrabble.Common.Game.WordFind",
                                          "WordFindTileCollection");
    P.kScanner = api.FindClassInAnyImage("Scrabble.Common.Game.WordFind",
                                         "WordFindBoardScanner");
    P.kTopWord = P.kScanner ? api.FindNestedClass(P.kScanner, "TopWord")
                            : nullptr;
    P.kSelectedModel = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                               "WordFindSelectedModel");
    P.kTileModel = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                           "WordFindTileModel");
    void* kMiniNet = api.FindClassInAnyImage(
        "Scrabble.Client.Minigames.Services", "MinigameNetworkingService");
    void* kBonusCfg = api.FindClassInAnyImage(
        "Scrabble.Common.Game.WordPuzzles.Configuration",
        "BonusPointsConfiguration");
    void* kPremiumTile = api.FindClassInAnyImage(
        "Scrabble.Common.Models.WordPuzzles", "PremiumTile");
    void* kSitNGo = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Core.DataParcels", "SitNGoDataParcel");

    P.oSvcSelected = LabOff(P.kGameSvc, "<SelectedModel>k__BackingField",
                           0x60, "WordFindGameService.SelectedModel");
    P.oSvcBonus = LabOff(P.kGameSvc, "<BonusPointsModel>k__BackingField",
                        0xA8, "WordFindGameService.BonusPointsModel");
    P.oSvcSm = LabOff(P.kGameSvc, "_sm", 0xC8, "WordFindGameService._sm");
    P.oNetMini = LabOff(P.kNetSvc, "_minigameNetworking", 0x48,
                       "WordFindNetworkingService._minigameNetworking");
    P.oNetConfig = LabOff(P.kNetSvc, "_configuration", 0x50,
                         "WordFindNetworkingService._configuration");
    P.oNetModule = LabOff(P.kNetSvc, "_gameModule", 0x60,
                         "WordFindNetworkingService._gameModule");
    P.oNetInProgress = LabOff(P.kNetSvc, "<GameInProgress>k__BackingField",
                             0x40, "WordFindNetworkingService.GameInProgress");
    P.oMiniEnded = LabOff(kMiniNet, "_isEnded", 0x90,
                         "MinigameNetworkingService._isEnded");
    P.oModHeader = LabOff(P.kModule, "_gameHeader", 0x30,
                         "WordFindGameModule._gameHeader");
    P.oModData = LabOff(P.kModule, "_gameData", 0x38,
                       "WordFindGameModule._gameData");
    P.oModSitNGo = LabOff(P.kModule, "_sitNGoData", 0x40,
                         "WordFindGameModule._sitNGoData");
    P.oModScanner = LabOff(P.kModule, "<BoardScanner>k__BackingField", 0x78,
                          "WordFindGameModule.BoardScanner");
    P.oParcelPlayers = LabOff(P.kDataParcel, "<Players>k__BackingField", 0x50,
                             "WordFindDataParcel.Players");
    P.oParcelLayout = LabOff(P.kDataParcel, "<BoardLayout>k__BackingField",
                            0x60, "WordFindDataParcel.BoardLayout");
    P.oParcelBonuses = LabOff(P.kDataParcel, "<BonusesSettings>k__BackingField",
                             0x70, "WordFindDataParcel.BonusesSettings");
    P.oBonusWordLen = LabOff(kBonusCfg, "<WordLength>k__BackingField", 0x10,
                            "BonusPointsConfiguration.WordLength");
    P.oBonusUnique = LabOff(kBonusCfg, "<UniqueWord>k__BackingField", 0x18,
                           "BonusPointsConfiguration.UniqueWord");
    P.oPsTiles = LabOff(P.kPlayerParcel, "<TileCollection>k__BackingField",
                       0x20, "WordFindPlayerState.TileCollection");
    P.oPsScore = LabOff(P.kPlayerParcel, "<TotalScore>k__BackingField", 0x28,
                       "WordFindPlayerState.TotalScore");
    P.oPsWords = LabOff(P.kPlayerParcel, "<SubmittedWords>k__BackingField",
                       0x30, "WordFindPlayerState.SubmittedWords");
    P.oPsLastWord = LabOff(P.kPlayerParcel, "<LastSubmittedWord>k__BackingField",
                          0x40, "WordFindPlayerState.LastSubmittedWord");
    P.oCollTiles = LabOff(P.kTileColl, "<Tiles>k__BackingField", 0x10,
                         "WordFindTileCollection.Tiles");
    P.oCollPremium = LabOff(P.kTileColl, "<PremiumTilesCount>k__BackingField",
                           0x18, "WordFindTileCollection.PremiumTilesCount");
    P.oCollVowels = LabOff(P.kTileColl, "<VowelTilesCount>k__BackingField",
                          0x1C, "WordFindTileCollection.VowelTilesCount");
    P.oCollCons = LabOff(P.kTileColl, "<ConsonantTilesCount>k__BackingField",
                        0x20, "WordFindTileCollection.ConsonantTilesCount");
    P.oCollWordPrem = LabOff(P.kTileColl,
                            "<WordPremiumTilesCount>k__BackingField", 0x24,
                            "WordFindTileCollection.WordPremiumTilesCount");
    P.oScanHas = LabOff(P.kScanner, "<HasSolutions>k__BackingField", 0x34,
                       "WordFindBoardScanner.HasSolutions");
    P.oScanMinLen = LabOff(P.kScanner, "<MinWordLength>k__BackingField", 0x2C,
                          "WordFindBoardScanner.MinWordLength");
    P.oScanMaxLen = LabOff(P.kScanner, "<MaxWordLength>k__BackingField", 0x30,
                          "WordFindBoardScanner.MaxWordLength");
    P.oScanTopCount = LabOff(P.kScanner, "_topWordsCount", 0x38,
                            "WordFindBoardScanner._topWordsCount");
    P.oScanLower = LabOff(P.kScanner, "_lowerBestWordsScore", 0x40,
                         "WordFindBoardScanner._lowerBestWordsScore");
    P.oTopWord = LabOff(P.kTopWord, "word", 0x10, "TopWord.word");
    P.oTopIndices = LabOff(P.kTopWord, "indices", 0x18, "TopWord.indices");
    P.oTopBetter = LabOff(P.kTopWord, "betterWord", 0x20, "TopWord.betterWord");
    P.oTopScore = LabOff(P.kTopWord, "score", 0x28, "TopWord.score");
    P.oSelModels = LabOff(P.kSelectedModel, "<SelectedModels>k__BackingField",
                         0x18, "WordFindSelectedModel.SelectedModels");
    P.oSelPositions = LabOff(P.kSelectedModel,
                            "<SelectedPositions>k__BackingField", 0x28,
                            "WordFindSelectedModel.SelectedPositions");
    P.oTmColumn = LabOff(P.kTileModel, "<Column>k__BackingField", 0x34,
                        "WordFindTileModel.Column");
    P.oTmRow = LabOff(P.kTileModel, "<Row>k__BackingField", 0x38,
                     "WordFindTileModel.Row");
    P.oTmPos = LabOff(P.kTileModel, "<TilePosition>k__BackingField", 0x40,
                     "WordFindTileModel.TilePosition");
    P.oTmIndex = LabOff(P.kTileModel, "<Index>k__BackingField", 0x48,
                       "WordFindTileModel.Index");
    P.oTmPremium = LabOff(P.kTileModel, "_tile", 0x20,
                          "WordFindTileModel._tile (PremiumTile)");
    P.oTileBlank = LabOff(R.kTile, "<IsBlank>k__BackingField", 0x11,
                         "Tile.IsBlank");
    P.oPtType = LabOff(kPremiumTile, "<Type>k__BackingField", 0x38,
                      "PremiumTile.Type");
    P.oPtScore = LabOff(kPremiumTile, "<Score>k__BackingField", 0x40,
                       "PremiumTile.Score");
    P.classesDone = true;
    LABLOGI("worddrop: classes gameSvc=%p netSvc=%p iNetSvc=%p module=%p "
           "dataParcel=%p playerParcel=%p",
           P.kGameSvc, P.kNetSvc, P.kINetSvc, P.kModule, P.kDataParcel,
           P.kPlayerParcel);
    LABLOGI("worddrop: classes tileColl=%p scanner=%p topWord=%p "
           "selectedModel=%p tileModel=%p miniNet=%p bonusCfg=%p "
           "premiumTile=%p sitNGo=%p",
           P.kTileColl, P.kScanner, P.kTopWord, P.kSelectedModel,
           P.kTileModel, kMiniNet, kBonusCfg, kPremiumTile, kSitNGo);
}

static void* WdGameService() {
    WdResolveClasses();
    auto& P = g_wd;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        return oc && P.kGameSvc && api.ClassIsOrDerives(oc, P.kGameSvc);
    };
    void* args[1] = {P.kGameSvc};
    const char* names[1] = {"WordFindGameService"};
    return HuntService(P.gameSlot, classify, args, 1, names,
                       "WordFindGameService");
}

static void* WdNetService() {
    WdResolveClasses();
    auto& P = g_wd;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kNetSvc && api.ClassIsOrDerives(oc, P.kNetSvc)) return true;
        if (P.kINetSvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kINetSvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kNetSvc, P.kINetSvc};
    const char* names[2] = {"WordFindNetworkingService",
                            "IWordFindNetworkingService"};
    return HuntService(P.netSlot, classify, args, 2, names,
                       "WordFindNetworkingService");
}

static void* WdPlayerState(void* module) {
    auto& P = g_wd;
    void* data = ReadPtr(module, P.oModData);
    if (!PtrOk(data)) return nullptr;
    if (P.kDataParcel && !IsObjOf(data, P.kDataParcel)) return nullptr;
    void* players = ReadPtr(data, P.oParcelPlayers);
    int size = 0;
    void* items = ListItems(players, &size);
    if (!items) return nullptr;
    void* firstAny = nullptr;
    for (int i = 0; i < size; ++i) {
        void* e = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(e)) continue;
        if (!firstAny) firstAny = e;
        if (P.kPlayerParcel && Api().object_get_class &&
            Api().ClassIsOrDerives(Api().object_get_class(e), P.kPlayerParcel))
            return e;
    }
    return firstAny;
}

static std::string WdTileLetter(void* tile) {
    if (!PtrOk(tile)) return "";
    void* s = ReadPtr(tile, CoreRef().oTileContent + 8);
    return s ? Api().ReadString(s) : std::string("");
}

static void WdLogBonuses(void* module) {
    auto& P = g_wd;
    void* data = ReadPtr(module, P.oModData);
    void* bonuses = PtrOk(data) ? ReadPtr(data, P.oParcelBonuses)
                                : nullptr;
    std::string table = "<unreadable>";
    int unique = -1;
    if (PtrOk(bonuses)) {
        unique = ReadInt(bonuses, P.oBonusUnique);
        void* dict = ReadPtr(bonuses, P.oBonusWordLen);
        std::vector<std::pair<int, int>> pairs;
        if (PtrOk(dict) && ReadIntDict(dict, pairs)) {
            std::sort(pairs.begin(), pairs.end());
            table.clear();
            for (auto& kv : pairs) {
                if (!table.empty()) table += " ";
                table += std::to_string(kv.first);
                table += ":";
                table += std::to_string(kv.second);
            }
            if (table.empty()) table = "<empty>";
        }
    }
    WdLog("worddrop: bonuses module=%p uniqueWord=%d wordLength={%s}",
          module, unique, table.c_str());
}

static void WdLogLayout(void* module) {
    auto& P = g_wd;
    void* data = ReadPtr(module, P.oModData);
    void* layout = PtrOk(data) ? ReadPtr(data, P.oParcelLayout)
                               : nullptr;
    if (!PtrOk(layout) || !IsArrayObj(layout)) {
        WdLog("worddrop: boardLayout module=%p layout=%p <unreadable>",
              module, layout);
        return;
    }
    uint32_t n = ArrayLen(layout);
    WdLog("worddrop: boardLayout module=%p arrayLen=%u (PremiumTileType "
          "per flat index)", module, n);
    const char* base = (const char*)layout + 0x20;
    uint32_t lim = n < 49 ? n : 49;
    for (uint32_t r = 0; r * 7 < lim; ++r) {
        std::string line;
        for (uint32_t c = 0; c < 7 && r * 7 + c < lim; ++c) {
            uint32_t i = r * 7 + c;
            if (!line.empty()) line += " ";
            line += std::to_string(i);
            line += ":";
            line += std::to_string(*(const int*)(base + (size_t)i * 4));
        }
        WdLog("worddrop: boardLayout flat %u-%u: %s", r * 7,
              r * 7 + 6 < lim ? r * 7 + 6 : lim - 1, line.c_str());
    }
}


// ---- census experiment ----
// In ANY game session, when the (game identity, module set)
// signature changes, log the header identity, the live module
// type-name list from PPGameProgressManager.Modules, and SitNGo /
// tier parcel presence where reachable. Sources: the placement
// BoardModel, the Tumbler and WordFind networking services (via
// their MinigameNetworkingService progress manager), and the Daily
// Puzzle service. The signature starts empty on every arm, so the
// first session seen after arming is always logged.
//
// SETTLE RE-READ: a session's module list can read EMPTY at first
// detection (device-proven for Tumbler at load, 2026-11-30). All
// sources are recomputed from live objects on every tick, so a
// list that populates later changes the signature and logs again;
// additionally, when a logged block contained an empty module
// list, the census schedules up to 3 forced re-reads (+3 s, then
// +5 s steps) for that signature, so the settled module list is
// verified on record even if nothing else changed.

struct CensusState {
    // Per-source last-logged line (4.7.25 dedup): a source is
    // re-logged only when ITS OWN line changes. The minigame
    // lines carry the session's room GUID (via the SitNGo extra),
    // so a stale resident minigame session — same room, same
    // header, same modules — never re-logs just because another
    // source changed; a new room always produces a new line.
    std::map<std::string, std::string> lastBySrc;
    int gen = -1;
    int recheckLeft = 0;
    int64_t recheckDueMs = 0;
};
static CensusState g_census;


// ---- Tumbler gate experiments (taptest / submittest) ----
// Batch 2 of the Stage 1 programme. Both act ONCE per arm, only
// inside a live Tumbler round, and only after the round state
// has been stable ~3 s (lab::DwellGate):
//   * taptest synthesizes ONE tap at the reel-0 head tile centre
//     through the ORIGINAL nativeInjectEvent and logs the
//     selection observables before/after — it gates the
//     input-synthesis route for the rebuild's auto-play.
//   * submittest reads the game's own hinter (BestSolution) and
//     calls WordSubmission.Submit ONCE with those indices — the
//     lab's first and only write invocation, explicitly opened
//     by Brandon on 2026-11-30 ("The submit test should also be
//     in the experiments"). It gates the API route.
// Firing is two-phase: at dwell-ready the BEFORE data is logged
// and a screenshot requested; the act itself happens ~3 s later
// (after the settle gate has had its window) and only if the
// observed state is unchanged — otherwise the fire is aborted
// and the dwell restarts.
// 4.7.28: the taptest's observation and aim moved to the
// product-proven parcel path (see TumParcelSnapshot) after the
// 4.7.27 device run read the tick-state models as all zeros on
// a live round and tapped an extrapolated canvas centre. The
// taptest now refuses to fire unless the parcel snapshot shows
// exactly 6 reels with every head readable, and aims at reel
// 0's proven canvas centre. Live detection (TumSnapshot) and
// the submittest are unchanged.
// 4.7.29: taptest v2 — the 4.7.28 clean hands-off run proved
// the basic obtain() event pair does not register at all, so
// one arm now fires TWO event variants at reel 0 (see
// SynthTapVariant): V1 = basic obtain + setSource(
// SOURCE_TOUCHSCREEN); V2 = the full obtain overload with
// finger PointerProperties/PointerCoords. Each variant gets
// its own AFTER observation (+2 s) with a BoardTiles selection
// probe (TumSelBoardTiles) and a screenshot, so one device
// round arbitrates both hypotheses.

struct TumExpState {
    bool resolved = false;
    void* kGameSvc = nullptr, *kIGameSvc = nullptr;
    int oSvcSlotModel = -1, oSvcSm = -1;
    int oModData = -1, oModSubmission = -1, oModHinter = -1,
        oModLastResult = -1;
    int oMiniEnded = -1;
    // Parcel-path head observation (taptest, 4.7.28): classes
    // and offsets for the product-proven reader chain — player
    // parcel -> Reels collection -> Reels array -> reel Tiles.
    void* kPlayerParcel = nullptr, *kReelColl = nullptr,
        *kReel = nullptr, *kPremiumTile = nullptr;
    int oPsReels = -1, oCollReels = -1, oPtType = -1,
        oPtScore = -1, oTileBlank = -1;
    // Selection probe (taptest v2, 4.7.29): BoardTiles offset
    // on the slot machine model, resolved per class on sight.
    void* slotModelClass = nullptr;
    int oSmBoardTiles = -1;
    SvcSlot gameSlot;
    // per-class offset caches (resolved on first sight)
    void* smClass = nullptr;
    int oSmState = -1;
    void* tmClass = nullptr;
    int oTmLayer = -1, oTmContent = -1, oTmRack = -1, oTmReel = -1;
    void* reelClass = nullptr;
    int oReelTiles = -1;
    CollLayout wordsLayout;
};
static TumExpState g_tumExp;

static void TumExpResolve() {
    if (g_tumExp.resolved) return;
    auto& api = Api();
    auto& P = g_tumExp;
    TumResolveClasses();
    LabResolveShared();
    P.kGameSvc = api.FindClassInAnyImage(
        "Scrabble.Client.Tumbler.Services", "TumblerGameService");
    P.kIGameSvc = api.FindClassInAnyImage(
        "Scrabble.Client.Tumbler.Services", "ITumblerGameService");
    P.oSvcSlotModel = LabOff(P.kGameSvc,
                             "<SlotMachineModel>k__BackingField",
                             0x48, "TumblerGameService.SlotMachineModel");
    P.oSvcSm = LabOff(P.kGameSvc, "_sm", 0xB0,
                      "TumblerGameService._sm");
    static const char* kSubNames[] = {
        "<WordSubmission>k__BackingField", "_wordSubmission"};
    static const char* kHintNames[] = {"<WordHinter>k__BackingField",
                                       "<Hinter>k__BackingField",
                                       "_wordHinter"};
    static const char* kResNames[] = {"<LastResult>k__BackingField",
                                      "_lastResult"};
    P.oModData = LabOff(g_tum.kModule, "_gameData", 0x38,
                        "TumblerGameModule._gameData");
    P.oModSubmission = LabOffAny(g_tum.kModule, kSubNames, 2, 0x68,
                                 "TumblerGameModule.WordSubmission");
    P.oModHinter = LabOffAny(g_tum.kModule, kHintNames, 3, 0x88,
                             "TumblerGameModule.WordHinter");
    P.oModLastResult = LabOffAny(g_tum.kModule, kResNames, 2, 0x90,
                                 "TumblerGameModule.LastResult");
    P.oMiniEnded = LabOff(g_shared.kMiniNet, "_isEnded", 0x90,
                          "MinigameNetworkingService._isEnded");
    // Parcel-path classes/offsets (dump-grounded; the product
    // solver's reader uses the same chain): TumblerPlayerState
    // DataParcel.<Reels> 0x20 is a TumblerReelCollection whose
    // <Reels> 0x10 is a TumblerReel[] array; TumblerReel.<Tiles>
    // 0x10 is List<PremiumTile>; PremiumTile.<Type> 0x38 /
    // <Score> 0x40; Tile.<IsBlank> 0x11 (letter via Tile.Content
    // 0x18, already resolved as CoreRef().oTileContent).
    P.kPlayerParcel = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Tumbler.DataParcels",
        "TumblerPlayerStateDataParcel");
    P.kReelColl = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Tumbler", "TumblerReelCollection");
    P.kReel = api.FindClassInAnyImage("Scrabble.Common.Game.Tumbler",
                                      "TumblerReel");
    P.kPremiumTile = api.FindClassInAnyImage(
        "Scrabble.Common.Models.WordPuzzles", "PremiumTile");
    static const char* kReelsNames[] = {"<Reels>k__BackingField",
                                        "_reels"};
    static const char* kTilesNames[] = {"<Tiles>k__BackingField",
                                        "_tiles"};
    P.oPsReels = LabOffAny(P.kPlayerParcel, kReelsNames, 2, 0x20,
                           "TumblerPlayerState.Reels");
    P.oCollReels = LabOffAny(P.kReelColl, kReelsNames, 2, 0x10,
                             "TumblerReelCollection.Reels");
    P.oReelTiles = LabOffAny(P.kReel, kTilesNames, 2, 0x10,
                             "TumblerReel.Tiles");
    P.oPtType = LabOff(P.kPremiumTile, "<Type>k__BackingField",
                       0x38, "PremiumTile.Type");
    P.oPtScore = LabOff(P.kPremiumTile, "<Score>k__BackingField",
                        0x40, "PremiumTile.Score");
    P.oTileBlank = LabOff(CoreRef().kTile,
                          "<IsBlank>k__BackingField", 0x11,
                          "Tile.IsBlank");
    P.resolved = true;
}

static void* TumGameService() {
    TumExpResolve();
    auto& P = g_tumExp;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kGameSvc && api.ClassIsOrDerives(oc, P.kGameSvc))
            return true;
        if (P.kIGameSvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kIGameSvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kGameSvc, P.kIGameSvc};
    const char* names[2] = {"TumblerGameService",
                            "ITumblerGameService"};
    return HuntService(P.gameSlot, classify, args, 2, names,
                       "TumblerGameService");
}

struct TumLive {
    void* netSvc = nullptr, *module = nullptr, *gameSvc = nullptr;
    bool typeHas = false;
    int gameType = -1;
    bool ended = true;
    int smState = -999;
    bool Live() const {
        return module && typeHas && gameType == 7 && !ended &&
               smState == 0;
    }
};

static TumLive TumSnapshot() {
    TumLive L;
    TumExpResolve();
    LabResolveShared();
    L.netSvc = TumNetService();
    if (PtrOk(L.netSvc) && g_tum.oNetModule >= 0) {
        L.module = ReadPtr(L.netSvc, g_tum.oNetModule);
        if (PtrOk(L.module) && g_tum.kModule &&
            Api().object_get_class &&
            !Api().ClassIsOrDerives(Api().object_get_class(L.module),
                                    g_tum.kModule))
            L.module = nullptr;
        void* mini = (g_tum.oNetMini >= 0)
                         ? ReadPtr(L.netSvc, g_tum.oNetMini)
                         : nullptr;
        // Unreadable mini chain => treat as ended (never fire
        // blind); the state lines log the components.
        L.ended = PtrOk(mini) ? ReadBool(mini, g_tumExp.oMiniEnded)
                              : true;
    }
    if (L.module && g_shared.oHdrType >= 0) {
        void* header = ReadPtr(L.module, g_tum.oModHeader);
        if (LabHeaderOk(header)) {
            L.typeHas = *(const unsigned char*)((const char*)header +
                                                g_shared.oHdrType) != 0;
            L.gameType = ReadInt(header, g_shared.oHdrType + 4);
        }
    }
    L.gameSvc = TumGameService();
    if (PtrOk(L.gameSvc) && g_tumExp.oSvcSm >= 0) {
        void* sm = ReadPtr(L.gameSvc, g_tumExp.oSvcSm);
        if (PtrOk(sm) && Api().object_get_class) {
            void* sc = Api().object_get_class(sm);
            if (sc) {
                if (g_tumExp.smClass != sc) {
                    g_tumExp.smClass = sc;
                    g_tumExp.oSmState = LabOff(
                        sc, "<CurrentState>k__BackingField", 0x18,
                        "TumblerGameStateMachine.CurrentState");
                }
                if (g_tumExp.oSmState >= 0)
                    L.smState = ReadInt(sm, g_tumExp.oSmState);
            }
        }
    }
    return L;
}

static void* TumPlayerParcel(void* module) {
    if (!PtrOk(module)) return nullptr;
    void* data = ReadPtr(module, g_tumExp.oModData);
    if (!PtrOk(data) || !Api().object_get_class) return nullptr;
    void* dc = Api().object_get_class(data);
    static const char* kPlayersNames[] = {"<Players>k__BackingField",
                                          "_players"};
    int oPlayers = LabOffAny(dc, kPlayersNames, 2, 0x50,
                             "TumblerDataParcel.Players");
    void* players = ReadPtr(data, oPlayers);
    int size = 0;
    void* items = ListItems(players, &size);
    if (!items) return nullptr;
    void* firstAny = nullptr;
    for (int i = 0; i < size; ++i) {
        void* e = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(e)) continue;
        if (!firstAny) firstAny = e;
        // Product-proven selection: the element whose class is
        // (or derives from) TumblerPlayerStateDataParcel; the
        // class-name match stays as a fallback, and the first
        // element is the last resort — same order as the
        // product's TprobePlayerState.
        if (g_tumExp.kPlayerParcel && Api().object_get_class &&
            Api().ClassIsOrDerives(Api().object_get_class(e),
                                   g_tumExp.kPlayerParcel))
            return e;
        if (Api().ObjClassFullName(e).find(
                "TumblerPlayerStateDataParcel") != std::string::npos)
            return e;
    }
    return firstAny;
}

static void TumPlayerStats(void* module, int& totalScore,
                           std::vector<std::string>& words) {
    totalScore = -1;
    words.clear();
    void* ps = TumPlayerParcel(module);
    if (!PtrOk(ps) || !Api().object_get_class) return;
    void* pc = Api().object_get_class(ps);
    static const char* kScoreNames[] = {"<TotalScore>k__BackingField",
                                        "_totalScore"};
    static const char* kWordsNames[] = {
        "<SubmittedWords>k__BackingField", "_submittedWords"};
    int oScore = LabOffAny(pc, kScoreNames, 2, 0x28,
                           "TumblerPlayerState.TotalScore");
    int oWords = LabOffAny(pc, kWordsNames, 2, 0x30,
                           "TumblerPlayerState.SubmittedWords");
    totalScore = ReadInt(ps, oScore);
    int total = 0;
    ReadStringsColl(ReadPtr(ps, oWords), words, 512, &total,
                    g_tumExp.wordsLayout);
}

// ---- Parcel-path Tumbler snapshot (taptest observation, 4.7.28) ----
// The 4.7.27 taptest observed the round through the client
// tick-state models (TumblerGameService.SlotMachineModel ->
// BoardTiles / ReelModels) and read ALL ZEROS on a live round —
// that chain is dark in the lab, so the tap fired at an
// extrapolated canvas centre and the verdict was inconclusive.
// The observation now uses the PRODUCT-PROVEN parcel path (the
// shipped solver's reader, device-verified end to end):
//   module -> _gameData (0x38) -> TumblerDataParcel.Players
//   (0x50) -> the TumblerPlayerStateDataParcel element ->
//   <Reels> (0x20, a TumblerReelCollection) -> <Reels> (0x10,
//   a TumblerReel[] array) -> reel <Tiles> (0x10,
//   List<PremiumTile>); head = Tiles[0].
// Head tile fields (dump-grounded): Tile.<IsBlank> 0x11,
// Tile.<Content> 0x18 (LocaleLetter; its letter string pointer
// sits at tile+0x20), PremiumTile.<Type> 0x38, <Score> 0x40.
// TumObserve above still serves the submittest screenshots;
// this snapshot serves the taptest only.

struct TumHeadTile {
    bool present = false;   // strip non-empty, head tile read
    bool readable = false;  // letter determinable (blank counts)
    bool blank = false;
    std::string letter;
    int type = -999;
    int score = -999;
};

struct TumParcelSnap {
    bool chainOk = false;
    std::string fail;  // failing detail when !chainOk
    int reelCount = 0;
    int readableHeads = 0;
    TumHeadTile heads[12];
    int totalScore = -1;
    std::vector<std::string> words;
};

static TumParcelSnap TumParcelSnapshot(void* module) {
    TumParcelSnap S;
    TumExpResolve();
    auto& P = g_tumExp;
    if (!PtrOk(module)) {
        S.fail = "module null";
        return S;
    }
    void* ps = TumPlayerParcel(module);
    if (!PtrOk(ps)) {
        S.fail = "player parcel unresolved";
        return S;
    }
    if (P.oPsReels < 0) {
        S.fail = "parcel Reels offset unresolved";
        return S;
    }
    void* coll = ReadPtr(ps, P.oPsReels);
    if (!PtrOk(coll)) {
        S.fail = "reels collection null";
        return S;
    }
    if (P.kReelColl && Api().object_get_class &&
        !Api().ClassIsOrDerives(Api().object_get_class(coll),
                                P.kReelColl)) {
        S.fail = "reels collection class mismatch";
        return S;
    }
    if (P.oCollReels < 0) {
        S.fail = "collection Reels offset unresolved";
        return S;
    }
    void* reelsArr = ReadPtr(coll, P.oCollReels);
    if (!PtrOk(reelsArr)) {
        S.fail = "reels array null";
        return S;
    }
    uint32_t n = ArrayLen(reelsArr);
    if (n == 0 || n > 64) {
        S.fail = "reels array length implausible (" +
                 std::to_string(n) + ")";
        return S;
    }
    S.chainOk = true;
    S.reelCount = (int)n;
    for (uint32_t r = 0; r < n; ++r) {
        void* reel = ArrayElemPtr(reelsArr, r);
        if (!PtrOk(reel) || P.oReelTiles < 0) continue;
        void* tiles = ReadPtr(reel, P.oReelTiles);
        int strip = 0;
        void* items = ListItems(tiles, &strip);
        if (!items || strip <= 0) continue;
        void* head = ArrayElemPtr(items, 0);
        if (!PtrOk(head) || r >= 12) continue;
        TumHeadTile& H = S.heads[r];
        H.present = true;
        H.type = ReadInt(head, P.oPtType);
        H.score = ReadInt(head, P.oPtScore);
        H.blank = ReadBool(head, P.oTileBlank);
        if (H.blank) {
            H.letter = " ";
            H.readable = true;
        } else if (CoreRef().oTileContent >= 0) {
            void* ls = ReadPtr(head, CoreRef().oTileContent + 8);
            H.letter = ls ? Api().ReadString(ls) : "";
            H.readable = !H.letter.empty();
        }
        if (H.readable) ++S.readableHeads;
    }
    TumPlayerStats(module, S.totalScore, S.words);
    return S;
}

// Renders the snapshot as the taptest log block and produces
// the dwell signature (heads letters/types/scores + submitted
// count — pointers never appear in the signature).
static std::string TumParcelBlock(const TumParcelSnap& S,
                                  std::string& sigOut) {
    std::string block, sig;
    if (!S.chainOk) {
        block = "obs(parcel): CHAIN FAILED: " + S.fail;
        sigOut = "PX:" + S.fail;
        return block;
    }
    block += "obs(parcel): reels=" + std::to_string(S.reelCount) +
             " readableHeads=" + std::to_string(S.readableHeads);
    sig += "H";
    for (int r = 0; r < S.reelCount && r < 12; ++r) {
        const TumHeadTile& H = S.heads[r];
        block += "\nobs(parcel): reel " + std::to_string(r) +
                 " head: ";
        if (!H.present) {
            block += "<unreadable>";
            sig += "?;";
            continue;
        }
        block += H.blank ? std::string("'(blank)'")
                         : "'" + H.letter + "'";
        block += " type=" + std::to_string(H.type) +
                 " score=" + std::to_string(H.score);
        sig += (H.blank ? std::string(" ") : H.letter) + "/" +
               std::to_string(H.type) + "/" +
               std::to_string(H.score) + ";";
    }
    std::string joined;
    for (auto& w : S.words) {
        if (!joined.empty()) joined += " ";
        joined += w.empty() ? std::string("?") : w;
    }
    block += "\nobs(parcel): player totalScore=" +
             std::to_string(S.totalScore) + " submitted=" +
             std::to_string(S.words.size()) + " words=[" + joined +
             "]";
    sig += "|S" + std::to_string(S.totalScore) + "/" +
           std::to_string(S.words.size());
    sigOut = sig;
    return block;
}

static std::string TumContentStr(void* p) {
    if (!PtrOk(p)) return "<null>";
    std::string cn = Api().ObjClassFullName(p);
    if (cn == "System.String") return "'" + Api().ReadString(p) + "'";
    if (cn.find("Tile") != std::string::npos &&
        CoreRef().oTileContent >= 0) {
        void* ls = ReadPtr(p, CoreRef().oTileContent + 8);
        if (PtrOk(ls)) return "'" + Api().ReadString(ls) + "'";
    }
    return "<" + (cn.empty() ? std::string("?") : cn) + ">";
}

static void TumTmResolve(void* tm) {
    auto& P = g_tumExp;
    if (!PtrOk(tm) || !Api().object_get_class) return;
    void* tc = Api().object_get_class(tm);
    if (!tc || tc == P.tmClass) return;
    P.tmClass = tc;
    static const char* kLayerNames[] = {"<LayerState>k__BackingField",
                                        "_layerState"};
    static const char* kContentNames[] = {"<Content>k__BackingField",
                                          "_content"};
    static const char* kRackNames[] = {"<RackIndex>k__BackingField",
                                       "_rackIndex"};
    static const char* kReelNames[] = {"<ReelIndex>k__BackingField",
                                       "_reelIndex"};
    P.oTmLayer = LabOffAny(tc, kLayerNames, 2, 0x1C,
                           "TumblerTileModel.LayerState");
    P.oTmContent = LabOffAny(tc, kContentNames, 2, 0x28,
                             "TumblerTileModel.Content");
    P.oTmRack = LabOffAny(tc, kRackNames, 2, 0x50,
                          "TumblerTileModel.RackIndex");
    P.oTmReel = LabOffAny(tc, kReelNames, 2, -1,
                          "TumblerTileModel.ReelIndex");
}

static std::string TumTmDesc(void* tm, bool forSig) {
    if (!PtrOk(tm)) return "<null>";
    TumTmResolve(tm);
    auto& P = g_tumExp;
    int layer = ReadInt(tm, P.oTmLayer);
    int rack = ReadInt(tm, P.oTmRack);
    std::string content = TumContentStr(ReadPtr(tm, P.oTmContent));
    char buf[256];
    if (forSig) {
        std::snprintf(buf, sizeof(buf), "L%d/R%d/%s", layer, rack,
                      content.c_str());
    } else {
        std::snprintf(buf, sizeof(buf),
                      "model=%p layer=%d rack=%d content=%s", tm,
                      layer, rack, content.c_str());
    }
    return buf;
}

static void* TumHeadOf(void* reel) {
    auto& P = g_tumExp;
    if (!PtrOk(reel) || !Api().object_get_class) return nullptr;
    void* rc = Api().object_get_class(reel);
    if (rc && rc != P.reelClass) {
        P.reelClass = rc;
        static const char* kTilesNames[] = {
            "<TileModels>k__BackingField", "_tileModels",
            "TileModels"};
        P.oReelTiles = LabOffAny(rc, kTilesNames, 3, -1,
                                 "TumblerReelModel.TileModels");
        if (P.oReelTiles < 0)
            LABLOGW("lab: tumbler reel TileModels offset unresolved "
                    "on %s - head detection dark",
                    Api().ClassFullName(rc).c_str());
    }
    if (P.oReelTiles < 0) return nullptr;
    void* list = ReadPtr(reel, P.oReelTiles);
    int size = 0;
    void* items = ListItems(list, &size);
    if (!items || size <= 0) return nullptr;
    void* first = nullptr;
    for (int i = 0; i < size; ++i) {
        void* tm = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(tm)) continue;
        if (!first) first = tm;
        TumTmResolve(tm);
        if (P.oTmReel >= 0 && ReadInt(tm, P.oTmReel) == 0) return tm;
    }
    // ReelIndex unresolved: the strip is ordered head-first, so
    // the first entry is the head (the observe block notes this).
    return P.oTmReel < 0 ? first : nullptr;
}

// Full observable snapshot of a Tumbler round: slot machine
// board tiles (the word-bar side), each reel's head tile, and
// the player parcel's score/submitted words. sigOut is the
// compact change signature (no pointers).
static std::string TumObserve(void* gameSvc, void* module,
                              std::string& sigOut, int& reelCount) {
    TumExpResolve();
    auto& P = g_tumExp;
    reelCount = 0;
    std::string block, sig;
    void* slot = PtrOk(gameSvc) ? ReadPtr(gameSvc, P.oSvcSlotModel)
                                : nullptr;
    if (PtrOk(slot) && Api().object_get_class) {
        void* sc = Api().object_get_class(slot);
        static const char* kBoardNames[] = {
            "<BoardTiles>k__BackingField", "_boardTiles"};
        static const char* kReelsNames[] = {
            "<ReelModels>k__BackingField", "_reelModels"};
        int oBoard = LabOffAny(sc, kBoardNames, 2, 0x18,
                               "SlotMachineModel.BoardTiles");
        int oReels = LabOffAny(sc, kReelsNames, 2, 0x20,
                               "SlotMachineModel.ReelModels");
        void* bt = ReadPtr(slot, oBoard);
        int bSize = 0;
        void* bItems = ListItems(bt, &bSize);
        block += "obs: boardTiles count=" +
                 std::to_string(bItems ? bSize : -1) + ":";
        sig += "B";
        if (bItems) {
            for (int i = 0; i < bSize && i < 16; ++i) {
                void* tm = ArrayElemPtr(bItems, (uint32_t)i);
                block += " [" + TumTmDesc(tm, false) + "]";
                sig += TumTmDesc(tm, true) + ";";
            }
        }
        void* rm = ReadPtr(slot, oReels);
        int rSize = 0;
        void* rItems = ListItems(rm, &rSize);
        reelCount = rItems ? rSize : 0;
        block += "\nobs: reels=" + std::to_string(reelCount);
        if (P.oTmReel < 0)
            block += " (ReelIndex unresolved - first strip entry "
                     "taken as head)";
        sig += "|H";
        if (rItems) {
            for (int r = 0; r < rSize && r < 12; ++r) {
                void* head = TumHeadOf(ArrayElemPtr(rItems,
                                                    (uint32_t)r));
                block += "\nobs: reel " + std::to_string(r) +
                         " head: " + TumTmDesc(head, false);
                sig += TumTmDesc(head, true) + ";";
            }
        }
    } else {
        block += "obs: slotModel=<null>";
        sig += "B?";
    }
    int total = -1;
    std::vector<std::string> words;
    TumPlayerStats(module, total, words);
    std::string joined;
    for (auto& w : words) {
        if (!joined.empty()) joined += " ";
        joined += w.empty() ? std::string("?") : w;
    }
    block += "\nobs: player totalScore=" + std::to_string(total) +
             " submitted=" + std::to_string(words.size()) +
             " words=[" + joined + "]";
    sig += "|S" + std::to_string(total) + "/" +
           std::to_string(words.size());
    sigOut = sig;
    return block;
}

static std::string TumResultStr(void* result) {
    if (!PtrOk(result)) return "<null>";
    void* rc = Api().object_get_class(result);
    static const char* kScoreNames[] = {"<Score>k__BackingField",
                                        "_score"};
    static const char* kWordNames[] = {"<Word>k__BackingField",
                                       "_word"};
    int oScore = LabOffAny(rc, kScoreNames, 2, 0x10,
                           "WordSubmissionResult.Score");
    int oWord = LabOffAny(rc, kWordNames, 2, 0x18,
                          "WordSubmissionResult.Word");
    void* ws = ReadPtr(result, oWord);
    std::string w = ws ? Api().ReadString(ws) : "";
    char buf[320];
    std::snprintf(buf, sizeof(buf), "result=%p score=%d word='%s'",
                  result, ReadInt(result, oScore), w.c_str());
    return buf;
}

// ---- Selection probe (taptest v2, 4.7.29) ----
// Counts the tiles currently ON the board (the selection) via
// the client tick-state models: TumblerGameService ->
// SlotMachineModel @0x48 -> TumblerSlotMachineModel.BoardTiles
// @0x18, a List<TumblerTileModel> (dump-proven); the service's
// _sm @0xB0 state machine must also resolve for the chain to
// count as walked. Returns the BoardTiles count, or -999 when
// any step is unresolved. (The 4.7.27 build read this chain's
// lists as empty on a live round — the probe reports what it
// actually finds now, as data.)
static int TumSelBoardTiles() {
    TumExpResolve();
    auto& P = g_tumExp;
    void* svc = TumGameService();
    if (!PtrOk(svc) || P.oSvcSlotModel < 0) return -999;
    void* slotModel = ReadPtr(svc, P.oSvcSlotModel);
    if (!PtrOk(slotModel)) return -999;
    if (P.oSvcSm < 0 || !PtrOk(ReadPtr(svc, P.oSvcSm)))
        return -999;
    if (Api().object_get_class) {
        void* mc = Api().object_get_class(slotModel);
        if (mc && mc != P.slotModelClass) {
            P.slotModelClass = mc;
            P.oSmBoardTiles = LabOff(
                mc, "<BoardTiles>k__BackingField", 0x18,
                "TumblerSlotMachineModel.BoardTiles");
        }
    }
    if (P.oSmBoardTiles < 0) return -999;
    void* boardTiles = ReadPtr(slotModel, P.oSmBoardTiles);
    if (!PtrOk(boardTiles)) return -999;
    int size = 0;
    void* items = ListItems(boardTiles, &size);
    if (!items) return -999;
    return size;
}

// ---- taptest ----

struct TapState {
    int gen = -1;
    void* stateModule = nullptr;
    lab::DwellGate dwell;
    bool firePending = false;
    int64_t fireDueMs = 0;
    std::string fireSig;
    bool fired = false;
    bool afterPending = false;  // AFTER-V1 due (taptest v2)
    int64_t afterDueMs = 0;
    bool v2AfterPending = false;  // AFTER-V2 due (taptest v2)
    int64_t v2AfterDueMs = 0;
    // Fire context captured at the V1 fire; V2 reuses the same
    // target and the AFTER blocks reuse the bookkeeping.
    int fireReels = 0;
    double fireCx = 0, fireCy = 0, firePx = 0, firePy = 0;
    int fireSw = 0, fireSh = 0;
    long hookAtFire = 0;
    std::string lastNote;
};
static TapState g_tap;


// ---- submittest ----

struct SubmitState {
    int gen = -1;
    void* stateModule = nullptr;
    lab::DwellGate dwell;
    bool firePending = false;
    int64_t fireDueMs = 0;
    std::string fireKey;
    bool fired = false;
    bool afterPending = false;
    int64_t afterDueMs = 0;
    std::string lastNote;
};
static SubmitState g_sub;

// Reads the hinter's current best solution. Returns false when
// the hinter or its BestSolution list is unreadable.
static bool TumHinterBest(void* module, std::vector<int>& indices,
                          int& score, int& possible) {
    indices.clear();
    score = -1;
    possible = -1;
    void* hinter = PtrOk(module)
                       ? ReadPtr(module, g_tumExp.oModHinter)
                       : nullptr;
    if (!PtrOk(hinter) || !Api().object_get_class) return false;
    void* hc = Api().object_get_class(hinter);
    static const char* kBestNames[] = {"<BestSolution>k__BackingField",
                                       "_bestSolution"};
    static const char* kScoreNames[] = {
        "<BestSolutionScore>k__BackingField", "_bestSolutionScore"};
    static const char* kPossNames[] = {
        "<PossibleSolutions>k__BackingField", "_possibleSolutions"};
    int oBest = LabOffAny(hc, kBestNames, 2, 0x28,
                          "TumblerWordHinter.BestSolution");
    int oScore = LabOffAny(hc, kScoreNames, 2, 0x20,
                           "TumblerWordHinter.BestSolutionScore");
    int oPoss = LabOffAny(hc, kPossNames, 2, 0x30,
                          "TumblerWordHinter.PossibleSolutions");
    score = ReadInt(hinter, oScore);
    possible = ReadInt(hinter, oPoss);
    return ReadIntListColl(ReadPtr(hinter, oBest), indices, 64);
}

// Builds a managed System.Collections.Generic.List<int> holding
// vals (object_new + direct _items/_size fill; no constructor
// runs, the array is allocated at exact size).
static void* BuildIntList(const std::vector<int>& vals) {
    auto& api = Api();
    if (!api.object_new || !api.array_new) return nullptr;
    void* kInt = api.FindClassInAnyImage("System", "Int32");
    void* kListDef = api.FindClassInAnyImage(
        "System.Collections.Generic", "List`1");
    if (!kInt || !kListDef) {
        LABLOGW("lab: submittest: List<int> classes unresolved "
                "(int=%p listDef=%p)",
                kInt, kListDef);
        return nullptr;
    }
    void* kList = api.InflateGenericClass(kListDef, kInt,
                                          "List<int> (submittest)");
    if (!kList) return nullptr;
    size_t n = vals.empty() ? 1 : vals.size();
    void* arr = api.array_new(kInt, n);
    if (!arr) return nullptr;
    for (size_t i = 0; i < vals.size(); ++i)
        *(int*)((char*)arr + 0x20 + i * 4) = vals[i];
    if (api.runtime_class_init) api.runtime_class_init(kList);
    void* list = api.AllocObject(kList);
    if (!list) return nullptr;
    ResolveListOffsets(list);
    *(void**)((char*)list + ListItemsOff()) = arr;
    *(int*)((char*)list + ListSizeOff()) = (int)vals.size();
    return list;
}

static std::string TumIndicesStr(const std::vector<int>& idx) {
    std::string s = "[";
    for (size_t i = 0; i < idx.size(); ++i) {
        if (i) s += ",";
        s += std::to_string(idx[i]);
    }
    s += "]";
    return s;
}


// ---- dragtest (4.7.30; rack routes replaced 4.7.33; drag
// shape + verdict rack re-read 4.7.34) ----
// Brandon's redirect (2026-11-30): Tumbler entries cost gems /
// lives, so the fabricated-input gate test moves to the FREE
// placement games (the Zoey bot matches). The placement gesture
// is a DRAG — rack tile onto a board square, then Submit — and
// this experiment performs the tap + drag only; it NEVER
// touches Submit, so the test itself never plays a move.
//
// One arm, on the local player's turn, after the board state
// has been stable ~3 s plus a ~3 s unchanged window (the
// taptest dwell pattern):
//   1. BEFORE: board / rack / target square logged, screenshot.
//   2. TAP phase: one V2-construction DOWN/UP pair at rack
//      tile 0's centre (the fully-specified MotionEvent from
//      taptest v2 — finger tool type, SOURCE_TOUCHSCREEN).
//      +2 s observation. Isolates "does a fully-specified tap
//      register at all on the placement board" from the drag
//      mechanics.
//   3. DRAG phase: DOWN at rack tile 0, 18 ACTION_MOVE steps
//      50 ms apart stepping linearly to the target square
//      (the last MOVE lands exactly on it), a 250 ms hold,
//      UP on the target. +2 s observation. (Shape revised in
//      4.7.34 to discriminate a constant tile-trails-pointer
//      offset from last-MOVE sampling — see DragFireGesture.)
//   4. VERDICT: is the dragged letter on the target square in
//      BoardState now? SubmitAvailable and the Actions count,
//      before vs after. Plus (4.7.34) a re-read of the rack:
//      pending placements are invisible in BoardState, so the
//      rack shrinking by the dragged letter is the log-visible
//      proof the drag took the tile.
//
// GEOMETRY — grounded in live game state only; no pixel is
// guessed. If either point cannot be grounded, the arm aborts
// unfired with "dragtest: ABORT - geometry ungrounded (...)".
//   * Square world positions: the service's DefaultSquares /
//     CustomSquares dictionaries of SquareModel (managed
//     SquarePosition Vector3 field @0x30) — the product's
//     device-proven highlight source. The dictionary whose
//     live count equals W*H wins; otherwise Default (the
//     product's rule).
//   * Board camera: TileDragCamera._instances, selected with
//     the product's checks (probe squares 0 / centre / last
//     all in front, centre projection central, x increasing
//     and y decreasing across the board), preferring the
//     sub-rect camera — on this build the layer=0 instance
//     with viewportArea (0, 0.15, 1, 0.8).
//   * Rack tile 0: rack tiles are 3D scene objects, not
//     RectTransform UI — TileVM carries a Collider, board
//     input is a physics raycast through TileDragCamera, and
//     TileModel carries no live position. Two earlier routes
//     are DEAD and removed: the 4.7.30 DomainEvents ->
//     BoardScene chain (HandlerCollections is an event-type
//     registry; no BoardScene is ever among its handlers) and
//     the 4.7.31 FindObjectsOfType enumeration (crashed the
//     game at the invocation on device). As of 4.7.33 the
//     rack point comes from two field chains grounded in the
//     dump (see the rack-routes section below): ROUTE 1 =
//     TileDropManager._instance -> _rackDropTargets (a
//     RACK-only List<TileDropTarget>); ROUTE 2 =
//     SingletonEvent<ScrabbleBoardStateEvent>._instance ->
//     BoardManager -> ScrabbleBoardVm ->
//     _boardRackTileDropTargets (fallback within the route:
//     _rackGrid -> GridLayout3D._dropTargets). Both routes
//     pick targetIndex 0; route 1 wins. The rackprobe
//     experiment probes both routes read-only.
//   * Pixels: Camera.WorldToScreenPoint invoked through the
//     resolver — a read-only computation, the same class of
//     use as the product's approved highlight — converted to
//     MotionEvent's top-left origin (py = surfaceH - sy).

static float DragReadFloat(const void* obj, int off) {
    if (!obj || off < 0) return 0.0f;
    float f;
    std::memcpy(&f, (const char*)obj + off, sizeof(f));
    return f;
}

static char DragFold(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

// Letter equality for the verdict: blanks (empty strings)
// match blanks; otherwise the first letters, case-folded.
static bool DragLettersMatch(const std::string& a,
                             const std::string& b) {
    if (a.empty() || b.empty()) return a.empty() && b.empty();
    return DragFold(a[0]) == DragFold(b[0]);
}

// ---- dragtest JNI gesture builder ----
// The taptest V2 construction, generalised to arbitrary
// actions / coordinates / timestamps so one gesture can be a
// whole DOWN -> MOVE* -> UP sequence sharing one downTime.
// Same JNI discipline as SynthTapVariant: exception checked
// and cleared after every call; a construction failure names
// the step and aborts the phase cleanly.

struct DragJni {
    JNIEnv* env = nullptr;
    bool attached = false;
    jclass me = nullptr;
    jmethodID obtain = nullptr;
    jobject pc = nullptr;
    jobjectArray ppArr = nullptr;
    jobjectArray pcArr = nullptr;
    jfieldID fPcX = nullptr, fPcY = nullptr;
    jfieldID fPcPressure = nullptr, fPcSize = nullptr;
    const char* fail = nullptr;
};

static bool DragJniOpen(DragJni& J) {
    if (!g_origInject3 && !g_origInject4) {
        J.fail = "no original nativeInjectEvent known";
        return false;
    }
    if (!g_vm) {
        J.fail = "no JavaVM";
        return false;
    }
    JNIEnv* env = nullptr;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK ||
        !env) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK ||
            !env) {
            J.fail = "attach thread";
            return false;
        }
        J.attached = true;
    }
    J.env = env;
    env->PushLocalFrame(64);
    auto bad = [&J](const char* step) {
        J.fail = step;
        return false;
    };
    J.me = env->FindClass("android/view/MotionEvent");
    if (TapExc(env) || !J.me) return bad("FindClass MotionEvent");
    jclass ppCls =
        env->FindClass("android/view/MotionEvent$PointerProperties");
    if (TapExc(env) || !ppCls)
        return bad("FindClass PointerProperties");
    jclass pcCls =
        env->FindClass("android/view/MotionEvent$PointerCoords");
    if (TapExc(env) || !pcCls) return bad("FindClass PointerCoords");
    jmethodID ppCtor = env->GetMethodID(ppCls, "<init>", "()V");
    if (TapExc(env) || !ppCtor) return bad("PointerProperties ctor");
    jmethodID pcCtor = env->GetMethodID(pcCls, "<init>", "()V");
    if (TapExc(env) || !pcCtor) return bad("PointerCoords ctor");
    jfieldID fPpId = env->GetFieldID(ppCls, "id", "I");
    if (TapExc(env) || !fPpId) return bad("PointerProperties.id");
    jfieldID fPpTool = env->GetFieldID(ppCls, "toolType", "I");
    if (TapExc(env) || !fPpTool)
        return bad("PointerProperties.toolType");
    J.fPcX = env->GetFieldID(pcCls, "x", "F");
    if (TapExc(env) || !J.fPcX) return bad("PointerCoords.x");
    J.fPcY = env->GetFieldID(pcCls, "y", "F");
    if (TapExc(env) || !J.fPcY) return bad("PointerCoords.y");
    J.fPcPressure = env->GetFieldID(pcCls, "pressure", "F");
    if (TapExc(env) || !J.fPcPressure)
        return bad("PointerCoords.pressure");
    J.fPcSize = env->GetFieldID(pcCls, "size", "F");
    if (TapExc(env) || !J.fPcSize) return bad("PointerCoords.size");
    jobject pp = env->NewObject(ppCls, ppCtor);
    if (TapExc(env) || !pp) return bad("new PointerProperties");
    env->SetIntField(pp, fPpId, (jint)0);
    env->SetIntField(pp, fPpTool, (jint)1 /*TOOL_TYPE_FINGER*/);
    if (TapExc(env)) return bad("set PointerProperties fields");
    J.pc = env->NewObject(pcCls, pcCtor);
    if (TapExc(env) || !J.pc) return bad("new PointerCoords");
    J.ppArr = env->NewObjectArray(1, ppCls, nullptr);
    if (TapExc(env) || !J.ppArr)
        return bad("new PointerProperties array");
    env->SetObjectArrayElement(J.ppArr, 0, pp);
    if (TapExc(env)) return bad("fill PointerProperties array");
    J.pcArr = env->NewObjectArray(1, pcCls, nullptr);
    if (TapExc(env) || !J.pcArr) return bad("new PointerCoords array");
    env->SetObjectArrayElement(J.pcArr, 0, J.pc);
    if (TapExc(env)) return bad("fill PointerCoords array");
    J.obtain = env->GetStaticMethodID(
        J.me, "obtain",
        "(JJII[Landroid/view/MotionEvent$PointerProperties;"
        "[Landroid/view/MotionEvent$PointerCoords;IIFFIIII)"
        "Landroid/view/MotionEvent;");
    if (TapExc(env) || !J.obtain)
        return bad("MotionEvent.obtain (full)");
    return true;
}

static void DragJniClose(DragJni& J) {
    if (!J.env) return;
    J.env->PopLocalFrame(nullptr);
    if (J.attached) g_vm->DetachCurrentThread();
    J.env = nullptr;
}

// Builds ONE V2 event. The caller injects it (TapInject) and
// deletes the local ref. nullptr + J.fail on failure.
static jobject DragBuildEvent(DragJni& J, int action, float x,
                              float y, float pressure,
                              int64_t downTime, int64_t eventTime) {
    JNIEnv* env = J.env;
    env->SetFloatField(J.pc, J.fPcX, (jfloat)x);
    env->SetFloatField(J.pc, J.fPcY, (jfloat)y);
    env->SetFloatField(J.pc, J.fPcPressure, (jfloat)pressure);
    env->SetFloatField(J.pc, J.fPcSize, (jfloat)1.0f);
    if (TapExc(env)) {
        J.fail = "set PointerCoords fields";
        return nullptr;
    }
    jobject ev = env->CallStaticObjectMethod(
        J.me, J.obtain, (jlong)downTime, (jlong)eventTime,
        (jint)action, (jint)1 /*pointerCount*/, J.ppArr, J.pcArr,
        (jint)0 /*metaState*/, (jint)0 /*buttonState*/,
        (jfloat)1.0f, (jfloat)1.0f, (jint)0 /*deviceId*/,
        (jint)0 /*edgeFlags*/, (jint)0x1002 /*SOURCE_TOUCHSCREEN*/,
        (jint)0 /*flags*/);
    if (TapExc(env) || !ev) {
        J.fail = "obtain event (full)";
        return nullptr;
    }
    return ev;
}

struct DragTapResult {
    bool built = false;
    bool downRet = false;
    bool upRet = false;
    const char* fail = nullptr;
};

// TAP phase: one V2 DOWN/UP pair, 60 ms apart, at (px, py).
// The log id is a parameter so other experiments (autoplay's
// Submit tap, 4.7.44) write their lines into their own log;
// dragtest passes "dragtest" and its lines are unchanged.
static DragTapResult DragFireTap(float px, float py,
                                 const char* logId = "dragtest") {
    DragTapResult R;
    DragJni J;
    if (!DragJniOpen(J)) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    int64_t t = TapUptimeMillis(J.env);
    jobject down = DragBuildEvent(J, 0 /*ACTION_DOWN*/, px, py,
                                  1.0f, t, t);
    if (!down) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    TapEventInfo info = TapEventReadback(J.env, J.me, down);
    LabWrite(logId,
             "%s: TAP DOWN event source=%d device=%d "
             "toolType=%d downTime=%lld eventTime=%lld",
             logId, info.source, info.device, info.toolType,
             info.downTime, info.eventTime);
    R.downRet = TapInject(J.env, down);
    J.env->DeleteLocalRef(down);
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    jobject up = DragBuildEvent(J, 1 /*ACTION_UP*/, px, py, 0.0f,
                                t, t + 60);
    if (!up) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    R.upRet = TapInject(J.env, up);
    J.env->DeleteLocalRef(up);
    R.built = true;
    DragJniClose(J);
    return R;
}

struct DragGestureResult {
    bool built = false;
    int moves = 0;
    bool allRet = false;
    const char* fail = nullptr;
};

// DRAG phase (shape revised 4.7.34): DOWN at (x0, y0), 18
// ACTION_MOVE steps stepMs apart stepping linearly to (x1, y1)
// with DragStepPoint over 18 intervals — so MOVE #18 lands
// EXACTLY on the target pixel — then a 250 ms hold with the
// pointer still down, then UP on the target at
// t0 + 18*stepMs + 250. One downTime for the whole gesture.
// stepMs defaults to the device-proven 50 ms; the speedtest
// experiment (4.7.45) passes its ladder rate — the interval
// is the ONLY gesture parameter that varies there.
//
// Why this shape: the 4.7.33 drag (9 MOVEs over 10 intervals,
// last MOVE at 90% of the path) REGISTERED but the tile
// landed at idx 110, ≈ (-90,+64) px from the idx 97 aim. Two
// candidate causes: (H1) the dragged tile trails the pointer
// by a constant offset, so the drop point = pointer + a
// constant delta; (H2) the game samples the drop from the
// LAST MOVE event, which sat at 90% of the path. With the
// last MOVE exactly on target and a hold before UP, H2
// predicts an on-target landing; H1 predicts the same
// constant offset as 4.7.33. One drag discriminates them.
static DragGestureResult DragFireGesture(float x0, float y0,
                                         float x1, float y1,
                                         int targetIdx,
                                         const char* logId =
                                             "dragtest",
                                         int64_t stepMs = 50) {
    DragGestureResult R;
    DragJni J;
    if (!DragJniOpen(J)) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    const int kIntervals = 18;
    const int64_t kStepMs = stepMs;
    const int64_t kDwellMs = 250;
    double lastX, lastY;
    lab::DragStepPoint(x0, y0, x1, y1, kIntervals, kIntervals,
                       lastX, lastY);
    LabWrite(logId,
             "%s: DRAG shape moves=%d lastMove=(%.1f,%.1f) "
             "up=(%.1f,%.1f) dwellMs=%lld target idx=%d "
             "pixel=(%.1f,%.1f)",
             logId, kIntervals, lastX, lastY, (double)x1,
             (double)y1, (long long)kDwellMs, targetIdx, (double)x1,
             (double)y1);
    int64_t t0 = TapUptimeMillis(J.env);
    jobject down = DragBuildEvent(J, 0 /*ACTION_DOWN*/, x0, y0,
                                  1.0f, t0, t0);
    if (!down) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    TapEventInfo info = TapEventReadback(J.env, J.me, down);
    LabWrite(logId,
             "%s: DOWN event source=%d device=%d "
             "toolType=%d downTime=%lld eventTime=%lld",
             logId, info.source, info.device, info.toolType,
             info.downTime, info.eventTime);
    bool all = TapInject(J.env, down);
    J.env->DeleteLocalRef(down);
    for (int k = 1; k <= kIntervals; ++k) {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(kStepMs));
        double sx, sy;
        lab::DragStepPoint(x0, y0, x1, y1, k, kIntervals, sx, sy);
        jobject mv = DragBuildEvent(J, 2 /*ACTION_MOVE*/,
                                    (float)sx, (float)sy, 1.0f, t0,
                                    t0 + kStepMs * k);
        if (!mv) {
            // Best effort: lift the pointer so the game is not
            // left mid-gesture, then report the failed step.
            jobject up = DragBuildEvent(J, 1 /*ACTION_UP*/, (float)sx,
                                        (float)sy, 0.0f, t0,
                                        t0 + kStepMs * k);
            if (up) {
                TapInject(J.env, up);
                J.env->DeleteLocalRef(up);
            }
            R.fail = J.fail;
            DragJniClose(J);
            return R;
        }
        bool r = TapInject(J.env, mv);
        J.env->DeleteLocalRef(mv);
        all = all && r;
        ++R.moves;
    }
    // Hold: pointer stays down on the target for kDwellMs with
    // no events, then UP at the target pixel.
    std::this_thread::sleep_for(std::chrono::milliseconds(kDwellMs));
    jobject up = DragBuildEvent(J, 1 /*ACTION_UP*/, x1, y1, 0.0f,
                                t0, t0 + kStepMs * kIntervals +
                                        kDwellMs);
    if (!up) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    bool upRet = TapInject(J.env, up);
    J.env->DeleteLocalRef(up);
    R.allRet = all && upRet;
    R.built = true;
    DragJniClose(J);
    return R;
}

// ---- dragtest resolution (name-first, dump fallbacks) ----

struct DragShared {
    bool tried = false;
    void* kSquareModel = nullptr;
    void* kTileDragCamera = nullptr;
    void* kCamera = nullptr;
    void* kComponent = nullptr;
    void* kTransform = nullptr;
    void* kBoardVM = nullptr;
    void* kGridLayout = nullptr;
    void* kDropTarget = nullptr;
    void* kTileDropManager = nullptr;
    void* kSingletonEventDef = nullptr;
    void* kBoardStateEvent = nullptr;
    void* kBaseBoardManager = nullptr;
    void* kTileModel = nullptr;
    void* kPlayerData = nullptr;
    void* kBaseGameDto = nullptr;
    void* kPlayerParcel = nullptr;
    void* mWorldToScreen = nullptr;
    void* mGetTransform = nullptr;
    void* mGetPosition = nullptr;
    int oSvcDefault = -2, oSvcCustom = -2;
    int oSvcSelf = -2, oSvcFooter = -2;
    int oSqPos = -2;
    int oTdcCam = -2, oTdcArea = -2, oTdcLayer = -2;
    int oTdmRackTargets = -2;
    int oEventBoardManager = -2;
    int oMgrBoardVm = -2;
    int oVmBoardGrid = -2, oVmRackGrid = -2, oVmDropArr = -2;
    int oGridTargets = -2;
    int oDtIndex = -2, oDtType = -2;
    int oBmTiles = -2, oBmDto = -2, oBmRackDto = -2;
    int oTmLayer = -2, oTmIndex = -2, oTmContent = -2;
    int oPdUserId = -2;
    int oDtoCurrent = -2;
    int oDtoGameId = -2;
    int oParcelState = -2, oParcelActions = -2;
    int oParcelPlayers = -2;
    int oStateTiles = -2, oStateStates = -2;
    int oTileBoardIndex = -2;
    int oPpUserId = -2, oPpRack = -2;
    int oLayoutW = -2, oLayoutH = -2;
    int oFooterSubmit = -2;  // on the footer model's live class
};
static DragShared g_drag;

static void DragResolve() {
    DragShared& D = g_drag;
    if (D.tried) return;
    D.tried = true;
    Core& R = CoreRef();
    auto& A = Api();
    D.kSquareModel = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board.Logic", "SquareModel");
    D.kTileDragCamera = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board", "TileDragCamera");
    D.kCamera = A.FindClassInAnyImage("UnityEngine", "Camera");
    D.kComponent = A.FindClassInAnyImage("UnityEngine", "Component");
    D.kTransform = A.FindClassInAnyImage("UnityEngine", "Transform");
    D.kBoardVM = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board", "ScrabbleBoardVM");
    D.kTileDropManager = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board", "TileDropManager");
    D.kSingletonEventDef = A.FindClassInAnyImage(
        "PierPlay.Client.Events", "SingletonEvent`1");
    D.kBoardStateEvent = A.FindClassInAnyImage(
        "Scrabble.Client.Game", "ScrabbleBoardStateEvent");
    D.kBaseBoardManager = A.FindClassInAnyImage(
        "Scrabble.Client.Game.Managers.Board.Base",
        "BaseBoardManager");
    D.kGridLayout = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board", "GridLayout3D");
    D.kDropTarget = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board", "TileDropTarget");
    D.kTileModel = A.FindClassInAnyImage(
        "Scrabble.Client.Modules.Board.Logic", "TileModel");
    D.kPlayerData = A.FindClassInAnyImage("Scrabble.Client.Game",
                                          "ScrabblePlayerData");
    D.kBaseGameDto = A.FindClassInAnyImage(
        "Scrabble.Common.Game.Core", "BaseGameDto");
    D.kPlayerParcel = A.FindClassInAnyImage(
        "Scrabble.Common.Game.Scrabble.DataParcels",
        "ScrabblePlayerStateDataParcel");
    if (D.kCamera)
        D.mWorldToScreen =
            A.Method(D.kCamera, "WorldToScreenPoint", 1);
    if (D.kComponent)
        D.mGetTransform = A.Method(D.kComponent, "get_transform", 0);
    if (D.kTransform)
        D.mGetPosition = A.Method(D.kTransform, "get_position", 0);
    if (R.kGameService) {
        D.oSvcDefault = LabOff(R.kGameService,
                               "<DefaultSquares>k__BackingField",
                               0x50, "svc DefaultSquares");
        D.oSvcCustom = LabOff(R.kGameService,
                              "<CustomSquares>k__BackingField",
                              0x58, "svc CustomSquares");
        D.oSvcSelf = LabOff(R.kGameService, "<Self>k__BackingField",
                            0x30, "svc Self");
        D.oSvcFooter = LabOff(R.kGameService,
                              "<FooterModel>k__BackingField", 0x68,
                              "svc FooterModel");
    }
    if (D.kSquareModel)
        D.oSqPos = LabOff(D.kSquareModel,
                          "<SquarePosition>k__BackingField", 0x30,
                          "SquareModel SquarePosition");
    if (D.kTileDragCamera) {
        D.oTdcCam = LabOff(D.kTileDragCamera, "_cam", 0x38,
                           "TileDragCamera _cam");
        D.oTdcArea = LabOff(D.kTileDragCamera, "_viewportArea",
                            0x20, "TileDragCamera _viewportArea");
        D.oTdcLayer = LabOff(D.kTileDragCamera, "_layer", 0x34,
                             "TileDragCamera _layer");
    }
    if (D.kTileDropManager)
        D.oTdmRackTargets = LabOff(D.kTileDropManager,
                                   "_rackDropTargets", 0x18,
                                   "TileDropManager "
                                   "_rackDropTargets");
    if (D.kBoardStateEvent)
        D.oEventBoardManager =
            LabOff(D.kBoardStateEvent,
                   "<BoardManager>k__BackingField", 0x18,
                   "ScrabbleBoardStateEvent BoardManager");
    if (D.kBaseBoardManager)
        D.oMgrBoardVm =
            LabOff(D.kBaseBoardManager,
                   "<ScrabbleBoardVm>k__BackingField", 0x88,
                   "BaseBoardManager ScrabbleBoardVm");
    if (D.kBoardVM) {
        D.oVmBoardGrid = LabOff(D.kBoardVM, "_boardGrid", 0x78,
                                "BoardVM _boardGrid");
        D.oVmRackGrid = LabOff(D.kBoardVM, "_rackGrid", 0x80,
                               "BoardVM _rackGrid");
        D.oVmDropArr = LabOff(D.kBoardVM,
                              "_boardRackTileDropTargets", 0x140,
                              "BoardVM _boardRackTileDropTargets");
    }
    if (D.kGridLayout)
        D.oGridTargets = LabOff(D.kGridLayout, "_dropTargets", 0x40,
                                "GridLayout3D _dropTargets");
    if (D.kDropTarget) {
        D.oDtIndex = LabOff(D.kDropTarget, "targetIndex", 0x20,
                            "TileDropTarget targetIndex");
        D.oDtType = LabOff(D.kDropTarget, "targetType", 0x24,
                           "TileDropTarget targetType");
    }
    if (R.kBoardModel) {
        D.oBmTiles = LabOff(R.kBoardModel, "Tiles", 0x80,
                            "BoardModel Tiles");
        D.oBmDto = LabOff(R.kBoardModel, "<GameDto>k__BackingField",
                          0xB8, "BoardModel GameDto");
        D.oBmRackDto = LabOff(R.kBoardModel, "_rackTilesFromDTO",
                              0x1F0, "BoardModel _rackTilesFromDTO");
    }
    if (D.kTileModel) {
        D.oTmLayer = LabOff(D.kTileModel, "LayerState", 0x30,
                            "TileModel LayerState");
        D.oTmIndex = LabOff(D.kTileModel, "_index", 0x20,
                            "TileModel _index");
        D.oTmContent = LabOff(D.kTileModel, "Content", 0x50,
                              "TileModel Content");
    }
    if (D.kPlayerData)
        D.oPdUserId = LabOff(D.kPlayerData, "<UserId>k__BackingField",
                             0x18, "PlayerData UserId");
    if (D.kBaseGameDto) {
        D.oDtoCurrent = LabOff(D.kBaseGameDto,
                               "<CurrentPlayerId>k__BackingField",
                               0x28, "BaseGameDto CurrentPlayerId");
        // The game's stable id (autoplay session identity,
        // 4.7.47): a string, ProtoMember 1 on BaseGameDto.
        D.oDtoGameId = LabOff(D.kBaseGameDto,
                              "<GameId>k__BackingField", 0x10,
                              "BaseGameDto GameId");
    }
    if (R.kParcel) {
        D.oParcelState = LabOff(R.kParcel,
                                "<BoardState>k__BackingField", 0x50,
                                "parcel BoardState");
        D.oParcelActions = LabOff(R.kParcel,
                                  "<Actions>k__BackingField", 0x60,
                                  "parcel Actions");
        D.oParcelPlayers = LabOff(R.kParcel,
                                  "<Players>k__BackingField", 0x68,
                                  "parcel Players");
        void* bsClass = A.ElementClassOfField(
            R.kParcel, "<BoardState>k__BackingField");
        if (bsClass) {
            D.oStateTiles = LabOff(bsClass, "<Tiles>k__BackingField",
                                   0x20, "BoardState Tiles");
            D.oStateStates = LabOff(bsClass,
                                    "<TileStates>k__BackingField",
                                    0x18, "BoardState TileStates");
        }
    }
    if (R.kTile)
        D.oTileBoardIndex = LabOff(R.kTile,
                                   "<BoardIndex>k__BackingField",
                                   0x30, "Tile BoardIndex");
    if (D.kPlayerParcel) {
        D.oPpUserId = LabOff(D.kPlayerParcel,
                             "<UserId>k__BackingField", 0x10,
                             "player parcel UserId");
        D.oPpRack = LabOff(D.kPlayerParcel, "<Rack>k__BackingField",
                           0x20, "player parcel Rack");
    }
    if (R.kBoardLayout) {
        static const char* kW[] = {"<Width>k__BackingField",
                                   "_width"};
        static const char* kH[] = {"<Height>k__BackingField",
                                   "_height"};
        D.oLayoutW = LabOffAny(R.kBoardLayout, kW, 2, 0x10,
                               "dragtest layout Width");
        D.oLayoutH = LabOffAny(R.kBoardLayout, kH, 2, 0x12,
                               "dragtest layout Height");
    }
    LABLOGI("lab: dragtest resolver: sqModel=%p tdc=%p cam=%p "
            "w2s=%p vm=%p grid=%p dt=%p tdm=%p sgle=%p bse=%p "
            "bbm=%p",
            D.kSquareModel, D.kTileDragCamera, D.kCamera,
            D.mWorldToScreen, D.kBoardVM, D.kGridLayout,
            D.kDropTarget, D.kTileDropManager, D.kSingletonEventDef,
            D.kBoardStateEvent, D.kBaseBoardManager);
}

// ---- dragtest reads ----

// BoardState of `parcel` -> tile board indices + letters and
// the W*H board string ('.' empty, '?' tile with no readable
// letter, otherwise the letter). BoardState.Tiles is a Tile[]
// ARRAY (dump-proven); each Tile carries its BoardIndex.
static bool DragReadBoard(void* parcel, int W, int H,
                          std::vector<int>& outIdx,
                          std::vector<std::string>& outLetters,
                          std::string& outBoardStr) {
    Core& R = CoreRef();
    DragShared& D = g_drag;
    outIdx.clear();
    outLetters.clear();
    outBoardStr.clear();
    if (!PtrOk(parcel) || W <= 0 || H <= 0 || D.oParcelState < 0 ||
        D.oStateTiles < 0)
        return false;
    void* state = ReadPtr(parcel, D.oParcelState);
    if (!PtrOk(state)) return false;
    void* tiles = ReadPtr(state, D.oStateTiles);
    if (!PtrOk(tiles) || !IsArrayObj(tiles)) return false;
    uint32_t n = ArrayLen(tiles);
    if (n > 4096) return false;
    int total = W * H;
    std::vector<std::string> byIdx((size_t)total);
    std::vector<char> has((size_t)total, 0);
    for (uint32_t i = 0; i < n; ++i) {
        void* t = ArrayElemPtr(tiles, i);
        if (!PtrOk(t)) continue;
        int bi = D.oTileBoardIndex >= 0
                     ? ReadInt(t, D.oTileBoardIndex)
                     : -1;
        void* ls = ReadPtr(t, R.oTileContent + 8);
        std::string letter = ls ? Api().ReadString(ls) : "";
        outIdx.push_back(bi);
        outLetters.push_back(letter);
        if (bi >= 0 && bi < total) {
            has[bi] = 1;
            byIdx[bi] = letter;
        }
    }
    outBoardStr.assign((size_t)total, '.');
    for (int i = 0; i < total; ++i) {
        if (!has[i]) continue;
        const std::string& L = byIdx[i];
        outBoardStr[i] = L.empty() ? '?' : L[0];
    }
    return true;
}

static int DragActionsCount(void* parcel) {
    DragShared& D = g_drag;
    if (!PtrOk(parcel) || D.oParcelActions < 0) return -1;
    void* actions = ReadPtr(parcel, D.oParcelActions);
    if (!PtrOk(actions)) return -1;
    int size = -1;
    void* items = ListItems(actions, &size);
    return items ? size : -1;
}

// ScrabbleFooterModel.SubmitAvailable, the placement
// experiment's path (service -> FooterModel -> the byte).
static int DragSubmitAvailable(void* svc) {
    DragShared& D = g_drag;
    if (!PtrOk(svc) || D.oSvcFooter < 0) return -1;
    void* footer = ReadPtr(svc, D.oSvcFooter);
    if (!PtrOk(footer)) return -1;
    if (D.oFooterSubmit < 0) {
        void* fc = Api().object_get_class
                       ? Api().object_get_class(footer)
                       : nullptr;
        D.oFooterSubmit =
            LabOff(fc, "<SubmitAvailable>k__BackingField", 0x19,
                   "dragtest footer SubmitAvailable");
    }
    if (D.oFooterSubmit < 0) return -1;
    return ReadBool(footer, D.oFooterSubmit) ? 1 : 0;
}

struct DragSnap {
    bool live = false;
    std::string why;
    void* svc = nullptr;
    void* bm = nullptr;
    void* parcel = nullptr;
    std::string gameId;
    int W = 0, H = 0;
    int selfId = -1, curId = -1;
    std::vector<std::string> rack;
    std::string rackSrc;
    std::vector<int> tileIdx;
    std::vector<std::string> tileLetters;
    int actions = -1;
    int submit = -1;
    std::string boardStr;
    std::string sig;
};

// Full gate: a placement game (header GameType SCRABBLE=6) on
// the LOCAL player's turn with a readable rack (>= 1 tile) and
// board — the product reader's self/turn determination
// (service Self -> UserId vs BoardModel GameDto ->
// CurrentPlayerId).
static DragSnap DragSnapshot() {
    DragSnap S;
    Core& R = CoreRef();
    DragShared& D = g_drag;
    DragResolve();
    S.svc = GameService();
    if (!PtrOk(S.svc)) {
        S.why = "no game service";
        return S;
    }
    S.bm = ReadPtr(S.svc, R.oSvcBoardModel);
    if (!PtrOk(S.bm) ||
        (R.kBoardModel && !IsObjOf(S.bm, R.kBoardModel))) {
        S.why = "no board model";
        return S;
    }
    LabResolveShared();
    void* header = ReadPtr(S.bm, R.oBmGameHeader);
    bool gtHas = false;
    int gtVal = -1;
    if (LabHeaderOk(header) && g_shared.oHdrType >= 0) {
        gtHas = *(const unsigned char*)((const char*)header +
                                         g_shared.oHdrType) != 0;
        gtVal = ReadInt(header, g_shared.oHdrType + 4);
    }
    if (!gtHas || gtVal != 6) {
        S.why = "header GameType is not SCRABBLE(6)";
        return S;
    }
    S.parcel = ReadPtr(S.bm, R.oBmScrabbleData);
    if (!PtrOk(S.parcel) ||
        (R.kParcel && !IsObjOf(S.parcel, R.kParcel))) {
        S.why = "no scrabble parcel";
        return S;
    }
    void* layout = ReadPtr(S.parcel, R.oParcelLayout);
    if (!PtrOk(layout)) {
        S.why = "no board layout";
        return S;
    }
    S.W = ReadShort(layout, D.oLayoutW);
    S.H = ReadShort(layout, D.oLayoutH);
    if (S.W < 2 || S.W > 32 || S.H < 2 || S.H > 32) {
        S.why = "board size unreadable";
        return S;
    }
    void* self = D.oSvcSelf >= 0 ? ReadPtr(S.svc, D.oSvcSelf)
                                 : nullptr;
    S.selfId = PtrOk(self) && D.oPdUserId >= 0
                   ? ReadInt(self, D.oPdUserId)
                   : -1;
    void* dto = D.oBmDto >= 0 ? ReadPtr(S.bm, D.oBmDto) : nullptr;
    // Session identity (autoplay, 4.7.47): the game's
    // stable GameId string, read here because the DTO is
    // resolved ahead of the turn gate — snapshots waiting
    // on the bot's turn carry it too. Empty when the DTO
    // or the field cannot be read; consumers treat empty
    // as "no identity information", never as a change.
    if (PtrOk(dto) && D.oDtoGameId >= 0) {
        void* idStr = ReadPtr(dto, D.oDtoGameId);
        if (PtrOk(idStr)) S.gameId = Api().ReadString(idStr);
    }
    S.curId = PtrOk(dto) && D.oDtoCurrent >= 0
                  ? ReadInt(dto, D.oDtoCurrent)
                  : -1;
    if (S.selfId < 0 || S.curId != S.selfId) {
        S.why = "not the local player's turn";
        return S;
    }
    // Rack: BoardModel._rackTilesFromDTO first (the product's
    // primary source); the self player's parcel rack as the
    // fallback.
    void* dtoList = D.oBmRackDto >= 0 ? ReadPtr(S.bm, D.oBmRackDto)
                                      : nullptr;
    int rackTotal = 0;
    if (PtrOk(dtoList) &&
        ReadStringsColl(dtoList, S.rack, 64, &rackTotal,
                        SetLayout()) &&
        !S.rack.empty())
        S.rackSrc = "dto";
    if (S.rack.empty()) {
        S.rack.clear();
        void* players = D.oParcelPlayers >= 0
                            ? ReadPtr(S.parcel, D.oParcelPlayers)
                            : nullptr;
        int psz = 0;
        void* pitems = PtrOk(players) ? ListItems(players, &psz)
                                      : nullptr;
        if (pitems) {
            for (int i = 0; i < psz; ++i) {
                void* p = ArrayElemPtr(pitems, (uint32_t)i);
                if (!PtrOk(p)) continue;
                if (D.kPlayerParcel && Api().object_get_class &&
                    !Api().ClassIsOrDerives(
                        Api().object_get_class(p), D.kPlayerParcel))
                    continue;
                int uid = D.oPpUserId >= 0 ? ReadInt(p, D.oPpUserId)
                                           : -1;
                if (uid != S.selfId) continue;
                void* rackList = D.oPpRack >= 0
                                     ? ReadPtr(p, D.oPpRack)
                                     : nullptr;
                int pTotal = 0;
                if (PtrOk(rackList) &&
                    ReadStringsColl(rackList, S.rack, 64, &pTotal,
                                    SetLayout()) &&
                    !S.rack.empty()) {
                    S.rackSrc = "parcel";
                    break;
                }
                S.rack.clear();
            }
        }
    }
    if (S.rack.empty()) {
        S.why = "rack empty or unreadable";
        return S;
    }
    if (!DragReadBoard(S.parcel, S.W, S.H, S.tileIdx, S.tileLetters,
                       S.boardStr)) {
        S.why = "board unreadable";
        return S;
    }
    S.actions = DragActionsCount(S.parcel);
    S.submit = DragSubmitAvailable(S.svc);
    S.sig = S.boardStr + "|rack=";
    for (size_t i = 0; i < S.rack.size(); ++i) {
        if (i) S.sig += ",";
        S.sig += S.rack[i].empty() ? std::string("_") : S.rack[i];
    }
    char tail[32];
    std::snprintf(tail, sizeof(tail), "|a=%d", S.actions);
    S.sig += tail;
    S.live = true;
    return S;
}

// ---- dragtest geometry ----

// World -> screen via the selected camera (resolver
// invocation, read-only). Screen y is bottom-left origin;
// callers flip to MotionEvent's top-left origin.
static bool DragProject(void* cam, float x, float y, float z,
                        float& sx, float& sy, float& sz) {
    DragShared& D = g_drag;
    if (!PtrOk(cam) || !D.mWorldToScreen || !Api().object_unbox)
        return false;
    float in[3] = {x, y, z};
    void* params[1] = {in};
    void* ret = Api().Invoke(D.mWorldToScreen, cam, params);
    if (!ret) return false;
    void* raw = Api().object_unbox(ret);
    if (!raw) return false;
    float out[3] = {0, 0, 0};
    std::memcpy(out, raw, sizeof(out));
    sx = out[0];
    sy = out[1];
    sz = out[2];
    return true;
}

// Fills pos (3 floats per square) + okf for the chosen squares
// dictionary, per the product's selection rule. Log lines go
// to experiment `expId`'s file (dragtest and rackprobe share
// this geometry).
static bool DragCollectPositions(void* svc, int want,
                                 std::vector<float>& outPos,
                                 std::vector<char>& outOk,
                                 std::string& outSrc,
                                 const char* expId) {
    DragShared& D = g_drag;
    auto collect = [&](int off, std::vector<float>& pos,
                       std::vector<char>& okf, int& count) {
        pos.assign((size_t)want * 3, 0.0f);
        okf.assign((size_t)want, 0);
        count = 0;
        if (off < 0) return;
        void* dict = ReadPtr(svc, off);
        if (!PtrOk(dict)) return;
        ForEachEntry(dict, true, DictLayout(),
                     [&](int, void* keyPtr, void* valObj) {
                         if (!PtrOk(valObj)) return;
                         ++count;
                         int key = (int)(uintptr_t)keyPtr;
                         if (key < 0 || key >= want) return;
                         okf[key] = 1;
                         pos[key * 3 + 0] =
                             DragReadFloat(valObj, D.oSqPos);
                         pos[key * 3 + 1] =
                             DragReadFloat(valObj, D.oSqPos + 4);
                         pos[key * 3 + 2] =
                             DragReadFloat(valObj, D.oSqPos + 8);
                     });
    };
    std::vector<float> defPos, cusPos;
    std::vector<char> defOk, cusOk;
    int defCount = 0, cusCount = 0;
    collect(D.oSvcDefault, defPos, defOk, defCount);
    collect(D.oSvcCustom, cusPos, cusOk, cusCount);
    LabWrite(expId,
             "%s: square dictionaries default=%d custom=%d "
             "want=%d",
             expId, defCount, cusCount, want);
    if (cusCount == want && defCount != want) {
        outPos = cusPos;
        outOk = cusOk;
        outSrc = "CustomSquares";
    } else {
        outPos = defPos;
        outOk = defOk;
        outSrc = "DefaultSquares";
    }
    for (int i = 0; i < want; ++i)
        if (outOk[i]) return true;
    return false;
}

struct DragCamPick {
    void* cam = nullptr;
    int layer = -999;
    float area[4] = {0, 0, 0, 0};
    bool subrect = false;
};

// The product's camera selection over TileDragCamera
// ._instances: probe squares 0 / centre / last must project in
// front, the centre must land central, x must increase and y
// decrease across the board; sub-rect cameras win, then the
// centre projection closest to (0.5W, 0.40H).
static bool DragPickCamera(const std::vector<float>& pos,
                           const std::vector<char>& okf, int W,
                           int H, DragCamPick& out,
                           const char* expId) {
    DragShared& D = g_drag;
    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
    int total = W * H;
    int idx0 = 0, idxC = (H / 2) * W + W / 2, idxL = total - 1;
    if (!okf[idx0] || !okf[idxC] || !okf[idxL]) {
        LabWrite(expId,
                 "%s: camera selection impossible - probe "
                 "squares 0/%d/%d lack positions",
                 expId, idxC, idxL);
        return false;
    }
    void* instList = nullptr;
    if (!D.kTileDragCamera ||
        !Api().StaticFieldValue(D.kTileDragCamera, "_instances",
                                &instList) ||
        !PtrOk(instList)) {
        LabWrite(expId,
                 "%s: TileDragCamera._instances unreadable", expId);
        return false;
    }
    int n = 0;
    void* items = ListItems(instList, &n);
    if (!items) {
        LabWrite(expId,
                 "%s: TileDragCamera._instances list "
                 "unreadable",
                 expId);
        return false;
    }
    LabWrite(expId, "%s: camera instances=%d surface=%dx%d", expId,
             n, sw, sh);
    bool have = false;
    bool bestSub = false;
    double bestScore = 0;
    for (int i = 0; i < n; ++i) {
        void* inst = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(inst)) continue;
        if (D.kTileDragCamera && !IsObjOf(inst, D.kTileDragCamera))
            continue;
        int layer = D.oTdcLayer >= 0 ? ReadInt(inst, D.oTdcLayer)
                                     : -999;
        float area[4] = {0, 0, 0, 0};
        if (D.oTdcArea >= 0)
            for (int k = 0; k < 4; ++k)
                area[k] = DragReadFloat(inst, D.oTdcArea + 4 * k);
        void* cam = D.oTdcCam >= 0 ? ReadPtr(inst, D.oTdcCam)
                                   : nullptr;
        bool camOk = PtrOk(cam) && D.kCamera &&
                     Api().object_get_class &&
                     Api().ClassIsOrDerives(
                         Api().object_get_class(cam), D.kCamera);
        if (!camOk) {
            LabWrite(expId,
                     "%s: camera cand layer=%d "
                     "area=(%.3f,%.3f,%.3f,%.3f) cam=INVALID",
                     expId, layer, area[0], area[1], area[2],
                     area[3]);
            continue;
        }
        float s0[3] = {0, 0, 0}, sC[3] = {0, 0, 0}, sL[3] = {0, 0, 0};
        bool p0 = DragProject(cam, pos[idx0 * 3], pos[idx0 * 3 + 1],
                              pos[idx0 * 3 + 2], s0[0], s0[1], s0[2]);
        bool pC = DragProject(cam, pos[idxC * 3], pos[idxC * 3 + 1],
                              pos[idxC * 3 + 2], sC[0], sC[1], sC[2]);
        bool pL = DragProject(cam, pos[idxL * 3], pos[idxL * 3 + 1],
                              pos[idxL * 3 + 2], sL[0], sL[1], sL[2]);
        bool pass = p0 && pC && pL && s0[2] > 0 && sC[2] > 0 &&
                    sL[2] > 0 && sC[0] >= 0.30f * sw &&
                    sC[0] <= 0.70f * sw && sC[1] >= 0.25f * sh &&
                    sC[1] <= 0.65f * sh && s0[0] < sC[0] &&
                    sC[0] < sL[0] && s0[1] > sC[1] && sC[1] > sL[1];
        bool sub = (double)area[2] * (double)area[3] < 0.999;
        double dx = sC[0] - 0.5 * sw, dy = sC[1] - 0.40 * sh;
        double score = dx * dx + dy * dy;
        LabWrite(expId,
                 "%s: camera cand layer=%d "
                 "area=(%.3f,%.3f,%.3f,%.3f) "
                 "centre=(%.1f,%.1f,%.2f) pass=%d subrect=%d",
                 expId, layer, area[0], area[1], area[2], area[3],
                 sC[0], sC[1], sC[2], pass ? 1 : 0, sub ? 1 : 0);
        if (!pass) continue;
        bool better = !have || (sub && !bestSub) ||
                      (sub == bestSub && score < bestScore);
        if (better) {
            have = true;
            bestSub = sub;
            bestScore = score;
            out.cam = cam;
            out.layer = layer;
            for (int k = 0; k < 4; ++k) out.area[k] = area[k];
            out.subrect = sub;
        }
    }
    if (have)
        LabWrite(expId, "%s: camera chosen layer=%d subrect=%d",
                 expId, out.layer, out.subrect ? 1 : 0);
    return have;
}

// Component.get_transform -> Transform.get_position, both
// read-only invocations through the resolver.
static bool DragWorldPosOf(void* comp, float& x, float& y,
                           float& z) {
    DragShared& D = g_drag;
    if (!PtrOk(comp) || !D.mGetTransform || !D.mGetPosition ||
        !Api().object_unbox)
        return false;
    void* tr = Api().Invoke(D.mGetTransform, comp, nullptr);
    if (!PtrOk(tr)) return false;
    void* boxed = Api().Invoke(D.mGetPosition, tr, nullptr);
    if (!boxed) return false;
    void* raw = Api().object_unbox(boxed);
    if (!raw) return false;
    float out[3] = {0, 0, 0};
    std::memcpy(out, raw, sizeof(out));
    x = out[0];
    y = out[1];
    z = out[2];
    return true;
}

// ---- rack routes (4.7.33) ----
// Rack tile 0's drop target via two field chains grounded in
// dump.cs (verified 2026-11-30). Both routes are pure field
// reads — no scene enumeration, no invocation until the single
// get_transform/get_position pair on the picked target.
//
//   ROUTE 1: TileDropManager (Scrabble.Client.Modules.Board)
//     static _instance @0x0 -> _rackDropTargets @0x18
//     (List<TileDropTarget>, RACK-only by construction).
//   ROUTE 2: SingletonEvent<ScrabbleBoardStateEvent> static
//     _instance @0x0 (inflated via the resolver's generics,
//     the ServiceContainer pattern) ->
//     <BoardManager>k__BackingField @0x18 ->
//     BaseBoardManager.<ScrabbleBoardVm>k__BackingField @0x88
//     -> ScrabbleBoardVM._boardRackTileDropTargets @0x140
//     (TileDropTarget[]); if that array is absent/empty, the
//     route falls back to _rackGrid @0x80 ->
//     GridLayout3D._dropTargets @0x40 (List<TileDropTarget>).
//
//   TileDropTarget fields (dump): targetIndex @0x20,
//   targetType @0x24 (TileLayer; RACK == 1).
//
// One walk collects every hop's value (the rackprobe report)
// plus the candidate list in route order — route 1 first,
// route 2's array before route 2's grid — so the pure pick
// (lab::PickDropTargetByIndex, wantIndex 0) yields the route
// precedence both consumers want.

struct RackCandSet {
    std::vector<lab::DropTargetCand> cands;
    std::vector<void*> elems;   // parallel to cands
    std::vector<int> routes;    // parallel: 1 | 2
};

struct RackWalk {
    void* r1Instance = nullptr;
    int r1Count = -1;  // _rackDropTargets list size
    void* r2Event = nullptr;
    void* r2Manager = nullptr;
    std::string r2ManagerClass;
    void* r2Vm = nullptr;
    int r2ArrayLen = -1;   // _boardRackTileDropTargets length
    int r2GridCount = -1;  // _rackGrid._dropTargets list size
    RackCandSet set;
};

// Appends every TileDropTarget in one items array (a List's
// backing array or a raw TileDropTarget[]) to the walk's
// candidate set, tagged with its route.
static void RackScanItems(RackWalk& W, void* items, int n,
                          int route) {
    DragShared& D = g_drag;
    if (!items || n <= 0) return;
    if (n > 1024) n = 1024;
    for (int i = 0; i < n; ++i) {
        void* t = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(t)) continue;
        if (D.kDropTarget && Api().object_get_class &&
            !Api().ClassIsOrDerives(Api().object_get_class(t),
                                    D.kDropTarget))
            continue;
        lab::DropTargetCand c;
        c.type = D.oDtType >= 0 ? ReadInt(t, D.oDtType) : -999;
        c.index = D.oDtIndex >= 0 ? ReadInt(t, D.oDtIndex) : -999;
        W.set.cands.push_back(c);
        W.set.elems.push_back(t);
        W.set.routes.push_back(route);
    }
}

static void RackWalkRoutes(RackWalk& W) {
    DragShared& D = g_drag;
    // Route 1: TileDropManager._instance -> _rackDropTargets.
    void* inst = nullptr;
    if (D.kTileDropManager)
        Api().StaticFieldValue(D.kTileDropManager, "_instance",
                               &inst);
    W.r1Instance = PtrOk(inst) ? inst : nullptr;
    if (W.r1Instance) {
        void* list = D.oTdmRackTargets >= 0
                         ? ReadPtr(W.r1Instance, D.oTdmRackTargets)
                         : nullptr;
        if (PtrOk(list)) {
            int n = 0;
            void* items = ListItems(list, &n);
            if (items) {
                W.r1Count = n;
                RackScanItems(W, items, n, 1);
            }
        }
    }
    // Route 2: SingletonEvent<ScrabbleBoardStateEvent> ->
    // BoardManager -> ScrabbleBoardVm -> rack targets.
    void* closed = nullptr;
    if (D.kSingletonEventDef && D.kBoardStateEvent)
        closed = Api().InflateGenericClass(
            D.kSingletonEventDef, D.kBoardStateEvent,
            "rackroute SingletonEvent<ScrabbleBoardStateEvent>");
    void* evt = nullptr;
    if (closed) Api().StaticFieldValue(closed, "_instance", &evt);
    W.r2Event = PtrOk(evt) ? evt : nullptr;
    if (!W.r2Event) return;
    void* mgr = D.oEventBoardManager >= 0
                    ? ReadPtr(W.r2Event, D.oEventBoardManager)
                    : nullptr;
    W.r2Manager = PtrOk(mgr) ? mgr : nullptr;
    if (!W.r2Manager) return;
    W.r2ManagerClass = Api().ObjClassFullName(W.r2Manager);
    void* vm = D.oMgrBoardVm >= 0 ? ReadPtr(W.r2Manager, D.oMgrBoardVm)
                                  : nullptr;
    W.r2Vm = PtrOk(vm) ? vm : nullptr;
    if (!W.r2Vm) return;
    void* arr = D.oVmDropArr >= 0 ? ReadPtr(W.r2Vm, D.oVmDropArr)
                                  : nullptr;
    if (PtrOk(arr) && IsArrayObj(arr)) {
        int n = (int)ArrayLen(arr);
        W.r2ArrayLen = n;
        if (n > 0) RackScanItems(W, arr, n, 2);
    }
    void* grid = D.oVmRackGrid >= 0 ? ReadPtr(W.r2Vm, D.oVmRackGrid)
                                    : nullptr;
    void* targets = PtrOk(grid) && D.oGridTargets >= 0
                        ? ReadPtr(grid, D.oGridTargets)
                        : nullptr;
    if (PtrOk(targets)) {
        int n = 0;
        void* items = ListItems(targets, &n);
        if (items) {
            W.r2GridCount = n;
            RackScanItems(W, items, n, 2);
        }
    }
}

// Why a route produced no usable candidate, for abort lines:
// the first hop that failed, or the candidate-level outcome
// the caller recorded.
static std::string RackRouteFail(const RackWalk& W, int route,
                                 const std::string& candFail) {
    if (route == 1) {
        if (!W.r1Instance) return "TileDropManager._instance null";
        if (W.r1Count < 0) return "_rackDropTargets unreadable";
    } else {
        if (!W.r2Event) return "SingletonEvent instance null";
        if (!W.r2Manager) return "BoardManager null";
        if (!W.r2Vm) return "ScrabbleBoardVm null";
        if (W.r2ArrayLen < 0 && W.r2GridCount < 0)
            return "rack target array and grid list unreadable";
    }
    return candFail.empty() ? "no targetIndex 0 candidate"
                            : candFail;
}

// Cross-check data: the board's TileModels by layer (RACK=1),
// with the first rack model's index + letter. TileModel has no
// live position — this is bookkeeping only, never geometry.
static void DragLogRackModels(void* bm) {
    DragShared& D = g_drag;
    void* tiles = D.oBmTiles >= 0 ? ReadPtr(bm, D.oBmTiles)
                                  : nullptr;
    int n = 0;
    void* items = PtrOk(tiles) ? ListItems(tiles, &n) : nullptr;
    if (!items) {
        LabWrite("dragtest",
                 "dragtest: board tile models unreadable");
        return;
    }
    int rack = 0, board = 0, other = 0;
    std::string first;
    for (int i = 0; i < n; ++i) {
        void* tm = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(tm)) continue;
        if (D.kTileModel && Api().object_get_class &&
            !Api().ClassIsOrDerives(Api().object_get_class(tm),
                                    D.kTileModel))
            continue;
        int layer = D.oTmLayer >= 0 ? ReadInt(tm, D.oTmLayer)
                                    : -999;
        if (layer == 1) {
            ++rack;
            if (first.empty()) {
                int idx = D.oTmIndex >= 0 ? ReadInt(tm, D.oTmIndex)
                                          : -999;
                void* cs = D.oTmContent >= 0
                               ? ReadPtr(tm, D.oTmContent)
                               : nullptr;
                std::string letter = cs ? Api().ReadString(cs)
                                        : "";
                char buf[128];
                std::snprintf(buf, sizeof(buf),
                              " firstRack(index=%d letter='%s')",
                              idx, letter.c_str());
                first = buf;
            }
        } else if (layer == 2) {
            ++board;
        } else {
            ++other;
        }
    }
    LabWrite("dragtest",
             "dragtest: board tile models total=%d rack=%d "
             "board=%d other=%d%s",
             n, rack, board, other, first.c_str());
}

struct DragPoints {
    bool ok = false;
    std::string fail;
    float rackW[3] = {0, 0, 0};
    double rackPx = 0, rackPy = 0;
    std::string rackSrcRoute;  // "route1" | "route2"
    float sqW[3] = {0, 0, 0};
    double sqPx = 0, sqPy = 0;
};

static DragPoints DragComputePoints(const DragSnap& S,
                                    int targetIdx) {
    DragPoints P;
    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
    if (sw <= 0 || sh <= 0) {
        P.fail = "surface size unknown";
        return P;
    }
    std::vector<float> pos;
    std::vector<char> okf;
    std::string src;
    if (!DragCollectPositions(S.svc, S.W * S.H, pos, okf, src,
                              "dragtest")) {
        P.fail = "square positions unreadable (chosen dictionary "
                 "empty)";
        return P;
    }
    LabWrite("dragtest",
             "dragtest: square positions src=%s (target idx=%d "
             "ok=%d)",
             src.c_str(), targetIdx,
             (targetIdx >= 0 && targetIdx < S.W * S.H)
                 ? (int)okf[targetIdx]
                 : 0);
    if (targetIdx < 0 || targetIdx >= S.W * S.H ||
        !okf[targetIdx]) {
        P.fail = "target square has no live SquareModel position";
        return P;
    }
    DragCamPick pick;
    if (!DragPickCamera(pos, okf, S.W, S.H, pick, "dragtest")) {
        P.fail = "no TileDragCamera instance passed the "
                 "selection checks";
        return P;
    }
    float sx, sy, sz;
    if (!DragProject(pick.cam, pos[targetIdx * 3],
                     pos[targetIdx * 3 + 1], pos[targetIdx * 3 + 2],
                     sx, sy, sz) ||
        sz <= 0) {
        P.fail = "target square projection failed";
        return P;
    }
    P.sqW[0] = pos[targetIdx * 3];
    P.sqW[1] = pos[targetIdx * 3 + 1];
    P.sqW[2] = pos[targetIdx * 3 + 2];
    P.sqPx = sx;
    P.sqPy = sh - sy;
    auto onScreen = [&](double px, double py) {
        return px >= 0 && px < sw && py >= 0 && py < sh;
    };
    // Rack point (4.7.33): one walk of the two field-chain
    // routes collects the targetIndex-0 candidates in route
    // order (route 1 first). A candidate counts only when its
    // world position reads AND projects in front of the
    // camera and on-screen; an unusable candidate advances
    // the pure pick to the next one, so route 2 is tried
    // exactly when route 1 yields nothing usable.
    RackWalk W;
    RackWalkRoutes(W);
    std::string candFail[3];
    bool rackOk = false;
    int start = 0;
    for (;;) {
        int pi = lab::PickDropTargetByIndex(
            W.set.cands.data(), (int)W.set.cands.size(), 0, start);
        if (pi < 0) break;
        int route = W.set.routes[(size_t)pi];
        float wx = 0, wy = 0, wz = 0;
        if (!DragWorldPosOf(W.set.elems[(size_t)pi], wx, wy, wz)) {
            candFail[route] = "world position unreadable on the "
                              "targetIndex 0 candidate";
            start = pi + 1;
            continue;
        }
        float px = 0, py = 0, pz = 0;
        if (!DragProject(pick.cam, wx, wy, wz, px, py, pz) ||
            pz <= 0) {
            candFail[route] = "projection failed";
            start = pi + 1;
            continue;
        }
        double mpx = px, mpy = sh - py;
        if (!onScreen(mpx, mpy)) {
            candFail[route] = "projects off-screen";
            start = pi + 1;
            continue;
        }
        P.rackW[0] = wx;
        P.rackW[1] = wy;
        P.rackW[2] = wz;
        P.rackPx = mpx;
        P.rackPy = mpy;
        P.rackSrcRoute = route == 1 ? "route1" : "route2";
        rackOk = true;
        break;
    }
    if (!rackOk) {
        P.fail = "rack point: route1 failed (" +
                 RackRouteFail(W, 1, candFail[1]) +
                 "); route2 failed (" +
                 RackRouteFail(W, 2, candFail[2]) + ")";
        return P;
    }
    if (!onScreen(P.sqPx, P.sqPy)) {
        P.fail = "target point projects off-screen";
        return P;
    }
    P.ok = true;
    return P;
}

// ---- dragtest state machine ----

struct DragState {
    int gen = -1;
    const void* sessionParcel = nullptr;
    std::string lastWhy;
    lab::DwellGate dwell;
    bool firePending = false;
    int64_t fireDueMs = 0;
    std::string fireSig;
    int stage = 0;  // 0 dwell/fire, 1 tap fired (obs due),
                    // 2 drag fired (verdict due), 3 done
    int64_t stageDueMs = 0;
    // Fire context captured at BEFORE.
    void* svc = nullptr;
    void* bm = nullptr;
    void* parcel = nullptr;
    int W = 0, H = 0;
    int targetIdx = -1;
    std::string dragLetter;
    double rackPx = 0, rackPy = 0, sqPx = 0, sqPy = 0;
    int submitBefore = -1, actionsBefore = -1;
    int tapDownRet = 0, tapUpRet = 0;
};
static DragState g_dragState;


// ---- rackprobe (4.7.33) ----
// Log-only liveness probe for the two field-chain rack routes
// (see the rack-routes section above). It NEVER fires input
// and invokes nothing outside the one bracketed
// get_transform/get_position hop on the picked target (plus
// the projection machinery the camera selection already
// uses). Purpose: prove from device data whether route 1
// (TileDropManager) and route 2 (ScrabbleBoardStateEvent ->
// BoardManager -> VM) are alive in a real placement game, and
// whether the picked rack target's world position projects
// on-screen — before dragtest depends on either route.
//
// Detection is dragtest's verbatim (DragSnapshot: placement
// game, local player's turn, readable rack/board) with the
// same ~3 s dwell on the settled board signature. Once per
// arm it logs, in order: route 1's instance + list contents,
// route 2's hop values, the bracketed getpos hop on the pick
// (route 1's targetIndex 0 preferred, else route 2's), the
// projected pixel, and a screenshot via the SettleGate path.
// Every LabWrite opens/closes the file, so each line is on
// disk before the next step runs — a crash in the getpos hop
// still leaves all liveness data behind.

struct RackProbeState {
    int gen = -1;
    bool done = false;
    std::string lastWhy;
    const void* sessionParcel = nullptr;
    lab::DwellGate dwell;
};
static RackProbeState g_rackProbeState;

static void RackProbeRun(const DragSnap& S) {
    RackWalk W;
    RackWalkRoutes(W);
    // (a) + (b): route 1 instance and its rack list contents.
    LabWrite("rackprobe", "rackprobe: route1 instance=%p",
             W.r1Instance);
    if (W.r1Instance) {
        LabWrite("rackprobe",
                 "rackprobe: route1 rackDropTargets count=%d",
                 W.r1Count);
        for (size_t i = 0; i < W.set.cands.size(); ++i) {
            if (W.set.routes[i] != 1) break;
            LabWrite("rackprobe",
                     "rackprobe: route1 target index=%d type=%d",
                     W.set.cands[i].index, W.set.cands[i].type);
        }
    }
    // (c): route 2 hop values.
    LabWrite("rackprobe",
             "rackprobe: route2 eventInstance=%p boardManager=%p "
             "managerClass=%s vm=%p rackTargetsLen=%d "
             "gridTargets=%d",
             W.r2Event, W.r2Manager,
             W.r2ManagerClass.empty() ? "<none>"
                                      : W.r2ManagerClass.c_str(),
             W.r2Vm, W.r2ArrayLen, W.r2GridCount);
    // (d): the bracketed getpos hop on the pick, then the
    // projection through the proven camera selection.
    int pick = lab::PickDropTargetByIndex(
        W.set.cands.data(), (int)W.set.cands.size(), 0, 0);
    if (pick < 0) {
        LabWrite("rackprobe",
                 "rackprobe: no rack target on either route");
    } else {
        int route = W.set.routes[(size_t)pick];
        LabWrite("rackprobe", "rackprobe: getpos begin src=route%d",
                 route);
        float x = 0, y = 0, z = 0;
        bool wok = DragWorldPosOf(W.set.elems[(size_t)pick], x, y,
                                  z);
        if (!wok) {
            LabWrite("rackprobe",
                     "rackprobe: getpos end world=UNREADABLE");
            LabWrite("rackprobe",
                     "rackprobe: pixel=SKIPPED (world position "
                     "unreadable)");
        } else {
            LabWrite("rackprobe",
                     "rackprobe: getpos end "
                     "world=(%.2f,%.2f,%.2f)",
                     x, y, z);
            int sw = g_surfaceW.load(), sh = g_surfaceH.load();
            std::vector<float> pos;
            std::vector<char> okf;
            std::string src;
            DragCamPick cp;
            bool haveCam =
                DragCollectPositions(S.svc, S.W * S.H, pos, okf,
                                     src, "rackprobe") &&
                DragPickCamera(pos, okf, S.W, S.H, cp, "rackprobe");
            float sx = 0, sy = 0, sz = 0;
            if (haveCam &&
                DragProject(cp.cam, x, y, z, sx, sy, sz)) {
                double px = sx, py = sh - sy;
                int on = (sz > 0 && px >= 0 && px < sw && py >= 0 &&
                          py < sh)
                             ? 1
                             : 0;
                LabWrite("rackprobe",
                         "rackprobe: pixel=(%.1f,%.1f) "
                         "surface=%dx%d onscreen=%d",
                         px, py, sw, sh, on);
            } else {
                LabWrite("rackprobe",
                         "rackprobe: pixel=SKIPPED (camera or "
                         "projection unavailable)");
            }
        }
    }
    // (e): one screenshot through the SettleGate capture path.
    LabShotRequest("rackprobe", S.parcel, "rackprobe|" + S.sig);
}


// ---- worddrag (4.7.35) ----
// Brandon's direction (2026-11-30): Word Drop is a timed
// 90-second game whose gesture is a drag across adjacent
// tiles; the drag must be as FAST as possible while staying
// ACCURATE. The placement recipe (≈50 ms steps + a 250 ms
// hold for ONE tile) is far too slow for multi-tile paths, so
// this experiment finds the speed floor empirically: one arm
// fires ONE path drag — the game's own hinter top word — at
// the cadence the config's "ms" field sets (default 100 ms),
// and the verdict reads the committed result back from the
// player parcel. Re-arm at other cadences to map the floor.
//
// Detection reuses the worddrop machinery verbatim (net
// service -> _gameModule @0x60, header GameType == WORD_FIND
// (8), minigame not ended). The word is the hinter chain's
// best: the chain hangs off WordFindBoardScanner
// ._lowerBestWordsScore and ascends via betterWord, so the
// LAST node is the top word (device logs show scores rising
// monotonically along the chain).
//
// GEOMETRY — no live transform exists for WordFind tiles
// (WordFindTileModel is pure data; the tile VMs are
// MonoBehaviours unreachable from any service), so tile
// centres come from the fixed affine grid in lab_core.hpp,
// measured from 13 device screenshots of the worddrop round
// (fit residuals <= ~2 px on a ~181 px pitch, per-cell
// stability <= 3.5 px across boards). The full 49-entry
// index->pixel table and the mapping parameters are logged
// before firing; if any path pixel lands off-screen the arm
// ABORTS unfired — no pixel is ever guessed.

struct WdDragSnap {
    bool live = false;
    std::string why;
    void* module = nullptr;
    std::string boardSig;  // per-cell letter/type, dwell key part
    std::string boardStr;  // 49 first-letters ('.' = empty)
    int totalScore = -1;
    int wordsTotal = -1;
    std::vector<std::string> words;
    bool topOk = false;
    std::string topWord;
    int topScore = -1;
    std::vector<int> topIdx;
    int chainLen = 0;
};

static std::string WdDragKey(const WdDragSnap& S) {
    std::string key = S.boardSig + "|" + S.topWord + "|";
    for (int i : S.topIdx) {
        key += std::to_string(i);
        key += ",";
    }
    key += "|" + std::to_string(S.wordsTotal);
    return key;
}

static WdDragSnap WordDragSnapshot() {
    WdDragSnap S;
    auto& P = g_wd;
    WdResolveClasses();
    LabResolveShared();
    Core& R = CoreRef();
    void* netSvc = WdNetService();
    if (!netSvc) {
        S.why = "no WordFind networking service";
        return S;
    }
    void* module = ReadPtr(netSvc, P.oNetModule);
    if (PtrOk(module) && P.kModule && Api().object_get_class &&
        !Api().ClassIsOrDerives(Api().object_get_class(module),
                                P.kModule))
        module = nullptr;
    if (!PtrOk(module)) {
        S.why = "no game module";
        return S;
    }
    S.module = module;
    void* mini = ReadPtr(netSvc, P.oNetMini);
    if (PtrOk(mini) && ReadBool(mini, P.oMiniEnded)) {
        S.why = "game ended";
        return S;
    }
    void* header = ReadPtr(module, P.oModHeader);
    if (!PtrOk(header) ||
        (R.kGameHeader && !IsObjOf(header, R.kGameHeader))) {
        S.why = "header unreadable";
        return S;
    }
    bool typeHas = *(const unsigned char*)((const char*)header +
                                           g_shared.oHdrType) != 0;
    int typeVal = ReadInt(header, g_shared.oHdrType + 4);
    if (!typeHas || typeVal != 8) {
        S.why = "header gameType is not WORD_FIND (8)";
        return S;
    }
    void* ps = WdPlayerState(module);
    if (!ps) {
        S.why = "player state unreadable";
        return S;
    }
    S.totalScore = ReadInt(ps, P.oPsScore);
    void* wordsObj = ReadPtr(ps, P.oPsWords);
    if (PtrOk(wordsObj))
        ReadStringsColl(wordsObj, S.words, 512, &S.wordsTotal,
                        P.wordsSetLayout);
    void* coll = ReadPtr(ps, P.oPsTiles);
    void* tilesArr = PtrOk(coll) ? ReadPtr(coll, P.oCollTiles)
                                 : nullptr;
    if (!PtrOk(coll) || !PtrOk(tilesArr) || !IsArrayObj(tilesArr)) {
        S.why = "board unreadable";
        return S;
    }
    uint32_t tileCount = ArrayLen(tilesArr);
    int lim = tileCount < 49 ? (int)tileCount : 49;
    for (int i = 0; i < lim; ++i) {
        void* tile = ArrayElemPtr(tilesArr, (uint32_t)i);
        std::string letter;
        int type = -999;
        if (PtrOk(tile)) {
            letter = WdTileLetter(tile);
            type = ReadInt(tile, P.oPtType);
        }
        S.boardStr += letter.empty() ? "." : letter.substr(0, 1);
        S.boardSig += letter;
        S.boardSig += "/";
        S.boardSig += std::to_string(type);
        S.boardSig += ";";
    }
    // Hinter chain: ascend betterWord from the lower bound;
    // the last readable node is the top word.
    void* scanner = ReadPtr(module, P.oModScanner);
    if (!PtrOk(scanner) ||
        (P.kScanner && Api().object_get_class &&
         !Api().ClassIsOrDerives(Api().object_get_class(scanner),
                                 P.kScanner))) {
        S.why = "scanner unreadable";
        return S;
    }
    void* node = ReadPtr(scanner, P.oScanLower);
    std::vector<void*> visited;
    while (PtrOk(node) && visited.size() < 32) {
        bool seen = false;
        for (void* v : visited)
            if (v == node) { seen = true; break; }
        if (seen) break;
        visited.push_back(node);
        if (P.kTopWord && Api().object_get_class &&
            !Api().ClassIsOrDerives(Api().object_get_class(node),
                                    P.kTopWord))
            break;
        void* ws = ReadPtr(node, P.oTopWord);
        std::string w = ws ? Api().ReadString(ws) : "";
        int score = ReadInt(node, P.oTopScore);
        std::vector<int> idx;
        ReadIntListColl(ReadPtr(node, P.oTopIndices), idx, 49);
        ++S.chainLen;
        if (!w.empty() && idx.size() >= 2) {
            S.topOk = true;
            S.topWord = w;
            S.topScore = score;
            S.topIdx = idx;
        }
        node = ReadPtr(node, P.oTopBetter);
    }
    if (!S.topOk) {
        S.why = "no hinter top word";
        return S;
    }
    S.live = true;
    return S;
}

struct WordDragFireResult {
    bool built = false;
    bool midFail = false;
    bool allRet = false;
    const char* fail = nullptr;
};

// The gesture: DOWN on the first tile's centre, one MOVE per
// following tile exactly on its centre, one extra settle MOVE
// repeating the final centre, UP on the final centre. One
// downTime; every event lands exactly one cadence after the
// previous (eventTime = downTime + k * cadence), with a real
// sleep of one cadence between injections — the spacing IS
// the variable under test. V2 construction and injection via
// the original nativeInjectEvent, exactly as dragtest. The
// log tag names the owning experiment's file (worddrag, or
// wffull for the 4.7.41 ladder, which reuses this gesture).
static WordDragFireResult WordDragFireGesture(const double* xy,
                                              int count,
                                              int cadenceMs,
                                              const char* tag) {
    WordDragFireResult R;
    DragJni J;
    if (!DragJniOpen(J)) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    int64_t t0 = TapUptimeMillis(J.env);
    float lastX = (float)xy[0], lastY = (float)xy[1];
    auto liftPointer = [&](int64_t t) {
        jobject up = DragBuildEvent(J, 1 /*ACTION_UP*/, lastX,
                                    lastY, 0.0f, t0, t);
        if (up) {
            TapInject(J.env, up);
            J.env->DeleteLocalRef(up);
        }
    };
    jobject down = DragBuildEvent(J, 0 /*ACTION_DOWN*/, lastX,
                                  lastY, 1.0f, t0, t0);
    if (!down) {
        R.fail = J.fail;
        DragJniClose(J);
        return R;
    }
    TapEventInfo info = TapEventReadback(J.env, J.me, down);
    LabWrite(tag,
             "%s: DOWN event source=%d device=%d "
             "toolType=%d downTime=%lld eventTime=%lld",
             tag, info.source, info.device, info.toolType,
             info.downTime, info.eventTime);
    bool all = TapInject(J.env, down);
    J.env->DeleteLocalRef(down);
    int64_t t = t0;
    // k = 1..count-1: the path tiles; k = count: the settle
    // MOVE repeating the final tile's centre.
    for (int k = 1; k <= count; ++k) {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(cadenceMs));
        t += cadenceMs;
        int ti = k < count ? k : count - 1;
        lastX = (float)xy[2 * ti];
        lastY = (float)xy[2 * ti + 1];
        jobject mv = DragBuildEvent(J, 2 /*ACTION_MOVE*/, lastX,
                                    lastY, 1.0f, t0, t);
        if (!mv) {
            liftPointer(t);
            R.fail = J.fail;
            R.midFail = true;
            DragJniClose(J);
            return R;
        }
        bool r = TapInject(J.env, mv);
        J.env->DeleteLocalRef(mv);
        all = all && r;
    }
    std::this_thread::sleep_for(
        std::chrono::milliseconds(cadenceMs));
    t += cadenceMs;
    jobject up = DragBuildEvent(J, 1 /*ACTION_UP*/, lastX, lastY,
                                0.0f, t0, t);
    if (!up) {
        R.fail = J.fail;
        R.midFail = true;
        DragJniClose(J);
        return R;
    }
    bool upRet = TapInject(J.env, up);
    J.env->DeleteLocalRef(up);
    R.allRet = all && upRet;
    R.built = true;
    DragJniClose(J);
    return R;
}

static bool WordDragWordsEqual(const std::string& a,
                               const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (DragFold(a[i]) != DragFold(b[i])) return false;
    return true;
}

struct WordDragState {
    int gen = -1;
    int stage = 0;  // 0 dwell/fire, 1 fired (verdict due), 2 done
    int64_t stageDueMs = 0;
    bool cadenceLogged = false;
    std::string lastWhy;
    lab::DwellGate dwell;
    const void* liveModule = nullptr;
    int64_t firstLiveMs = -1;
    // Fire context captured at BEFORE.
    void* module = nullptr;
    std::string word;
    int wordsBefore = -1, scoreBefore = -1;
    std::vector<std::string> wordsBeforeList;
};
static WordDragState g_wordDragState;


// ---- wfprobe (4.7.36; v2 in 4.7.37; v3 in 4.7.38;
//      diagnostic in 4.7.39; v3.1 in 4.7.40) ----
// Log-only probe: find WordFind tile positions from the
// game's own runtime data. Brandon rejected worddrag's
// screenshot-fitted grid ("Find the positions properly, not
// just use screenshots"), so this probe walks the game's
// scene registry instead. The chain (all offsets verified in
// dump.cs 2026-11-30):
//
//   ScrabbleNavigationService (Scrabble.Client.Navigation
//     .Services, a BaseService found by the shared registry
//     walk) -> _loadedScenes @0x38
//     (Dictionary<AssetConfig, IGameScene>)
//     -> the WordFindVM value (Scrabble.Client.WordFind)
//     -> _boardVM @0x58 (WordFindBoardVM) and
//        _selectedVM @0x60 (WordFindSelectedVM)
//     -> WordFindSelectedVM._cam @0x150 (the game's drag
//        camera)
//
// Round 1 (4.7.36, device 2026-11-30) proved that whole
// chain live, but the board VM's inherited ViewModel
// ._rectTransform @0x30 field read UNREADABLE — and v1's
// ordering then skipped its bracketed get_childCount, so
// the traversal question stayed open. V2 therefore:
//   - logs the raw _rectTransform field value as a datum
//     (no dereference judgement);
//   - takes the LIVE transform route instead:
//     Component.get_transform on the board VM (the proven
//     rackprobe invocation family), class-checks the
//     result (RectTransform vs Transform is itself a
//     datum), reads Transform.get_position, and treats
//     the transform AS the RectTransform for
//     GetWorldCorners (product-proven pinned scratch
//     invocation);
//   - runs TWO independently bracketed get_childCount
//     hops — one on the board VM's transform, one on the
//     scene VM's transform — regardless of how the rect
//     steps came out.
//
// Beyond BoardVM there are NO managed fields to the tile
// VMs — reaching them needs a Transform hierarchy descent,
// i.e. scene-graph traversal, the class of call that
// crashed as FindObjectsOfType in 4.7.31. V2's bracketed
// childCount hops survived on device for both transforms,
// so v3 (4.7.38) performs the descent itself, bounded and
// bracketed:
//   - iterative walk with an explicit stack from the board
//     VM's transform; the bounds (max depth 6, max 512
//     nodes) are the host-tested lab::WfWalkBudget;
//   - the two NEW invocation types — Transform.GetChild
//     and Component.GetComponent(WordFindTileVM) — are each
//     bracketed by flushed log lines around their FIRST
//     call only, so a crash in either names itself;
//   - per tile VM: identity via ViewModel<T>.Model ->
//     WordFindTileContainerModel.TileModel @0x18 ->
//     WordFindTileModel Index/Column/Row; the rect is the
//     tile's own _tileColliderRectTransform @0x148 (the
//     hitbox rect the game's drag raycast uses), falling
//     back to the inherited _rectTransform @0x30, then
//     _visualTile @0xF8; the centre is projected through
//     WordFindSelectedVM._cam (the game's drag camera) via
//     Camera.WorldToScreenPoint.
// Every LabWrite opens/closes the file, so each line is on
// disk before the next step runs — a crash mid-descent
// still leaves the whole walk behind.
//
// Detection is the worddrop/worddrag detection verbatim
// (WdNetService -> _gameModule, minigame not ended, header
// GameType == WORD_FIND (8)) PLUS a tiles-present gate
// (v3: the worddrop board read must see at least one
// non-empty tile letter — Brandon noted the v2 screenshot
// fired before the tiles dropped in). V3.1 (4.7.40)
// replaces the plain ~2 s dwell with a board-settle gate:
// the board's letter signature (the 49 PremiumTile letters
// in order, from the same snapshot board read) must stay
// unchanged for >= 3 s (lab::StableSigGate) — the v3 crash
// is intermittent and consistent with firing during the
// board's spawn/settle animation, and the 4.7.39
// diagnostic ran the whole probe clean on a settled
// board. One fire per arm; it NEVER fires input.

struct WfState {
    bool classesDone = false;
    void* kNavSvc = nullptr, *kINavSvc = nullptr;
    void* kWordFindVM = nullptr, *kSelectedVM = nullptr,
        *kBoardVM = nullptr;
    void* kAssetConfig = nullptr, *kViewModel = nullptr;
    void* kRectTransform = nullptr, *kVector3 = nullptr;
    void* kComponent = nullptr, *kTransform = nullptr;
    // v3 (descent): the tile VM class, its container model
    // class, and the Camera class for WorldToScreenPoint.
    void* kTileVM = nullptr, *kTileContainerModel = nullptr,
        *kCamera = nullptr;
    int oLoadedScenes = -1, oBoardVM = -1, oSelectedVM = -1,
        oCam = -1, oVmRect = -1, oAssetName = -1;
    // v3: ViewModel<T>.<Model>k__BackingField (name-resolved
    // on the tile VM class; the dump prints 0x0 for generic
    // fields — the layout-computed fallback is 0x60: the
    // non-generic ViewModel fields end at 0x58 and the tile
    // VM's own fields start at 0x78), the non-generic
    // ViewModel._modelObject @0x28 as a secondary route to
    // the same model, the container's TileModel @0x18, and
    // the tile VM's rect fields @0x148 / @0xF8.
    int oVmModel = -1, oModelObject = -1, oContainerTile = -1,
        oTileColliderRect = -1, oTileVisual = -1;
    void* mGetWorldCorners = nullptr, *mGetTransform = nullptr,
        *mGetChildCount = nullptr, *mGetPosition = nullptr;
    // v3: Transform.GetChild, Component.GetComponent, and
    // Camera.WorldToScreenPoint; plus the cached managed
    // Type object for WordFindTileVM (ClassTypeObject).
    void* mGetChild = nullptr, *mGetComponent = nullptr,
        *mWorldToScreen = nullptr;
    void* tileTypeObj = nullptr;
    SvcSlot navSlot;
    // GetWorldCorners scratch: a Vector3[4] rooted by a
    // PINNED gchandle (the product pattern).
    bool cornersTried = false, cornersOk = false;
    void* cornersArr = nullptr;
    uint32_t cornersHandle = 0;
};
static WfState g_wf;

static void WfResolveClasses() {
    if (g_wf.classesDone) return;
    auto& api = Api();
    auto& P = g_wf;
    P.kNavSvc = api.FindClassInAnyImage(
        "Scrabble.Client.Navigation.Services",
        "ScrabbleNavigationService");
    P.kINavSvc = api.FindClassInAnyImage("Scrabble.Client.Navigation",
                                        "INavigationService");
    P.kWordFindVM = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                            "WordFindVM");
    P.kSelectedVM = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                            "WordFindSelectedVM");
    P.kBoardVM = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                         "WordFindBoardVM");
    P.kAssetConfig = api.FindClassInAnyImage("PierPlay.Client.Asset",
                                             "AssetConfig");
    P.kViewModel = api.FindClassInAnyImage("PierPlay.Mvvm",
                                           "ViewModel");
    P.kRectTransform = api.FindClassInAnyImage("UnityEngine",
                                               "RectTransform");
    P.kVector3 = api.FindClassInAnyImage("UnityEngine", "Vector3");
    P.kComponent = api.FindClassInAnyImage("UnityEngine",
                                           "Component");
    P.kTransform = api.FindClassInAnyImage("UnityEngine",
                                           "Transform");
    P.kTileVM = api.FindClassInAnyImage("Scrabble.Client.WordFind",
                                        "WordFindTileVM");
    P.kTileContainerModel = api.FindClassInAnyImage(
        "Scrabble.Client.WordFind", "WordFindTileContainerModel");
    P.kCamera = api.FindClassInAnyImage("UnityEngine", "Camera");
    P.oLoadedScenes = LabOff(P.kNavSvc, "_loadedScenes", 0x38,
                             "ScrabbleNavigationService._loadedScenes");
    P.oBoardVM = LabOff(P.kWordFindVM, "_boardVM", 0x58,
                        "WordFindVM._boardVM");
    P.oSelectedVM = LabOff(P.kWordFindVM, "_selectedVM", 0x60,
                           "WordFindVM._selectedVM");
    P.oCam = LabOff(P.kSelectedVM, "_cam", 0x150,
                    "WordFindSelectedVM._cam");
    P.oVmRect = LabOff(P.kViewModel, "_rectTransform", 0x30,
                       "ViewModel._rectTransform");
    P.oAssetName = LabOff(P.kAssetConfig, "assetName", 0x10,
                          "AssetConfig.assetName");
    P.oVmModel = LabOff(P.kTileVM, "<Model>k__BackingField", 0x60,
                        "ViewModel<T>.Model");
    P.oModelObject = LabOff(P.kViewModel, "_modelObject", 0x28,
                            "ViewModel._modelObject");
    P.oContainerTile = LabOff(P.kTileContainerModel,
                              "<TileModel>k__BackingField", 0x18,
                              "WordFindTileContainerModel.TileModel");
    P.oTileColliderRect = LabOff(P.kTileVM,
                                 "_tileColliderRectTransform", 0x148,
                                 "WordFindTileVM."
                                 "_tileColliderRectTransform");
    P.oTileVisual = LabOff(P.kTileVM, "_visualTile", 0xF8,
                           "WordFindTileVM._visualTile");
    if (P.kRectTransform)
        P.mGetWorldCorners = api.Method(P.kRectTransform,
                                        "GetWorldCorners", 1);
    if (P.kComponent) {
        P.mGetTransform = api.Method(P.kComponent, "get_transform",
                                     0);
        P.mGetComponent = api.Method(P.kComponent, "GetComponent",
                                     1);
    }
    if (P.kTransform) {
        P.mGetChildCount = api.Method(P.kTransform, "get_childCount",
                                      0);
        P.mGetPosition = api.Method(P.kTransform, "get_position",
                                    0);
        P.mGetChild = api.Method(P.kTransform, "GetChild", 1);
    }
    if (P.kCamera)
        P.mWorldToScreen = api.Method(P.kCamera,
                                      "WorldToScreenPoint", 1);
    if (P.kTileVM) P.tileTypeObj = api.ClassTypeObject(P.kTileVM);
    P.classesDone = true;
    LABLOGI("lab: wfprobe classes navSvc=%p iNavSvc=%p wfVM=%p "
            "selVM=%p boardVM=%p assetCfg=%p viewModel=%p gwc=%p "
            "gtf=%p gcc=%p gpos=%p",
            P.kNavSvc, P.kINavSvc, P.kWordFindVM, P.kSelectedVM,
            P.kBoardVM, P.kAssetConfig, P.kViewModel,
            P.mGetWorldCorners, P.mGetTransform, P.mGetChildCount,
            P.mGetPosition);
    LABLOGI("lab: wfprobe v3 classes tileVM=%p tileCont=%p "
            "camera=%p gchild=%p gcomp=%p w2s=%p tileType=%p "
            "oVmModel=0x%x oContTile=0x%x oCollRect=0x%x "
            "oVisual=0x%x",
            P.kTileVM, P.kTileContainerModel, P.kCamera,
            P.mGetChild, P.mGetComponent, P.mWorldToScreen,
            P.tileTypeObj, P.oVmModel, P.oContainerTile,
            P.oTileColliderRect, P.oTileVisual);
}

static void* WfNavService() {
    WfResolveClasses();
    auto& P = g_wf;
    auto classify = [&](void* obj) {
        auto& api = Api();
        if (!PtrOk(obj) || !api.object_get_class) return false;
        void* oc = api.object_get_class(obj);
        if (!oc) return false;
        if (P.kNavSvc && api.ClassIsOrDerives(oc, P.kNavSvc))
            return true;
        if (P.kINavSvc && api.class_is_assignable_from &&
            api.class_is_assignable_from(P.kINavSvc, oc))
            return true;
        return false;
    };
    void* args[2] = {P.kNavSvc, P.kINavSvc};
    const char* names[2] = {"ScrabbleNavigationService",
                            "INavigationService"};
    return HuntService(P.navSlot, classify, args, 2, names,
                       "ScrabbleNavigationService");
}

// GetWorldCorners scratch setup (product pattern): allocate
// the Vector3[4] once, root it with a PINNED gchandle, and
// read results via the gchandle target (falling back to the
// allocation pointer, which the pinned handle keeps alive).
using WfGwcFn = void (*)(void*, void*, const void*);

static bool WfSetupCorners(const char* tag) {
    auto& P = g_wf;
    // wfdiag checkpoints (4.7.39 diagnostic build): the
    // v3 crash sat somewhere inside the corners path, so
    // every sub-step here and in WfReadCorners logs a
    // flushed line as it completes. The log tag is the
    // calling experiment's (wfprobe, or wffull in 4.7.41 —
    // the checkpoints follow the run that owns them).
    if (P.cornersOk) {
        LabWrite(tag, "wfdiag: setup cached");
        return true;
    }
    LabWrite(tag, "wfdiag: setup begin");
    if (P.cornersTried) return false;
    P.cornersTried = true;
    auto& api = Api();
    if (!P.kRectTransform || !P.kVector3 || !P.mGetWorldCorners)
        return false;
    if (!api.array_new || !api.gchandle_new ||
        !api.gchandle_get_target)
        return false;
    void* arr = api.array_new(P.kVector3, 4);
    LabWrite(tag, "wfdiag: setup array=%p", arr);
    if (!PtrOk(arr)) return false;
    P.cornersHandle = api.gchandle_new(arr, true);
    LabWrite(tag, "wfdiag: setup handle=%u", P.cornersHandle);
    if (!P.cornersHandle) return false;
    P.cornersArr = arr;
    P.cornersOk = true;
    return true;
}

// Reads rect's four world corners (bottom-left, top-left,
// top-right, bottom-right) into out[8] as x,y pairs.
static bool WfReadCorners(void* rect, float out[8],
                          const char* tag) {
    auto& P = g_wf;
    LabWrite(tag, "wfdiag: corners enter rect=%p", rect);
    if (!WfSetupCorners(tag)) return false;
    if (!PtrOk(rect) || !Api().object_get_class || !P.kRectTransform)
        return false;
    LabWrite(tag, "wfdiag: classcheck begin");
    void* rc = Api().object_get_class(rect);
    bool classOk =
        rc && Api().ClassIsOrDerives(rc, P.kRectTransform);
    LabWrite(tag, "wfdiag: classcheck ok=%d", classOk ? 1 : 0);
    if (!classOk) return false;
    LabWrite(tag, "wfdiag: target begin");
    void* arr = Api().gchandle_get_target(P.cornersHandle);
    LabWrite(tag, "wfdiag: target arr=%p", arr);
    if (!PtrOk(arr)) arr = P.cornersArr;
    if (!PtrOk(arr)) return false;
    void* fn = *(void**)P.mGetWorldCorners;
    LabWrite(tag, "wfdiag: fn fn=%p", fn);
    if (!fn) return false;
    LabWrite(tag, "wfdiag: call begin");
    ((WfGwcFn)fn)(rect, arr, P.mGetWorldCorners);
    LabWrite(tag, "wfdiag: call end");
    uint32_t len = ArrayLen(arr);
    LabWrite(tag, "wfdiag: readback len=%d", (int)len);
    if (len != 4) return false;
    const char* base = (const char*)arr + 0x20;
    for (int i = 0; i < 4; ++i) {
        out[i * 2] = *(const float*)(base + (size_t)i * 12);
        out[i * 2 + 1] = *(const float*)(base + (size_t)i * 12 + 4);
    }
    return true;
}

struct WfSnap {
    bool live = false;
    bool tiles = false;
    std::string why;
    void* module = nullptr;
    // v3.1 (4.7.40): the board's letter signature — the
    // PremiumTile letters in board order ('.' for an empty
    // or unreadable slot), from the tiles-gate board read
    // below. The tick's settle gate watches this string.
    std::string boardSig;
};

// Detection: the worddrop/worddrag chain verbatim — net
// service -> _gameModule (class-checked), minigame not
// ended, header GameType == WORD_FIND (8).
static WfSnap WfSnapshot() {
    WfSnap S;
    auto& P = g_wd;
    WdResolveClasses();
    LabResolveShared();
    Core& R = CoreRef();
    void* netSvc = WdNetService();
    if (!netSvc) {
        S.why = "no WordFind networking service";
        return S;
    }
    void* module = ReadPtr(netSvc, P.oNetModule);
    if (PtrOk(module) && P.kModule && Api().object_get_class &&
        !Api().ClassIsOrDerives(Api().object_get_class(module),
                                P.kModule))
        module = nullptr;
    if (!PtrOk(module)) {
        S.why = "no game module";
        return S;
    }
    S.module = module;
    void* mini = ReadPtr(netSvc, P.oNetMini);
    if (PtrOk(mini) && ReadBool(mini, P.oMiniEnded)) {
        S.why = "game ended";
        return S;
    }
    void* header = ReadPtr(module, P.oModHeader);
    if (!PtrOk(header) ||
        (R.kGameHeader && !IsObjOf(header, R.kGameHeader))) {
        S.why = "header unreadable";
        return S;
    }
    bool typeHas = *(const unsigned char*)((const char*)header +
                                           g_shared.oHdrType) != 0;
    int typeVal = ReadInt(header, g_shared.oHdrType + 4);
    if (!typeHas || typeVal != 8) {
        S.why = "header gameType is not WORD_FIND (8)";
        return S;
    }
    S.live = true;
    // Tiles-present gate (v3): the worddrop board read — the
    // player parcel's TileCollection array of PremiumTiles —
    // must yield at least one non-empty letter. Before the
    // tiles drop in, the collection reads empty/null and the
    // probe (and its screenshot) would fire on an empty
    // board, as v2's shot did. V3.1 (4.7.40) also builds the
    // board's letter signature from the same read (letters
    // in board order, '.' for an empty/unreadable slot) —
    // the tick's settle gate requires it unchanged for
    // >= 3 s before firing.
    void* ps = WdPlayerState(module);
    void* coll = PtrOk(ps) ? ReadPtr(ps, P.oPsTiles) : nullptr;
    void* tilesArr = PtrOk(coll) ? ReadPtr(coll, P.oCollTiles)
                                 : nullptr;
    if (PtrOk(tilesArr) && IsArrayObj(tilesArr)) {
        uint32_t n = ArrayLen(tilesArr);
        int lim = n < 49 ? (int)n : 49;
        for (int i = 0; i < lim; ++i) {
            void* t = ArrayElemPtr(tilesArr, (uint32_t)i);
            std::string letter =
                PtrOk(t) ? WdTileLetter(t) : std::string();
            if (!letter.empty()) S.tiles = true;
            S.boardSig += letter.empty() ? "." : letter;
        }
    }
    return S;
}

// Projects a canvas-world point through the game's drag
// camera (Camera.WorldToScreenPoint, the placement-proven
// invocation family) and flips to the top-left pixel origin
// the log contract uses (py = surfaceH - sy). False when the
// camera or the surface is unavailable.
static bool WfProject(void* cam, float x, float y, float z,
                      float& outPx, float& outPy) {
    auto& P = g_wf;
    if (!PtrOk(cam) || !P.mWorldToScreen || !Api().object_unbox)
        return false;
    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
    if (sw <= 0 || sh <= 0) return false;
    float in[3] = {x, y, z};
    void* params[1] = {in};
    void* ret = Api().Invoke(P.mWorldToScreen, cam, params);
    if (!ret) return false;
    void* raw = Api().object_unbox(ret);
    if (!raw) return false;
    float out[3] = {0.0f, 0.0f, 0.0f};
    std::memcpy(out, raw, sizeof(out));
    outPx = out[0];
    outPy = (float)sh - out[1];
    return true;
}

// Logs one tile VM found by the descent: identity from the
// model chain, the tile's own rect (collider hitbox first),
// and its centre projected to a screen pixel. Failure lines
// are always written (they are the resilience record); the
// per-tile success line is written only when logSuccess —
// wffull's ladder refresh runs pass logSuccess=false and
// keep only the failures. When `table` is non-null, a tile
// whose centre projected successfully is recorded into it
// as idx -> pixel (wffull's drag table).
static void WfLogTile(
    void* vm, void* cam, const char* tag, bool logSuccess,
    std::map<int, std::pair<double, double>>* table) {
    auto& P = g_wf;
    auto& W = g_wd;
    void* container = PtrOk(vm) ? ReadPtr(vm, P.oVmModel)
                                : nullptr;
    if (!PtrOk(container) && PtrOk(vm))
        container = ReadPtr(vm, P.oModelObject);
    void* tm = PtrOk(container) ? ReadPtr(container,
                                          P.oContainerTile)
                                : nullptr;
    if (!PtrOk(tm)) {
        LabWrite(tag, "%s: tile vm=%p model UNREADABLE", tag,
                 vm);
        return;
    }
    int idx = ReadInt(tm, W.oTmIndex);
    int col = ReadInt(tm, W.oTmColumn);
    int row = ReadInt(tm, W.oTmRow);
    // The tile's letter via the model chain (v3.1):
    // TileModel._tile is the PremiumTile whose letter the
    // worddrop reader reads — the same offsets, no new
    // resolution beyond the one LabOff in WdResolveClasses.
    void* ptile = W.oTmPremium >= 0 ? ReadPtr(tm, W.oTmPremium)
                                    : nullptr;
    std::string letter = WdTileLetter(ptile);
    const char* letterStr = letter.empty() ? "-" : letter.c_str();
    // Rect source chain: the collider hitbox rect (the exact
    // rect the game's drag raycast tests), then the VM's
    // inherited _rectTransform, then _visualTile. The first
    // source whose corners actually read wins.
    const int offs[3] = {P.oTileColliderRect, P.oVmRect,
                         P.oTileVisual};
    const char* srcs[3] = {"collider", "base", "visual"};
    float c[8];
    const char* src = nullptr;
    for (int i = 0; i < 3 && !src; ++i) {
        void* rect = offs[i] >= 0 ? ReadPtr(vm, offs[i])
                                  : nullptr;
        if (PtrOk(rect) && WfReadCorners(rect, c, tag))
            src = srcs[i];
    }
    if (!src) {
        LabWrite(tag,
                 "%s: tile idx=%d col=%d row=%d letter=%s "
                 "rect UNREADABLE",
                 tag, idx, col, row, letterStr);
        return;
    }
    float cx = (c[0] + c[2] + c[4] + c[6]) / 4.0f;
    float cy = (c[1] + c[3] + c[5] + c[7]) / 4.0f;
    float px = -1.0f, py = -1.0f;
    bool projected = WfProject(cam, cx, cy, 0.0f, px, py);
    if (table && projected)
        (*table)[idx] = {(double)px, (double)py};
    if (logSuccess)
        LabWrite(tag,
                 "%s: tile idx=%d col=%d row=%d letter=%s "
                 "src=%s centre=(%.1f,%.1f) pixel=(%.1f,%.1f)",
                 tag, idx, col, row, letterStr, src, (double)cx,
                 (double)cy, (double)px, (double)py);
}

// Step 10' (v3): THE DESCENT — an iterative Transform walk
// from the board VM's transform (explicit stack, bounds
// from the host-tested lab::WfWalkBudget). The two new
// invocation types are bracketed around their first call
// only. Only nodes carrying a WordFindTileVM get a tile
// line; the first WfWalkBudget::kShapeLogNodes nodes get a
// shape line so the tree is reconstructable.
//
// 4.7.41 (wffull): the walk is shared with the wffull
// experiment — `tag` selects the log file, logTiles /
// logShape select the verbose per-tile and shape lines
// (the ladder's refresh runs are quiet: failures only),
// and a non-null `table` collects idx -> pixel for every
// tile whose centre projected (the ladder's drag table).
// The result reports the walk's node / tile-VM counts.
struct WfDescentResult {
    int nodes = 0;
    int tiles = 0;
};

static WfDescentResult WfDescent(
    void* boardTf, void* cam, const char* tag, bool logTiles,
    bool logShape,
    std::map<int, std::pair<double, double>>* table) {
    auto& P = g_wf;
    WfDescentResult R;
    if (!PtrOk(boardTf)) {
        LabWrite(tag,
                 "%s: descent SKIPPED (board transform "
                 "unavailable)",
                 tag);
        return R;
    }
    if (!P.mGetChild || !P.mGetComponent || !P.mGetChildCount ||
        !PtrOk(P.tileTypeObj)) {
        LabWrite(tag,
                 "%s: descent SKIPPED (gchild=%p gcomp=%p "
                 "gcc=%p tileType=%p)",
                 tag, P.mGetChild, P.mGetComponent,
                 P.mGetChildCount, P.tileTypeObj);
        return R;
    }
    lab::WfWalkBudget budget;
    struct Node {
        void* tf;
        int depth;
    };
    std::vector<Node> stack;
    stack.push_back({boardTf, 0});
    int tiles = 0;
    bool childBracketed = false, compBracketed = false;
    while (!stack.empty()) {
        Node n = stack.back();
        stack.pop_back();
        if (!budget.Admit(n.depth)) continue;
        bool inShapePrefix = budget.Visit();
        int cc = Api().InvokeInt(P.mGetChildCount, n.tf, nullptr);
        if (cc < 0) cc = 0;
        if (logShape && inShapePrefix)
            LabWrite(tag, "%s: node depth=%d children=%d", tag,
                     n.depth, cc);
        // A tile VM on this node's GameObject?
        if (!compBracketed)
            LabWrite(tag, "%s: getcomponent begin", tag);
        void* cparams[1] = {P.tileTypeObj};
        void* comp = Api().Invoke(P.mGetComponent, n.tf, cparams);
        if (!compBracketed) {
            LabWrite(tag, "%s: getcomponent end", tag);
            compBracketed = true;
        }
        if (PtrOk(comp)) {
            ++tiles;
            WfLogTile(comp, cam, tag, logTiles, table);
        }
        // Children, pushed in reverse so they pop in tree
        // order. Children past the budget are never fetched.
        for (int i = cc - 1; i >= 0; --i) {
            if (!budget.Admit(n.depth + 1)) break;
            if (!childBracketed)
                LabWrite(tag, "%s: getchild begin", tag);
            int ci = i;
            void* gparams[1] = {&ci};
            void* child = Api().Invoke(P.mGetChild, n.tf,
                                       gparams);
            if (!childBracketed) {
                LabWrite(tag, "%s: getchild end", tag);
                childBracketed = true;
            }
            if (PtrOk(child))
                stack.push_back({child, n.depth + 1});
        }
    }
    LabWrite(tag, "%s: descent done nodes=%d tiles=%d", tag,
             budget.visited, tiles);
    R.nodes = budget.visited;
    R.tiles = tiles;
    return R;
}

// The scene chain shared by wfprobe and wffull (4.7.41):
// steps 1-6' of the probe run — navigation service ->
// loaded scenes -> WordFindVM -> board/selected VMs ->
// drag camera -> the board VM's LIVE transform and its
// corners (with the wfdiag checkpoints). Every line is
// written under the caller's log tag. The result reports
// how far the chain got; the context carries the objects
// the descent needs.
struct WfSceneCtx {
    void* wfVm = nullptr;
    void* boardVM = nullptr;
    void* selectedVM = nullptr;
    void* cam = nullptr;
    void* boardTf = nullptr;
};
enum class WfChain { kNoNav, kNoScene, kOk };

static WfChain WfSceneChain(const char* tag, WfSceneCtx& C) {
    auto& P = g_wf;
    WfResolveClasses();
    // Step 1: the navigation service.
    void* nav = WfNavService();
    LabWrite(tag, "%s: navsvc=%p", tag, nav);
    if (!PtrOk(nav)) return WfChain::kNoNav;
    // Step 2: the loaded-scenes dictionary. Entries are
    // collected first so the count line follows the
    // per-entry lines, per the probe's log contract.
    void* scenes = ReadPtr(nav, P.oLoadedScenes);
    struct SceneEntry {
        std::string key, val;
    };
    std::vector<SceneEntry> entries;
    void* wfVm = nullptr;
    if (PtrOk(scenes)) {
        ForEachEntry(scenes, true, DictLayout(),
                     [&](int, void* key, void* val) {
            SceneEntry e;
            if (PtrOk(key) && P.oAssetName >= 0) {
                void* ks = ReadPtr(key, P.oAssetName);
                if (ks) e.key = Api().ReadString(ks);
            }
            if (e.key.empty())
                e.key = PtrOk(key) ? Api().ObjClassFullName(key)
                                   : std::string("<null>");
            e.val = PtrOk(val) ? Api().ObjClassFullName(val)
                               : std::string("<null>");
            entries.push_back(e);
            if (!wfVm && PtrOk(val) && P.kWordFindVM &&
                Api().object_get_class &&
                Api().ClassIsOrDerives(
                    Api().object_get_class(val), P.kWordFindVM))
                wfVm = val;
        });
    }
    for (auto& e : entries)
        LabWrite(tag, "%s: scene key=%s value=%s", tag,
                 e.key.c_str(), e.val.c_str());
    LabWrite(tag, "%s: scenes count=%d", tag,
             (int)entries.size());
    // Step 3: the WordFind scene VM and its board/selected VMs.
    if (!wfVm) {
        LabWrite(tag, "%s: wordfind scene NOT loaded", tag);
        return WfChain::kNoScene;
    }
    C.wfVm = wfVm;
    void* boardVM = ReadPtr(wfVm, P.oBoardVM);
    void* selectedVM = ReadPtr(wfVm, P.oSelectedVM);
    C.boardVM = boardVM;
    C.selectedVM = selectedVM;
    LabWrite(tag, "%s: wordfindvm=%p boardVM=%p selectedVM=%p",
             tag, wfVm, boardVM, selectedVM);
    // Step 4: the game's drag camera (null is a valid datum).
    void* cam = PtrOk(selectedVM) ? ReadPtr(selectedVM, P.oCam)
                                  : nullptr;
    C.cam = cam;
    LabWrite(tag, "%s: cam=%p", tag, cam);
    // Step 5' (v2): the raw _rectTransform field datum —
    // the pointer value stored at BoardVM+0x30, logged
    // as-is. Round 1 judged it "unreadable" through the
    // corners path; here it is recorded with no dereference
    // judgement of its own.
    void* rectField = PtrOk(boardVM) ? ReadPtr(boardVM, P.oVmRect)
                                     : nullptr;
    LabWrite(tag, "%s: boardvm rectfield=%p", tag, rectField);
    // Step 6' (v2): the LIVE transform route —
    // Component.get_transform on the board VM (the proven
    // rackprobe invocation family), the result's class
    // logged (RectTransform vs Transform is itself a
    // datum), its position read via Transform.get_position,
    // and the transform treated AS the RectTransform for
    // GetWorldCorners (WfReadCorners class-checks its
    // argument against RectTransform and fails cleanly
    // otherwise).
    void* boardTf = nullptr;
    if (PtrOk(boardVM) && P.mGetTransform)
        boardTf = Api().Invoke(P.mGetTransform, boardVM, nullptr);
    C.boardTf = boardTf;
    std::string tfClass = PtrOk(boardTf)
                              ? Api().ObjClassFullName(boardTf)
                              : std::string("<null>");
    LabWrite(tag, "%s: boardtf class=%s", tag, tfClass.c_str());
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    if (PtrOk(boardTf) && P.mGetPosition && Api().object_unbox) {
        void* boxed = Api().Invoke(P.mGetPosition, boardTf,
                                   nullptr);
        void* raw = boxed ? Api().object_unbox(boxed) : nullptr;
        if (raw) {
            float v[3] = {0.0f, 0.0f, 0.0f};
            std::memcpy(v, raw, sizeof(v));
            px = v[0];
            py = v[1];
            pz = v[2];
        }
    }
    LabWrite(tag, "%s: boardtf=%p pos=(%.2f,%.2f,%.2f)", tag,
             boardTf, px, py, pz);
    float c[8];
    // wfdiag (4.7.39): the returned-ok line is written
    // after WfReadCorners returns — on the v3 crash run
    // neither this nor the corners/FAILED lines appeared,
    // which is what placed the fault inside the call.
    bool boardCornersOk =
        PtrOk(boardTf) && WfReadCorners(boardTf, c, tag);
    LabWrite(tag, "wfdiag: boardcorners returned ok=%d",
             boardCornersOk ? 1 : 0);
    if (boardCornersOk) {
        float cx = (c[0] + c[2] + c[4] + c[6]) / 4.0f;
        float cy = (c[1] + c[3] + c[5] + c[7]) / 4.0f;
        LabWrite(tag,
                 "%s: boardcorners (%.2f,%.2f) (%.2f,%.2f) "
                 "(%.2f,%.2f) (%.2f,%.2f) centre=(%.2f,%.2f)",
                 tag, c[0], c[1], c[2], c[3], c[4], c[5], c[6],
                 c[7], cx, cy);
    } else {
        LabWrite(tag, "%s: boardcorners FAILED", tag);
    }
    return WfChain::kOk;
}

static void WfProbeRun(void* module) {
    auto& P = g_wf;
    WfSceneCtx C;
    WfChain chain = WfSceneChain("wfprobe", C);
    if (chain == WfChain::kNoNav) return;
    if (chain == WfChain::kNoScene) {
        LabShotRequest("wfprobe", module, "wfprobe|noscene");
        return;
    }
    void* boardTf = C.boardTf;
    void* wfVm = C.wfVm;
    // Step 7' (v2): BRACKETED HOP A —
    // Transform.get_childCount on the board VM's transform,
    // run regardless of how the rect steps came out,
    // bracketed by flushed log lines.
    LabWrite("wfprobe", "wfprobe: childcount board begin");
    int bn = -1;
    if (PtrOk(boardTf) && P.mGetChildCount)
        bn = Api().InvokeInt(P.mGetChildCount, boardTf, nullptr);
    LabWrite("wfprobe", "wfprobe: childcount board end n=%d",
             bn);
    // Step 8' (v2): BRACKETED HOP B — the same getter on the
    // scene VM's own transform, attempted even if the board
    // VM's transform could not be obtained.
    LabWrite("wfprobe", "wfprobe: childcount scene begin");
    int sn = -1;
    if (P.mGetTransform && P.mGetChildCount) {
        void* sceneTf = Api().Invoke(P.mGetTransform, wfVm,
                                     nullptr);
        if (PtrOk(sceneTf))
            sn = Api().InvokeInt(P.mGetChildCount, sceneTf,
                                 nullptr);
    }
    LabWrite("wfprobe", "wfprobe: childcount scene end n=%d",
             sn);
    // Step 10' (v3): THE DESCENT from the board VM's
    // transform (see WfDescent). Skips itself, logged, when
    // the board transform could not be obtained — there is
    // deliberately no scene-transform descent in this build.
    WfDescent(boardTf, C.cam, "wfprobe", true, true, nullptr);
    // Step 11' (v3): one screenshot through the SettleGate
    // path, AFTER the descent — the tiles-present gate means
    // the board is populated by now, so the shot is
    // meaningful.
    LabShotRequest("wfprobe", module, "wfprobe|done");
}

struct WfTickState {
    int gen = -1;
    bool done = false;
    std::string lastWhy;
    const void* sessionModule = nullptr;
    // v3.1 (4.7.40): the board-settle gate replaces the
    // plain dwell — it watches the snapshot's letter
    // signature, not just module+tiles presence.
    lab::StableSigGate settle;
};
static WfTickState g_wfTick;


// ---- wffull (4.7.41) ----
// The combined WordFind run. Brandon's direction
// (2026-11-30): Word Drop arena entries cost 12 gems EACH,
// so the next run must be the LAST one — a single round
// that collects everything still needed for this mode,
// resilient to crashes: incremental, value-first, nothing
// already logged is lost if a late step faults. Wffull is
// wfprobe's descent + worddrag's cadence search in one
// experiment, in one round:
//
//   * detection + the board-settle gate are wfprobe
//     4.7.40's verbatim (WordFind live, tiles present,
//     letter signature unchanged >= 3 s);
//   * PHASE 1 runs the scene chain + descent once and
//     builds the idx -> pixel table from the game's own
//     tile rects (no screenshot-fitted grid anywhere);
//   * PHASE 2 walks the drag-speed ladder
//     (lab::WfLadder: 100/66/50/33/25/17 ms, one
//     confirmation attempt per failed cadence, at most 8
//     attempts). Before EVERY attempt the descent re-runs
//     quietly to rebuild the table fresh — a submitted
//     word makes the columns fall, so last attempt's
//     pixels are stale — and the hinter's CURRENT top
//     word is dragged with worddrag's proven V2 gesture.
//     The verdict reads the committed player parcel back
//     at +1.5 s, exactly as worddrag.
//
// No step aborts the run on a read failure: failures are
// logged and whatever remains collectible is collected.
// The ladder's end (floor found, SKIP, round over, scene
// chain incomplete) always lands on the same final
// screenshot + "wffull: complete".

struct WfFullState {
    int gen = -1;
    // 0 settle + phase 1, 1 attempt prep, 2 verdict wait,
    // 3 done.
    int stage = 0;
    int64_t stageDueMs = 0;
    std::string lastWhy;
    const void* sessionModule = nullptr;
    lab::StableSigGate settle;
    lab::DwellGate prepDwell;
    void* module = nullptr;
    // Scene objects cached by phase 1: the board transform
    // stays the descent's root for the whole round, and
    // the drag camera stays the projection source.
    void* boardTf = nullptr;
    void* cam = nullptr;
    std::map<int, std::pair<double, double>> table;
    lab::WfLadder ladder;
    // The in-flight attempt's context, captured at fire.
    int curMs = 0;
    std::string word;
    int wordsBefore = -1, scoreBefore = -1;
    std::vector<std::string> wordsBeforeList;
};
static WfFullState g_wfFull;

static void WfFullLogLadderDone(const WfFullState& T) {
    if (T.ladder.floorAtFastest)
        LabWrite("wffull", "wffull: ladder done floor<=17");
    else if (T.ladder.lastPassMs >= 0)
        LabWrite("wffull", "wffull: ladder done floor=%d",
                 T.ladder.lastPassMs);
    else
        LabWrite("wffull", "wffull: ladder done floor=none");
}

// Every exit path converges here: a final screenshot and
// the completion line, so a log that ends with "complete"
// is a finished run whatever happened before it.
static void WfFullFinish(WfFullState& T) {
    LabShotRequest("wffull", T.module, "wffull|done");
    LabWrite("wffull", "wffull: complete");
    T.stage = 3;
}


// ---- autoplay (4.7.44) ----
// Brandon's directive (2026-11-30): "build a lab version that
// has the autoplay, and the solver, and then we try to make it
// auto place the top word and submit it" — tested on a Zoey
// match (player vs bot, free, no clock). This is the lab's one
// functional prototype: it carries the product placement
// solver + DAWG tables (the second Brandon-ordered purity
// exception — see the file header) and drives the whole
// auto-play route end to end, once per arm:
//
//   1. GATE: a plain placement game on the local player's
//      turn (DragSnapshot verbatim) whose module list does
//      NOT contain AdventuresGameModule, dwelled ~3 s on the
//      settled signature + a ~3 s unchanged window (the
//      dragtest pattern).
//   2. SUBMIT HUNT (before anything moves; a failure leaves
//      the game untouched): the game's own objects —
//      ScrabbleNavigationService (the wfprobe registry walk)
//      -> _loadedScenes entry whose value is the BoardScene
//      -> BoardScene._footerVM @0x30 -> the footer VM's live
//      transform -> a bounded descent (depth <= 4, <= 128
//      nodes) using only the proven-safe getter family
//      (get_childCount / GetChild / get_transform /
//      get_position / get_gameObject / get_name), logging
//      every node's name, world position and projected pixel
//      (the dragtest camera route), each first use bracketed
//      by flushed begin/end lines as in wfprobe. The first
//      node whose name contains "submit" (case-insensitive)
//      with a usable pixel is the tap target; no match logs
//      the ABORT line and ends the arm unfired.
//   3. SOLVE: board + rack + premiums from the placement
//      reader state (base premiums from the layout Squares;
//      Floating/Changing merged over them when present),
//      locale -> DAWG exactly as the product selects it. The
//      top move by score wins; if it spends a blank, the best
//      blank-free move is substituted (logged). The pure
//      plan mapping is lab::PlanMoveDrags (host-tested).
//   4. DRAGS: the device-proven recipe per tile (DragFire-
//      Gesture), ~1 s settle after each, SubmitAvailable
//      logged after each. Before EACH drag the drop-target
//      list is re-walked: the count must be unchanged and
//      the slot's pixel within 6 px of its plan-time pixel,
//      else the arm aborts (tiles already placed stay
//      placed — the log says so).
//   5. SUBMIT: SubmitAvailable must read 1, else the STOP
//      line + a screenshot and no tap. A V2 tap at the
//      hunted pixel, then at +2.5 s the parcel Actions log
//      decides the VERDICT: a new PlayTilesAction carrying
//      the planned word, with its awarded score.
//
// Footer chain field paths (dump.cs, verified 2026-11-30):
//   ScrabbleNavigationService._loadedScenes @0x38 (wfprobe's
//     resolution, reused via g_wf)
//   BoardScene (Scrabble.Client.Game, TypeDefIndex 4364):
//     _gameboardVM @0x28 (ScrabbleBoardVM), _footerVM @0x30
//     (ScrabbleFooterVM), _headerVM @0x38
//   BoardManager (Scrabble.Client.Game, TypeDefIndex 4295):
//     _scrabbleFooterVM @0xB0 — the alternate holder, not
//     needed: the scene route reaches the VM directly.
//   AdventuresBoardManager (Scrabble.Client.Adventures
//     .Managers, TypeDefIndex 4690): _scrabbleFooterVM @0xB8
//     — Adventure only; autoplay excludes Adventure sessions.
//   ScrabbleFooterVM (TypeDefIndex 4381) is
//     ViewModel<ScrabbleFooterModel>; its _submitButton
//     @0xA0 is an Observable<Action>, NOT a RectTransform
//     (the placement experiment's refuted premise) — hence
//     the transform-descent hunt for the button node.

struct AutoShared {
    bool tried = false;
    void* kBoardScene = nullptr;
    void* kFooterVM = nullptr;
    void* kGameObject = nullptr;
    void* kAdvModule = nullptr;
    void* mGetGameObject = nullptr;
    void* mGetName = nullptr;
    int oSceneFooterVM = -1, oSceneBoardVM = -1;
    int oTileBlank = -1;
    int oLayoutSquares = -1, oLayoutExtra = -1, oLayoutBingo = -1;
    // Live dictionary chain (4.7.48): BoardModel
    // .GameDictionary -> DictionaryManager
    // .DictionaryRepository -> DawgDictionary (its Dawg +
    // Locale) -> Dawg (Locale / _numNodes / _nodes).
    void* kDictManager = nullptr, *kDawgDict = nullptr,
        *kDawg = nullptr;
    int oBmGameDict = -1, oMgrRepo = -1, oDdDawg = -1,
        oDdLocale = -1, oDawgLocale = -1, oDawgNumNodes = -1,
        oDawgNodes = -1;
};
static AutoShared g_auto;

static void AutoResolve() {
    AutoShared& A = g_auto;
    if (A.tried) return;
    A.tried = true;
    auto& api = Api();
    Core& R = CoreRef();
    DragResolve();
    WfResolveClasses();
    A.kBoardScene = api.FindClassInAnyImage("Scrabble.Client.Game",
                                            "BoardScene");
    A.kFooterVM = api.FindClassInAnyImage("Scrabble.Client.Game",
                                          "ScrabbleFooterVM");
    A.kGameObject = api.FindClassInAnyImage("UnityEngine",
                                            "GameObject");
    A.kAdvModule = api.FindClass(
        R.imgCommon, "Scrabble.Common.Game.Core.Modules",
        "AdventuresGameModule");
    if (A.kBoardScene) {
        A.oSceneFooterVM = LabOff(A.kBoardScene, "_footerVM", 0x30,
                                  "BoardScene._footerVM");
        A.oSceneBoardVM = LabOff(A.kBoardScene, "_gameboardVM",
                                 0x28, "BoardScene._gameboardVM");
    }
    DragShared& D = g_drag;
    if (D.kComponent)
        A.mGetGameObject = api.Method(D.kComponent,
                                      "get_gameObject", 0);
    if (A.kGameObject)
        A.mGetName = api.Method(A.kGameObject, "get_name", 0);
    if (R.kTile)
        A.oTileBlank = LabOff(R.kTile, "<IsBlank>k__BackingField",
                              0x11, "Tile.IsBlank");
    if (R.kBoardLayout) {
        static const char* kSq[] = {"<Squares>k__BackingField",
                                    "_squares"};
        A.oLayoutSquares = LabOffAny(R.kBoardLayout, kSq, 2, 0x18,
                                     "BoardLayout.Squares");
        static const char* kEx[] = {"<Extra>k__BackingField",
                                    "_extra"};
        A.oLayoutExtra = LabOffAny(R.kBoardLayout, kEx, 2, 0x30,
                                   "BoardLayout.Extra");
        A.oLayoutBingo = LabOff(R.kBoardLayout,
                                "<BingoDisabled>k__BackingField",
                                -1, "BoardLayout.BingoDisabled");
    }
    // Live dictionary chain (4.7.48). Offsets resolve by
    // name; the fallbacks are the dump offsets.
    A.kDictManager = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Core", "DictionaryManager");
    A.kDawgDict = api.FindClassInAnyImage(
        "Scrabble.Common.Game.Core", "DawgDictionary");
    A.kDawg = api.FindClassInAnyImage("Scrabble.Common.Bot",
                                      "Dawg");
    if (R.kBoardModel)
        A.oBmGameDict = LabOff(R.kBoardModel, "_gameDictionary",
                               0x170, "BoardModel.GameDictionary");
    if (A.kDictManager)
        A.oMgrRepo = LabOff(A.kDictManager,
                            "<DictionaryRepository>k__BackingField",
                            0x10, "DictionaryManager.Repository");
    if (A.kDawgDict) {
        A.oDdDawg = LabOff(A.kDawgDict, "_dawgDictionary", 0x10,
                           "DawgDictionary.Dawg");
        A.oDdLocale = LabOff(A.kDawgDict,
                             "<Locale>k__BackingField", 0x18,
                             "DawgDictionary.Locale");
    }
    if (A.kDawg) {
        A.oDawgLocale = LabOff(A.kDawg,
                               "<Locale>k__BackingField", 0x10,
                               "Dawg.Locale");
        A.oDawgNumNodes = LabOff(A.kDawg, "_numNodes", 0x20,
                                 "Dawg.NumNodes");
        A.oDawgNodes = LabOff(A.kDawg, "_nodes", 0x28,
                              "Dawg.Nodes");
    }
    LABLOGI("lab: autoplay resolver: scene=%p footerVM=%p go=%p "
            "adv=%p getGO=%p getName=%p oFooterVM=0x%x "
            "oBoardVM=0x%x oBlank=0x%x oSquares=0x%x oExtra=0x%x "
            "oBingo=0x%x",
            A.kBoardScene, A.kFooterVM, A.kGameObject, A.kAdvModule,
            A.mGetGameObject, A.mGetName, A.oSceneFooterVM,
            A.oSceneBoardVM, A.oTileBlank, A.oLayoutSquares,
            A.oLayoutExtra, A.oLayoutBingo);
    LABLOGI("lab: autoplay dict resolver: mgr=%p dd=%p dawg=%p "
            "oGameDict=0x%x oRepo=0x%x oDdDawg=0x%x "
            "oDdLocale=0x%x oDawgLocale=0x%x oNumNodes=0x%x "
            "oNodes=0x%x",
            A.kDictManager, A.kDawgDict, A.kDawg, A.oBmGameDict,
            A.oMgrRepo, A.oDdDawg, A.oDdLocale, A.oDawgLocale,
            A.oDawgNumNodes, A.oDawgNodes);
}

// Case-insensitive substring test for the submit-node hunt.
static bool AutoNameHasSubmit(const std::string& name) {
    std::string f;
    for (char c : name)
        f += (char)std::tolower((unsigned char)c);
    return f.find("submit") != std::string::npos;
}

// One node's managed name: Transform -> Component
// .get_gameObject -> GameObject.get_name, the first uses of
// each bracketed by flushed begin/end lines (the wfprobe
// discipline — a crash inside a hop leaves the begin line as
// the last thing on disk). The log id is a parameter so the
// speedtest hunt writes into its own log (4.7.45); autoplay
// passes "autoplay" and its lines are unchanged.
static std::string AutoNodeName(void* tf, bool& brGO, bool& brName,
                                const char* logId) {
    AutoShared& A = g_auto;
    if (!PtrOk(tf) || !A.mGetGameObject) return "";
    if (!brGO) LabWrite(logId, "%s: getgameobject begin", logId);
    void* go = Api().Invoke(A.mGetGameObject, tf, nullptr);
    if (!brGO) {
        LabWrite(logId, "%s: getgameobject end go=%p", logId, go);
        brGO = true;
    }
    if (!PtrOk(go) || !A.mGetName) return "";
    if (!brName) LabWrite(logId, "%s: getname begin", logId);
    void* s = Api().Invoke(A.mGetName, go, nullptr);
    if (!brName) {
        LabWrite(logId, "%s: getname end str=%p", logId, s);
        brName = true;
    }
    return s ? Api().ReadString(s) : "";
}

// The loaded BoardScene object, via the wfprobe scene chain
// (nav service -> _loadedScenes), logging every entry under
// the caller's tag. The pick is the entry whose VALUE class
// is-or-derives BoardScene (the "Scrabble" key is the
// fallback if the class cannot be checked).
static void* AutoFindBoardScene(const char* logId) {
    AutoShared& A = g_auto;
    auto& P = g_wf;
    void* nav = WfNavService();
    LabWrite(logId, "%s: navsvc=%p", logId, nav);
    if (!PtrOk(nav)) return nullptr;
    void* scenes = ReadPtr(nav, P.oLoadedScenes);
    struct Ent {
        std::string key, val;
        void* obj = nullptr;
        bool isScene = false;
    };
    std::vector<Ent> entries;
    if (PtrOk(scenes)) {
        ForEachEntry(scenes, true, DictLayout(),
                     [&](int, void* key, void* val) {
            Ent e;
            if (PtrOk(key) && P.oAssetName >= 0) {
                void* ks = ReadPtr(key, P.oAssetName);
                if (ks) e.key = Api().ReadString(ks);
            }
            if (e.key.empty())
                e.key = PtrOk(key) ? Api().ObjClassFullName(key)
                                   : std::string("<null>");
            e.val = PtrOk(val) ? Api().ObjClassFullName(val)
                               : std::string("<null>");
            e.obj = val;
            if (PtrOk(val) && A.kBoardScene &&
                Api().object_get_class &&
                Api().ClassIsOrDerives(
                    Api().object_get_class(val), A.kBoardScene))
                e.isScene = true;
            entries.push_back(e);
        });
    }
    for (auto& e : entries)
        LabWrite(logId, "%s: scene key=%s value=%s", logId,
                 e.key.c_str(), e.val.c_str());
    LabWrite(logId, "%s: scenes count=%d", logId,
             (int)entries.size());
    for (auto& e : entries)
        if (e.isScene) return e.obj;
    for (auto& e : entries)
        if (e.key == "Scrabble") return e.obj;
    return nullptr;
}

struct AutoSubmitPick {
    bool found = false;
    std::string name;
    int depth = -1;
    double px = -1, py = -1;
    int candidates = 0;
    int nodes = 0;
};

// The footer hunt's full result: the Submit pick (as in
// 4.7.44) plus, when `wantRecall` is set, the recall pick
// the speedtest needs to clear a failed placement — the
// node named exactly 'ShuffleRecall' (case-insensitive),
// falling back to a node named exactly 'Shuffle' (the
// recall button's child in some layouts). Exact-name
// matching only: a substring rule could pick a
// 'ShuffleRecallHold'-style sibling by mistake.
struct AutoFooterPicks {
    AutoSubmitPick submit;
    bool recallFound = false;
    std::string recallName;
    double recallPx = -1, recallPy = -1;
};

static std::string AutoFoldName(const std::string& name) {
    std::string f;
    for (char c : name)
        f += (char)std::tolower((unsigned char)c);
    return f;
}

// The bounded footer descent. `cam` may be null (camera
// selection failed): nodes are then logged with pixel
// (-1.0,-1.0) and no pick can be made, so the hunt aborts
// unfired with the subtree on record.
static AutoFooterPicks AutoHuntFooter(void* footerVM, void* cam,
                                      const char* logId,
                                      bool wantRecall) {
    AutoFooterPicks R;
    AutoSubmitPick& S = R.submit;
    auto& P = g_wf;
    DragShared& D = g_drag;
    int sh = g_surfaceH.load();
    void* rootTf = nullptr;
    if (PtrOk(footerVM) && D.mGetTransform)
        rootTf = Api().Invoke(D.mGetTransform, footerVM, nullptr);
    LabWrite(logId, "%s: footertf=%p class=%s", logId, rootTf,
             PtrOk(rootTf) ? Api().ObjClassFullName(rootTf).c_str()
                           : "<null>");
    if (!PtrOk(rootTf)) return R;
    bool brCC = false, brChild = false, brGO = false, brName = false;
    bool shuffleFound = false;
    std::string shuffleName;
    double shufflePx = -1, shufflePy = -1;
    struct Node {
        void* tf;
        int depth;
    };
    std::vector<Node> stack;
    stack.push_back({rootTf, 0});
    while (!stack.empty() && S.nodes < 128) {
        Node n = stack.back();
        stack.pop_back();
        ++S.nodes;
        std::string name = AutoNodeName(n.tf, brGO, brName, logId);
        float wx = 0, wy = 0, wz = 0;
        bool wok = DragWorldPosOf(n.tf, wx, wy, wz);
        double px = -1, py = -1;
        if (wok && PtrOk(cam)) {
            float sx = 0, sy = 0, sz = 0;
            if (DragProject(cam, wx, wy, wz, sx, sy, sz) && sz > 0) {
                px = sx;
                py = sh - sy;
            }
        }
        LabWrite(logId,
                 "%s: node depth=%d name='%s' "
                 "world=(%.2f,%.2f,%.2f) pixel=(%.1f,%.1f)",
                 logId, n.depth, name.c_str(), wx, wy, wz, px, py);
        if (AutoNameHasSubmit(name)) {
            ++S.candidates;
            if (!S.found && px >= 0) {
                S.found = true;
                S.name = name;
                S.depth = n.depth;
                S.px = px;
                S.py = py;
            }
        }
        if (wantRecall && px >= 0) {
            std::string folded = AutoFoldName(name);
            if (!R.recallFound && folded == "shufflerecall") {
                R.recallFound = true;
                R.recallName = name;
                R.recallPx = px;
                R.recallPy = py;
            } else if (!shuffleFound && folded == "shuffle") {
                shuffleFound = true;
                shuffleName = name;
                shufflePx = px;
                shufflePy = py;
            }
        }
        if (n.depth >= 4) continue;
        if (!P.mGetChildCount || !P.mGetChild) continue;
        if (!brCC) LabWrite(logId, "%s: getchildcount begin", logId);
        int cc = Api().InvokeInt(P.mGetChildCount, n.tf, nullptr);
        if (!brCC) {
            LabWrite(logId, "%s: getchildcount end count=%d", logId,
                     cc);
            brCC = true;
        }
        if (cc < 0) cc = 0;
        if (cc > 64) cc = 64;
        for (int i = cc - 1; i >= 0; --i) {
            if ((int)stack.size() + S.nodes >= 128) break;
            if (!brChild)
                LabWrite(logId, "%s: getchild begin", logId);
            int ci = i;
            void* params[1] = {&ci};
            void* child = Api().Invoke(P.mGetChild, n.tf, params);
            if (!brChild) {
                LabWrite(logId, "%s: getchild end child=%p", logId,
                         child);
                brChild = true;
            }
            if (PtrOk(child))
                stack.push_back({child, n.depth + 1});
        }
    }
    if (wantRecall && !R.recallFound && shuffleFound) {
        R.recallFound = true;
        R.recallName = shuffleName;
        R.recallPx = shufflePx;
        R.recallPy = shufflePy;
    }
    return R;
}

// One walked node's screen pixel: its own transform
// position projected through the game's camera, or
// (-1,-1) when the position read or the projection
// fails. The only position source the picker path uses.
static void AutoWalkPixel(void* tf, void* cam, int sh,
                          double& px, double& py) {
    px = -1;
    py = -1;
    float wx = 0, wy = 0, wz = 0;
    if (!DragWorldPosOf(tf, wx, wy, wz) || !PtrOk(cam)) return;
    float sx = 0, sy = 0, sz = 0;
    if (DragProject(cam, wx, wy, wz, sx, sy, sz) && sz > 0) {
        px = sx;
        py = sh - sy;
    }
}

// The blank picker's deep walk (4.7.51): re-resolve the
// BoardScene (AutoFindBoardScene re-lists the loaded
// scenes), then descend its transform subtree with the
// proven-safe getters only (get_childCount / GetChild /
// get_transform via DragWorldPosOf / get_name via
// AutoNodeName), depth <= 6, <= 512 nodes, in the 4.7.50
// probe walk's format — tracking each node's parent name
// and whether it hangs under 'Scrabble_BlankTile' — until
// the 'Grid' node whose parent is 'Tiles' under
// 'Scrabble_BlankTile' is found (the device-proven
// picker structure). Then the Grid subtree is walked
// with its own budget (depth <= 4 below Grid, <= 128
// nodes), every node logged as a "picker node", and
// Grid's direct children — in child order — are
// collected into *cands as the letter-button candidates
// with their walked pixels. The collected set is then
// filtered (4.7.52): when any child is named
// 'Cell(Clone)', only the clones are kept — the Grid
// also holds the non-button prefab template ('Cell').
// Returns true when the Grid was found. If it is not
// found, the search walk is the record of the gap; no
// position is ever estimated from a screenshot.
static bool AutoPickerDeepWalk(
    const char* logId, void* cam,
    std::vector<lab::PickerCandidate>& cands) {
    auto& P = g_wf;
    DragShared& D = g_drag;
    int sh = g_surfaceH.load();
    cands.clear();
    void* scene = AutoFindBoardScene(logId);
    void* rootTf = nullptr;
    if (PtrOk(scene) && D.mGetTransform)
        rootTf = Api().Invoke(D.mGetTransform, scene, nullptr);
    LabWrite(logId, "%s: probe scenetf=%p class=%s", logId,
             rootTf,
             PtrOk(rootTf) ? Api().ObjClassFullName(rootTf).c_str()
                           : "<null>");
    if (!PtrOk(rootTf)) {
        LabWrite(logId,
                 "%s: probe walk skipped - board scene "
                 "transform unavailable",
                 logId);
        return false;
    }
    bool brCC = false, brChild = false, brGO = false,
         brName = false;
    auto childCount = [&](void* tf) {
        if (!P.mGetChildCount) return 0;
        if (!brCC)
            LabWrite(logId, "%s: probe getchildcount begin",
                     logId);
        int cc = Api().InvokeInt(P.mGetChildCount, tf, nullptr);
        if (!brCC) {
            LabWrite(logId,
                     "%s: probe getchildcount end count=%d",
                     logId, cc);
            brCC = true;
        }
        if (cc < 0) cc = 0;
        if (cc > 64) cc = 64;
        return cc;
    };
    auto childAt = [&](void* tf, int i) -> void* {
        if (!P.mGetChild) return nullptr;
        if (!brChild)
            LabWrite(logId, "%s: probe getchild begin", logId);
        int ci = i;
        void* params[1] = {&ci};
        void* child = Api().Invoke(P.mGetChild, tf, params);
        if (!brChild) {
            LabWrite(logId, "%s: probe getchild end child=%p",
                     logId, child);
            brChild = true;
        }
        return child;
    };
    // --- Search phase: find the picker's Grid ---
    struct Node {
        void* tf;
        int depth;
        std::string parentName;
        bool underBlank;
    };
    std::vector<Node> stack;
    stack.push_back({rootTf, 0, "", false});
    int nodes = 0;
    void* gridTf = nullptr;
    double gridPx = -1, gridPy = -1;
    int gridDepth = -1;
    while (!stack.empty() && nodes < 512 && !gridTf) {
        Node n = stack.back();
        stack.pop_back();
        ++nodes;
        std::string name = AutoNodeName(n.tf, brGO, brName, logId);
        double px, py;
        AutoWalkPixel(n.tf, cam, sh, px, py);
        LabWrite(logId,
                 "%s: probe node depth=%d name='%s' "
                 "pixel=(%.1f,%.1f)",
                 logId, n.depth, name.c_str(), px, py);
        if (lab::ProbeCandidateName(name))
            LabWrite(logId,
                     "%s: probe CANDIDATE name='%s' "
                     "pixel=(%.1f,%.1f)",
                     logId, name.c_str(), px, py);
        if (name == "Grid" && n.parentName == "Tiles" &&
            n.underBlank) {
            gridTf = n.tf;
            gridPx = px;
            gridPy = py;
            gridDepth = n.depth;
            break;
        }
        if (n.depth >= 6) continue;
        if (!P.mGetChildCount || !P.mGetChild) continue;
        int cc = childCount(n.tf);
        bool childUnder = n.underBlank ||
                          name == "Scrabble_BlankTile";
        for (int i = cc - 1; i >= 0; --i) {
            if ((int)stack.size() + nodes >= 512) break;
            void* child = childAt(n.tf, i);
            if (PtrOk(child))
                stack.push_back(
                    {child, n.depth + 1, name, childUnder});
        }
    }
    LabWrite(logId, "%s: probe walk nodes=%d", logId, nodes);
    if (!gridTf) {
        LabWrite(logId,
                 "%s: picker grid not found under "
                 "'Scrabble_BlankTile'",
                 logId);
        return false;
    }
    LabWrite(logId,
             "%s: picker grid found depth=%d "
             "pixel=(%.1f,%.1f)",
             logId, gridDepth, gridPx, gridPy);
    // --- Grid subtree phase: its own budget ---
    int pnodes = 0;
    LabWrite(logId,
             "%s: picker node depth=0 name='Grid' "
             "pixel=(%.1f,%.1f)",
             logId, gridPx, gridPy);
    ++pnodes;
    struct GNode {
        void* tf;
        int depth;
    };
    std::vector<GNode> gstack;
    int gcc = childCount(gridTf);
    for (int i = 0; i < gcc; ++i) {
        void* child = childAt(gridTf, i);
        if (!PtrOk(child)) continue;
        std::string name =
            AutoNodeName(child, brGO, brName, logId);
        double px, py;
        AutoWalkPixel(child, cam, sh, px, py);
        LabWrite(logId,
                 "%s: picker node depth=1 name='%s' "
                 "pixel=(%.1f,%.1f)",
                 logId, name.c_str(), px, py);
        ++pnodes;
        lab::PickerCandidate cand;
        cand.name = name;
        cand.px = px;
        cand.py = py;
        cands.push_back(cand);
        gstack.push_back({child, 1});
    }
    while (!gstack.empty() && pnodes < 128) {
        GNode n = gstack.back();
        gstack.pop_back();
        if (n.depth >= 4) continue;
        int cc = childCount(n.tf);
        for (int i = cc - 1; i >= 0; --i) {
            if (pnodes >= 128) break;
            void* child = childAt(n.tf, i);
            if (!PtrOk(child)) continue;
            std::string name =
                AutoNodeName(child, brGO, brName, logId);
            double px, py;
            AutoWalkPixel(child, cam, sh, px, py);
            LabWrite(logId,
                     "%s: picker node depth=%d name='%s' "
                     "pixel=(%.1f,%.1f)",
                     logId, n.depth + 1, name.c_str(), px, py);
            ++pnodes;
            gstack.push_back({child, n.depth + 1});
        }
    }
    LabWrite(logId,
             "%s: picker walk nodes=%d candidates=%d", logId,
             pnodes, (int)cands.size());
    // 4.7.52: Grid's children include the prefab
    // template ('Cell', off-lattice) beside the 26 real
    // buttons ('Cell(Clone)'); keep only the clones for
    // identification (see lab::FilterPickerCandidates).
    lab::PickerCandidateFilter pf =
        lab::FilterPickerCandidates(cands);
    LabWrite(logId,
             "%s: picker candidates total=%d clones=%d "
             "using=%d",
             logId, pf.total, pf.clones, pf.using_);
    cands = pf.cands;
    return true;
}

// Solver blocked squares (5.0.0-lab.4): the SquareModel
// Template census (PlaceSpecialsStr's walk, same product
// dictionary-choice rule) read for the solver — Template
// Invalid (9) squares are marked blocked in BoardIn, so
// the solver never places on or through them. Returns the
// blocked count, or -1 when the Template field or the
// dictionaries are unreadable (nothing is blocked on a
// guess; PlaceSpecialsStr logs that failure once per
// session on the placement path).
static int AutoMarkBlockedSquares(void* svc, int want,
                                  solver::BoardIn& in) {
    auto& P = g_place;
    PlaceResolveSquares();
    if (P.oSqTemplate < 0 || !PtrOk(svc)) return -1;
    auto collect = [&](int off,
                       std::vector<std::pair<int, int>>& out) {
        out.clear();
        if (off < 0) return;
        void* dict = ReadPtr(svc, off);
        if (!PtrOk(dict)) return;
        ForEachEntry(dict, true, DictLayout(),
                     [&](int, void* keyPtr, void* valObj) {
                         if (!PtrOk(valObj)) return;
                         int idx = (int)(uintptr_t)keyPtr;
                         int tmpl = ReadInt(valObj, P.oSqTemplate);
                         out.push_back({idx, tmpl});
                     });
    };
    std::vector<std::pair<int, int>> defPairs, cusPairs;
    collect(P.oSvcDefSquares, defPairs);
    collect(P.oSvcCusSquares, cusPairs);
    const std::vector<std::pair<int, int>>& chosen =
        ((int)cusPairs.size() == want &&
         (int)defPairs.size() != want)
            ? cusPairs
            : defPairs;
    int n = 0;
    for (auto& pr : chosen) {
        if (pr.second == 9 && pr.first >= 0 && pr.first < want &&
            pr.first < 225 && !in.blocked[pr.first]) {
            in.blocked[pr.first] = true;
            ++n;
        }
    }
    return n;
}

// Adventure golden rack overrides (5.0.0-lab.4). Where a
// PRE-PLAY golden rack tile's override is readable —
// settled from the dump, not assumed:
//   * Route (a), rack Tile objects: DOES NOT EXIST in
//     this build. BoardModel._rackTilesFromDTO @0x1F0 is
//     a List<string> (dump.cs line 103872) and the parcel
//     rack, ScrabblePlayerStateDataParcel.Rack @0x20, is
//     also a List<string> (dump.cs line 635686). Tile
//     .ScoreOverride @0x34 lives only on Tile — the BOARD
//     tile class in BoardState.Tiles — and on the
//     transient TransferTile @0x16 created at play time.
//     There are no rack Tile objects to read.
//   * Route (b), the parcel: GoldenTileDataParcel
//     .GeneratedTilesPerPlayer @0x18 maps user id -> a
//     list of GoldenTile {SourceBoardIndex @0x10, Letter
//     @0x18, Score @0x20} — the only pre-play source.
//     Matched to rack slots by letter below; when two
//     rack slots hold the golden letter, the override
//     applies to one slot and the ambiguity is logged.
// Returns true when the session composes the Adventures
// module (callers log only then). rackOverride comes
// back parallel to rackTiles, -1 = no override. No
// source -> no override; nothing is ever invented.
static bool V2GoldenRackOverrides(
    const DragSnap& S, const std::vector<int>& rackTiles,
    std::vector<int>& rackOverride, std::string& parcelStr,
    std::string& matchStr) {
    rackOverride.assign(rackTiles.size(), -1);
    parcelStr.clear();
    matchStr.clear();
    AdvResolveClasses();
    Core& R = CoreRef();
    void* progress = (PtrOk(S.bm) && R.oBmProgress >= 0)
                         ? ReadPtr(S.bm, R.oBmProgress)
                         : nullptr;
    if (!LabFindModule(progress, g_adv.kAdvModule))
        return false;
    void* mod = LabFindModule(progress, g_adv.kGoldenModule);
    if (!mod) {
        parcelStr = "<absent: golden module not in session>";
        return true;
    }
    void* p = ReadPtr(
        mod, AdvOff(mod, "_goldenTiles", 0x28,
                    "GoldenTileGameModule._goldenTiles"));
    if (!PtrOk(p)) {
        parcelStr = "<absent: golden parcel>";
        return true;
    }
    void* dict = ReadPtr(
        p, AdvOff(p, "<GeneratedTilesPerPlayer>k__BackingField",
                  0x18,
                  "GoldenTileDataParcel.GeneratedTilesPerPlayer"));
    std::vector<std::pair<int, void*>> players;
    if (!PtrOk(dict) || !AdvDictIntPtr(dict, players)) {
        parcelStr = "<unreadable: generated tiles dict>";
        return true;
    }
    void* mine = nullptr;
    for (auto& kv : players)
        if (kv.first == S.selfId) mine = kv.second;
    if (!mine) {
        parcelStr = "none (local player has no golden tiles)";
        return true;
    }
    int tsz = 0;
    void* items = ListItems(mine, &tsz);
    if (!items) {
        parcelStr = "<unreadable: golden tile list>";
        return true;
    }
    struct Entry {
        char letter;
        int score;
    };
    std::vector<Entry> entries;
    std::string pstr;
    int cap = tsz < 32 ? tsz : 32;
    for (int i = 0; i < cap; ++i) {
        void* t = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(t)) continue;
        int src = ReadInt(
            t, AdvOff(t, "<SourceBoardIndex>k__BackingField",
                      0x10, "GoldenTile.SourceBoardIndex"));
        std::string letter = AdvReadStr(
            t, AdvOff(t, "<Letter>k__BackingField", 0x18,
                      "GoldenTile.Letter"));
        int sc = ReadInt(
            t, AdvOff(t, "<Score>k__BackingField", 0x20,
                      "GoldenTile.Score"));
        if (!pstr.empty()) pstr += " ";
        pstr += std::to_string(src) + ":'" + letter +
                "':" + std::to_string(sc);
        if (letter.size() == 1 && sc > 0) {
            char lc = (char)std::tolower((unsigned char)letter[0]);
            if (lc >= 'a' && lc <= 'z')
                entries.push_back({lc, sc});
        }
    }
    parcelStr = pstr.empty() ? "none (empty list)"
                             : ("{" + pstr + "}");
    for (auto& e : entries) {
        int li = e.letter - 'a';
        int first = -1, count = 0;
        for (size_t i = 0; i < rackTiles.size(); ++i) {
            if (rackOverride[i] < 0 && rackTiles[i] == li) {
                if (first < 0) first = (int)i;
                ++count;
            }
        }
        char buf[160];
        if (first < 0) {
            std::snprintf(buf, sizeof(buf),
                          " '%c':%d unmatched (letter not in "
                          "rack);",
                          e.letter, e.score);
        } else {
            rackOverride[first] = e.score;
            if (count > 1)
                std::snprintf(buf, sizeof(buf),
                              " '%c':%d -> slot %d (ambiguous: "
                              "%d rack slots hold '%c');",
                              e.letter, e.score, first, count,
                              e.letter);
            else
                std::snprintf(buf, sizeof(buf),
                              " '%c':%d -> slot %d;", e.letter,
                              e.score, first);
        }
        matchStr += buf;
    }
    return true;
}

// DailyPointsDataParcel.ScoreScalar for the refusal
// check (5.0.0-lab.4): the same chain AdvLogDailyPoints
// logs (DailyPointsModule -> <_config>k__BackingField
// @0x38 -> ScoreScalar @0x10). False = unreadable or
// absent, which the caller treats as "no refusal" —
// only a successfully read scalar != 1 refuses.
static bool V2ReadScoreScalar(const DragSnap& S, float& out) {
    AdvResolveClasses();
    Core& R = CoreRef();
    void* progress = (PtrOk(S.bm) && R.oBmProgress >= 0)
                         ? ReadPtr(S.bm, R.oBmProgress)
                         : nullptr;
    void* mod = LabFindModule(progress, g_adv.kDailyModule);
    if (!mod) return false;
    void* p = ReadPtr(
        mod, AdvOff(mod, "<_config>k__BackingField", 0x38,
                    "DailyPointsModule._config"));
    if (!PtrOk(p)) return false;
    float s = AdvReadFloat(
        p, AdvOff(p, "<ScoreScalar>k__BackingField", 0x10,
                  "DailyPointsDataParcel.ScoreScalar"));
    if (!(s > 0.0f) || s > 1000.0f) return false;  // NaN fails >
    out = s;
    return true;
}

// Log line for the open residue (5.0.0-lab.4): a move
// that places a score-override (golden) tile on a
// letter-premium square. Word-multiplier stacking on
// an override is device-proven; whether the DL/TL
// letter multiplier also stacks is not — the solver
// applies the standard rule (it does), the score net
// guards, and this line lets a device log settle it.
static void V2LogOverridePremium(const solver::Move& m,
                                 const solver::BoardIn& boardIn,
                                 int W, const char* logId) {
    if (m.usesOv.find('1') == std::string::npos) return;
    int placed = 0;
    for (size_t i = 0; i < m.word.size(); ++i) {
        int r = m.row + (m.down ? (int)i : 0);
        int c = m.col + (m.down ? 0 : (int)i);
        int idx = r * W + c;
        if (idx < 0 || idx >= 225) continue;
        if (boardIn.letter[idx] >= 0) continue;
        if (placed < (int)m.usesOv.size() &&
            m.usesOv[placed] == '1' && boardIn.tm[idx] > 1)
            LabWrite(logId,
                     "%s: golden override tile placed on "
                     "letter-premium square idx=%d tm=%d "
                     "(letter-multiplier stacking on an "
                     "override is unproven - the verdict "
                     "settles it)",
                     logId, idx, (int)boardIn.tm[idx]);
        ++placed;
    }
}

// Board letters + blank flags per cell for the solver
// (DragReadBoard's array walk, plus Tile.IsBlank), and —
// 5.0.0-lab.4 — each tile's ScoreOverride (Tile
// .ScoreOverride @0x34, Nullable<ushort>: hasValue byte at
// +0, value at +2; the Adventure golden-tile channel the
// reader block already resolves for its log lines) into
// overrides[bi] (-1 = none).
static bool AutoReadTiles(void* parcel, int W, int H,
                          std::vector<int>& letters,
                          std::vector<char>& blanks,
                          std::vector<int>& overrides) {
    Core& R = CoreRef();
    DragShared& D = g_drag;
    AutoShared& A = g_auto;
    int total = W * H;
    letters.assign((size_t)total, -1);
    blanks.assign((size_t)total, 0);
    overrides.assign((size_t)total, -1);
    if (!PtrOk(parcel) || D.oParcelState < 0 || D.oStateTiles < 0)
        return false;
    void* state = ReadPtr(parcel, D.oParcelState);
    if (!PtrOk(state)) return false;
    void* tiles = ReadPtr(state, D.oStateTiles);
    if (!PtrOk(tiles) || !IsArrayObj(tiles)) return false;
    uint32_t n = ArrayLen(tiles);
    if (n > 4096) return false;
    static void* s_tileClass = nullptr;
    static int s_oTileOverride = -1;
    for (uint32_t i = 0; i < n; ++i) {
        void* t = ArrayElemPtr(tiles, i);
        if (!PtrOk(t)) continue;
        int bi = D.oTileBoardIndex >= 0
                     ? ReadInt(t, D.oTileBoardIndex)
                     : -1;
        if (bi < 0 || bi >= total) continue;
        void* tc = Api().object_get_class
                       ? Api().object_get_class(t)
                       : nullptr;
        if (tc && tc != s_tileClass) {
            s_tileClass = tc;
            s_oTileOverride = LabOff(
                tc, "<ScoreOverride>k__BackingField", 0x34,
                "Tile.ScoreOverride");
        }
        if (s_oTileOverride >= 0) {
            const unsigned char* raw =
                (const unsigned char*)t + s_oTileOverride;
            if (raw[0])  // Nullable hasValue
                overrides[bi] = (int)(raw[2] | (raw[3] << 8));
        }
        void* ls = ReadPtr(t, R.oTileContent + 8);
        std::string letter = ls ? Api().ReadString(ls) : "";
        char c = letter.empty()
                     ? '?'
                     : (char)std::tolower((unsigned char)letter[0]);
        // The product's rule: a board tile whose letter does
        // not read as a-z makes the whole board unusable for
        // solving (never guess a cell is empty).
        if (c < 'a' || c > 'z') return false;
        letters[bi] = c - 'a';
        blanks[bi] = (A.oTileBlank >= 0 &&
                      ReadBool(t, A.oTileBlank))
                         ? 1
                         : 0;
    }
    return true;
}

// Solver BoardIn: base premiums from the layout Squares
// (values, product pattern), bingo from the layout flag, then
// the dynamic premiums merged over the base (Floating array +
// Changing dict from BoardLayout.Extra — the placement
// experiment's reads; a dynamic entry REPLACES the base
// premium at its index: DL->tm2, TL->tm3, DW->wm2, TW->wm3,
// Remove(5)->none).
static bool AutoBuildBoard(const DragSnap& S, solver::BoardIn& in,
                           int& floatMerged, int& changeMerged,
                           std::string& fail) {
    Core& R = CoreRef();
    AutoShared& A = g_auto;
    floatMerged = 0;
    changeMerged = 0;
    void* layout = ReadPtr(S.parcel, R.oParcelLayout);
    if (!PtrOk(layout)) {
        fail = "no board layout";
        return false;
    }
    in.W = S.W;
    in.H = S.H;
    // Squares: array or list of parcel Square elements.
    void* squares = A.oLayoutSquares >= 0
                        ? ReadPtr(layout, A.oLayoutSquares)
                        : nullptr;
    int sqN = 0;
    void* sqItems = nullptr;
    bool sqIsArr = false;
    if (PtrOk(squares) && IsArrayObj(squares)) {
        sqN = (int)ArrayLen(squares);
        sqItems = squares;
        sqIsArr = true;
    } else if (PtrOk(squares)) {
        sqItems = ListItems(squares, &sqN);
    }
    if (!sqItems || sqN < S.W * S.H) {
        fail = "layout squares unreadable";
        return false;
    }
    static const char* kTmNames[] = {"<TileMultiplier>k__BackingField",
                                     "_tileMultiplier"};
    static const char* kWmNames[] = {"<WordMultiplier>k__BackingField",
                                     "_wordMultiplier"};
    static const char* kStartNames[] = {"<IsStart>k__BackingField",
                                        "_isStart"};
    static int oSqTm = -2, oSqWm = -2, oSqStart = -2;
    int total = S.W * S.H;
    (void)sqIsArr;  // both shapes read through the items array
    for (int i = 0; i < total; ++i) {
        void* sq = ArrayElemPtr(sqItems, (uint32_t)i);
        if (!PtrOk(sq)) {
            fail = "layout square element null";
            return false;
        }
        void* sc = Api().object_get_class(sq);
        if (oSqTm < 0)
            oSqTm = LabOffAny(sc, kTmNames, 2, 0x14,
                              "Square.TileMultiplier");
        if (oSqWm < 0)
            oSqWm = LabOffAny(sc, kWmNames, 2, 0x18,
                              "Square.WordMultiplier");
        if (oSqStart < 0)
            oSqStart = LabOffAny(sc, kStartNames, 2, 0x1C,
                                 "Square.IsStart");
        int tm = ReadInt(sq, oSqTm);
        int wm = ReadInt(sq, oSqWm);
        if (tm < 1 || tm > 4 || wm < 1 || wm > 4) {
            fail = "premium value out of range";
            return false;
        }
        in.tm[i] = tm;
        in.wm[i] = wm;
        in.start[i] = ReadBool(sq, oSqStart) ? 1 : 0;
    }
    in.bingo = A.oLayoutBingo >= 0
                   ? !ReadBool(layout, A.oLayoutBingo)
                   : true;
    // Dynamic premiums from BoardLayout.Extra.
    void* extra = A.oLayoutExtra >= 0
                      ? ReadPtr(layout, A.oLayoutExtra)
                      : nullptr;
    if (PtrOk(extra) && Api().object_get_class) {
        void* ec = Api().object_get_class(extra);
        int oFloat = Api().FieldOffsetQuiet(
            ec, "<FloatingMultipliers>k__BackingField");
        if (oFloat < 0) oFloat = 0x18;
        int oChange = Api().FieldOffsetQuiet(
            ec, "<ChangingMultipliers>k__BackingField");
        if (oChange < 0) oChange = 0x20;
        auto applyDyn = [&](int idx, int type, bool isFloat) {
            if (idx < 0 || idx >= total || type <= 0) return;
            int tm = 1, wm = 1;
            if (type == 1) tm = 2;
            else if (type == 2) tm = 3;
            else if (type == 3) wm = 2;
            else if (type == 4) wm = 3;
            else if (type != 5) return;
            in.tm[idx] = tm;
            in.wm[idx] = wm;
            if (isFloat) ++floatMerged; else ++changeMerged;
        };
        void* farr = ReadPtr(extra, oFloat);
        if (PtrOk(farr) && IsArrayObj(farr)) {
            uint32_t n = ArrayLen(farr);
            if (n > 4096) n = 4096;
            for (uint32_t i = 0; i < n; ++i) {
                int v = *(const int*)((const char*)farr + 0x20 +
                                      i * 4);
                applyDyn((int)i, v, true);
            }
        }
        void* cdict = ReadPtr(extra, oChange);
        std::vector<std::pair<int, int>> pairs;
        if (PtrOk(cdict) && ReadIntDict(cdict, pairs))
            for (auto& pr : pairs) applyDyn(pr.first, pr.second,
                                            false);
    }
    return true;
}

// A rack slot's usable pixel from one routes walk: the pure
// pick in route order, advanced past candidates whose world
// position or projection is unusable (DragComputePoints'
// usability loop, per slot).
static bool AutoSlotPixel(const RackWalk& W, void* cam, int slot,
                          double& outPx, double& outPy,
                          int& outRoute) {
    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
    int start = 0;
    for (;;) {
        int pi = lab::PickDropTargetByIndex(
            W.set.cands.data(), (int)W.set.cands.size(), slot,
            start);
        if (pi < 0) return false;
        float wx = 0, wy = 0, wz = 0;
        if (!DragWorldPosOf(W.set.elems[(size_t)pi], wx, wy, wz)) {
            start = pi + 1;
            continue;
        }
        float sx = 0, sy = 0, sz = 0;
        if (!DragProject(cam, wx, wy, wz, sx, sy, sz) || sz <= 0) {
            start = pi + 1;
            continue;
        }
        double px = sx, py = sh - sy;
        if (px < 0 || px >= sw || py < 0 || py >= sh) {
            start = pi + 1;
            continue;
        }
        outPx = px;
        outPy = py;
        outRoute = W.set.routes[(size_t)pi];
        return true;
    }
}

// The verdict scan (fixed 4.7.45): the first PlayTilesAction
// at index >= fromIdx is the play under test; ALL of its
// PlayedWord entries are collected and handed to the pure
// lab::CheckPlayedWords. A single entry's Score is only that
// word's own score — the 4.7.44 run's FIX entry read 39
// ((4+1+8) x TW) of the 46 the game awarded, the cross words
// EF 5 + TI 2 making up the rest — so the awarded total is
// the SUM over the entries, and the check requires the
// planned word among them AND sum == prediction.
struct AutoVerdictScan {
    bool actionFound = false;  // a new PlayTilesAction landed
    bool wordFound = false;    // the planned word is an entry
    int awardedSum = 0;        // sum of ALL entries' scores
    int entries = 0;           // PlayedWord entry count
};

static AutoVerdictScan AutoScanVerdictSum(void* parcel,
                                          int fromIdx,
                                          const std::string& word) {
    AutoVerdictScan R;
    DragShared& D = g_drag;
    if (!PtrOk(parcel) || D.oParcelActions < 0) return R;
    void* actions = ReadPtr(parcel, D.oParcelActions);
    if (!PtrOk(actions)) return R;
    int count = 0;
    void* items = ListItems(actions, &count);
    if (!items) return R;
    static const char* kWordsNames[] = {
        "<WordsPlayed>k__BackingField", "_wordsPlayed"};
    static const char* kWordNames[] = {"<Word>k__BackingField",
                                       "_word"};
    static const char* kScoreNames[] = {"<Score>k__BackingField",
                                        "_score"};
    for (int i = fromIdx < 0 ? 0 : fromIdx; i < count; ++i) {
        void* a = ArrayElemPtr(items, (uint32_t)i);
        if (!PtrOk(a)) continue;
        std::string cn = Api().ObjClassFullName(a);
        if (cn.find("PlayTilesAction") == std::string::npos)
            continue;
        void* ac = Api().object_get_class(a);
        int oWords = LabOffAny(ac, kWordsNames, 2, 0x60,
                               "PlayTilesAction.WordsPlayed");
        void* words = ReadPtr(a, oWords);
        int wCount = 0;
        void* wItems = ListItems(words, &wCount);
        if (!wItems) continue;
        std::vector<std::pair<std::string, int>> entries;
        for (int wi = 0; wi < wCount && wi < 32; ++wi) {
            void* w = ArrayElemPtr(wItems, (uint32_t)wi);
            if (!PtrOk(w)) continue;
            void* wc = Api().object_get_class(w);
            int oWord = LabOffAny(wc, kWordNames, 2, 0x10,
                                  "PlayedWord.Word");
            int oScore = LabOffAny(wc, kScoreNames, 2, 0x28,
                                   "PlayedWord.Score");
            void* ws = ReadPtr(w, oWord);
            std::string played = ws ? Api().ReadString(ws) : "";
            entries.push_back({played, ReadInt(w, oScore)});
        }
        lab::PlayedWordsCheck chk =
            lab::CheckPlayedWords(entries, word);
        R.actionFound = true;
        R.wordFound = chk.found;
        R.awardedSum = chk.sum;
        R.entries = chk.entries;
        return R;
    }
    return R;
}

struct AutoState {
    int gen = -1;
    const void* sessionParcel = nullptr;
    // 4.7.47 session identity: the game's stable GameId,
    // captured at the arm's first live snapshot and
    // compared BY VALUE (lab::CheckSessionId) — the parcel
    // pointer churns when the opponent's move lands and
    // must never be compared. sessionParcel above is now
    // only the gone clock's "a session was established"
    // marker. An empty sessionId after live snapshots means
    // the id could not be read: session-change detection
    // is off then (sessionIdWarned latches its one log).
    std::string sessionId;
    std::string liveId;
    bool sessionIdWarned = false;
    std::string lastWhy;
    lab::DwellGate dwell;
    bool firePending = false;
    int64_t fireDueMs = 0;
    std::string fireSig;
    int stage = 0;  // 0 gate/fire, 1 verdict due, 2 done
    int64_t stageDueMs = 0;
    // Verdict context, captured at submit time.
    void* parcel = nullptr;
    std::string planWord;
    int predicted = 0;
    int actionsBefore = -1;
    // 4.7.46 every-turn loop: the arm plays successive
    // turns of the same session until the loop's stop
    // conditions end it. The cadence is read from the
    // config once, at arm start, and logged once per arm.
    lab::AutoplayLoop loop;
    int cadenceMs = lab::kAutoplayDefaultMs;
    bool cadenceLogged = false;
    // Recall context from the last cycle's hunt, for the
    // failure path (clear placed-but-unsubmitted tiles).
    void* svc = nullptr;
    bool recallFound = false;
    double recallPx = -1, recallPy = -1;
    int tilesPlaced = 0;
    // 4.7.48 live dictionary: the loaded Dawg's node array,
    // read once per session from the game's own objects
    // and cached here (the dictionary is constant per
    // game). dictOk = the chain resolved and the array
    // validated; dictOff latches when the first cycle
    // fires without a cache — the arm then behaves exactly
    // as 4.7.47 for its whole life.
    bool dictOk = false;
    bool dictOff = false;
    std::vector<uint32_t> dictNodes;
};
static AutoState g_autoState;

// Reads the game's actually-loaded dictionary once per
// session (4.7.48): BoardModel.GameDictionary ->
// DictionaryManager.DictionaryRepository (a DawgDictionary)
// -> its Dawg, then the Dawg's whole node array into the
// arm's cache. Every hop is pointer- and class-checked; any
// failure returns false and the caller retries on the next
// live snapshot (a game still setting up can have the
// manager momentarily unset). Validation: the node array's
// length must equal the Dawg's own _numNodes and be > 0 —
// a mismatch means the read cannot be trusted, so it counts
// as unreadable. On success the fingerprint line is written
// to the autoplay log: the two locale fields, the loaded
// node count, the shipped count for that locale, and
// whether they match — the datum that settles whether the
// phone's loaded bundle differs from the APK snapshot.
static bool AutoReadLiveDict(void* bm, AutoState& T) {
    AutoShared& A = g_auto;
    if (!PtrOk(bm) || A.oBmGameDict < 0 || A.oMgrRepo < 0 ||
        A.oDdDawg < 0 || A.oDdLocale < 0 || A.oDawgLocale < 0 ||
        A.oDawgNumNodes < 0 || A.oDawgNodes < 0)
        return false;
    void* mgr = ReadPtr(bm, A.oBmGameDict);
    if (!PtrOk(mgr) ||
        (A.kDictManager && !IsObjOf(mgr, A.kDictManager)))
        return false;
    void* repo = ReadPtr(mgr, A.oMgrRepo);
    if (!PtrOk(repo) ||
        (A.kDawgDict && !IsObjOf(repo, A.kDawgDict)))
        return false;
    void* dawg = ReadPtr(repo, A.oDdDawg);
    if (!PtrOk(dawg) || (A.kDawg && !IsObjOf(dawg, A.kDawg)))
        return false;
    const int dictLocale = ReadInt(repo, A.oDdLocale);
    const int dawgLocale = ReadInt(dawg, A.oDawgLocale);
    const int numNodes = ReadInt(dawg, A.oDawgNumNodes);
    void* nodesArr = ReadPtr(dawg, A.oDawgNodes);
    if (numNodes <= 0 || numNodes > 2000000 ||
        !PtrOk(nodesArr) || !IsArrayObj(nodesArr))
        return false;
    if ((int)ArrayLen(nodesArr) != numNodes) return false;
    // Il2CppArray<uint>: length @+0x18, elements @+0x20 —
    // the lab's established value-array read convention.
    const uint32_t* elems =
        (const uint32_t*)((const char*)nodesArr + 0x20);
    T.dictNodes.assign(elems, elems + numNodes);
    T.dictOk = true;
    const int expected = lab::ShippedDawgNumNodes(dictLocale);
    const int match =
        expected < 0 ? -1 : (numNodes == expected ? 1 : 0);
    LabWrite("autoplay",
             "autoplay: dict locale=%d dawgLocale=%d numNodes=%d "
             "expected=%d match=%d",
             dictLocale, dawgLocale, numNodes, expected, match);
    return true;
}

// The outcome of one hunt + solve + drag + submit cycle,
// shared by autoplay (one cycle per turn, 4.7.46) and
// speedtest (one cycle per ladder turn, 4.7.45). When the
// cycle returns
// false it ended before the submit tap; failKind then says
// how the caller should classify the ending:
//   1 = END-class — the environment or the solver stopped
//       the cycle (hunt miss, unreadable board, no legal
//       move, only blank moves, plan/geometry failure):
//       no rate verdict may be drawn from it;
//   2 = FAIL-class — the placement itself failed (a drag
//       abort inside the drag loop, or SubmitAvailable != 1
//       after placement).
struct AutoCycle {
    // Verdict context, valid once the submit tap was reached.
    void* parcel = nullptr;
    std::string word;
    int predicted = 0;
    int tiles = 0;        // tiles in the plan
    int tilesPlaced = 0;  // drags completed
    int actionsBefore = -1;
    int submitAfter = -1;  // SubmitAvailable after placement
    bool tapBuilt = false;  // the submit tap was constructed
    // Recall pick from this cycle's hunt (speedtest's
    // ladder and autoplay's failure path both use it).
    bool recallFound = false;
    std::string recallName;
    double recallPx = -1, recallPy = -1;
    int failKind = 0;
    std::string failReason;
};

// The whole fire sequence, run synchronously inside the tick
// (the dragtest fire blocks the same way): hunt, solve,
// plan, drags at stepMs, submit tap. Returns true when the
// submit tap was reached (the caller renders the verdict
// from the parcel Actions log); false fills C.failKind /
// C.failReason. Every step logs under `logId` — autoplay
// passes "autoplay" and its lines are the 4.7.44 ones.
static bool AutoRunCycle(const char* logId, const DragSnap& S,
                         int64_t stepMs, bool wantRecall,
                         AutoCycle& C,
                         const std::vector<uint32_t>* liveNodes =
                             nullptr,
                         bool blankPicker = false) {
    Core& R = CoreRef();
    AutoResolve();
    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
    // --- Geometry prep for the hunt's pixel projections ---
    std::vector<float> pos;
    std::vector<char> okf;
    std::string posSrc;
    DragCamPick camPick;
    bool haveCam =
        DragCollectPositions(S.svc, S.W * S.H, pos, okf, posSrc,
                             logId) &&
        DragPickCamera(pos, okf, S.W, S.H, camPick, logId);
    // --- Submit hunt ---
    void* scene = AutoFindBoardScene(logId);
    LabWrite(logId, "%s: boardscene=%p class=%s", logId, scene,
             PtrOk(scene) ? Api().ObjClassFullName(scene).c_str()
                          : "<null>");
    void* footerVM = nullptr;
    void* boardVM = nullptr;
    if (PtrOk(scene)) {
        if (g_auto.oSceneFooterVM >= 0)
            footerVM = ReadPtr(scene, g_auto.oSceneFooterVM);
        if (g_auto.oSceneBoardVM >= 0)
            boardVM = ReadPtr(scene, g_auto.oSceneBoardVM);
    }
    LabWrite(logId,
             "%s: boardvm=%p footervm=%p footerclass=%s", logId,
             boardVM, footerVM,
             PtrOk(footerVM)
                 ? Api().ObjClassFullName(footerVM).c_str()
                 : "<null>");
    AutoFooterPicks hunt = AutoHuntFooter(
        footerVM, haveCam ? camPick.cam : nullptr, logId,
        wantRecall);
    const AutoSubmitPick& pick = hunt.submit;
    LabWrite(logId, "%s: hunt nodes=%d candidates=%d", logId,
             pick.nodes, pick.candidates);
    C.recallFound = hunt.recallFound;
    C.recallName = hunt.recallName;
    C.recallPx = hunt.recallPx;
    C.recallPy = hunt.recallPy;
    if (wantRecall) {
        if (hunt.recallFound)
            LabWrite(logId,
                     "%s: recall node='%s' pixel=(%.1f,%.1f)",
                     logId, hunt.recallName.c_str(), hunt.recallPx,
                     hunt.recallPy);
        else
            LabWrite(logId, "%s: recall node not identified",
                     logId);
    }
    if (!pick.found) {
        LabWrite(logId,
                 "%s: ABORT submit button not identified", logId);
        C.failKind = 1;
        C.failReason = "submit button not identified";
        return false;
    }
    LabWrite(logId,
             "%s: submit node='%s' depth=%d "
             "pixel=(%.1f,%.1f)",
             logId, pick.name.c_str(), pick.depth, pick.px,
             pick.py);
    // --- Solve ---
    solver::BoardIn boardIn;
    std::vector<int> letters;
    std::vector<char> blanks;
    std::vector<int> boardOverrides;
    if (!AutoReadTiles(S.parcel, S.W, S.H, letters, blanks,
                       boardOverrides)) {
        LabWrite(logId,
                 "%s: ABORT board tiles unreadable at "
                 "solve time",
                 logId);
        C.failKind = 1;
        C.failReason = "board tiles unreadable at solve time";
        return false;
    }
    for (int i = 0; i < S.W * S.H; ++i) {
        boardIn.letter[i] = letters[i];
        boardIn.blank[i] = blanks[i] ? 1 : 0;
        boardIn.scoreOverride[i] = boardOverrides[i];
    }
    int floatMerged = 0, changeMerged = 0;
    std::string bfail;
    if (!AutoBuildBoard(S, boardIn, floatMerged, changeMerged,
                        bfail)) {
        LabWrite(logId, "%s: ABORT board build failed (%s)",
                 logId, bfail.c_str());
        C.failKind = 1;
        C.failReason = "board build failed";
        return false;
    }
    LabWrite(logId,
             "%s: premiums merged floating=%d changing=%d", logId,
             floatMerged, changeMerged);
    int blockedN = AutoMarkBlockedSquares(S.svc, S.W * S.H,
                                          boardIn);
    if (blockedN > 0)
        LabWrite(logId, "%s: blocked squares=%d", logId,
                 blockedN);
    void* header = ReadPtr(S.bm, R.oBmGameHeader);
    int locale = (PtrOk(header) && R.oHeaderLocale >= 0)
                     ? ReadInt(header, R.oHeaderLocale)
                     : -1;
    int dict = locale == 2 ? 0 : locale == 10 ? 1 : locale == 1
                                                        ? 2
                                                        : -1;
    if (dict < 0) {
        LabWrite(logId, "%s: ABORT unsupported locale=%d", logId,
                 locale);
        C.failKind = 1;
        C.failReason = "unsupported locale";
        return false;
    }
    // Rack strings -> the solver's tile encoding (letter
    // index 0..25; -1 = blank, the solver's wildcard). A
    // blank is a valid rack entry (empty string, or the
    // single-space string the parcel rack uses — 4.7.49);
    // only a genuinely unreadable entry aborts the arm.
    std::vector<int> rackTiles;
    int badRackTile = -1;
    if (!lab::RackTilesForSolver(S.rack, rackTiles,
                                 &badRackTile)) {
        LabWrite(logId,
                 "%s: ABORT rack tile '%s' unreadable", logId,
                 S.rack[badRackTile].c_str());
        C.failKind = 1;
        C.failReason = "rack tile unreadable";
        return false;
    }
    // Adventure golden rack overrides (5.0.0-lab.4): the
    // parcel route — the dump holds no rack Tile objects
    // (see V2GoldenRackOverrides). Logged per solve in
    // Adventure so the first device log settles the route.
    std::vector<int> rackOverride;
    {
        std::string parcelStr, matchStr;
        if (V2GoldenRackOverrides(S, rackTiles, rackOverride,
                                  parcelStr, matchStr)) {
            LabWrite(logId,
                     "%s: golden rack parcel=%s "
                     "tileOverrides=<none: rack carries no "
                     "Tile objects (List<string>)>",
                     logId, parcelStr.c_str());
            if (!matchStr.empty())
                LabWrite(logId, "%s: golden rack matched%s",
                         logId, matchStr.c_str());
        } else {
            rackOverride.assign(rackTiles.size(), -1);
        }
    }
    solver::Solver engine;
    std::vector<solver::Move> moves = engine.SolveWithDawg(
        boardIn, rackTiles, rackOverride, 50,
        solver::DawgForDict(dict));
    LabWrite(logId, "%s: solve locale=%d dict=%s moves=%d",
             logId, locale, solver::DictBundleName(dict),
             (int)moves.size());
    if (moves.empty()) {
        LabWrite(logId, "%s: no moves found - arm ends", logId);
        C.failKind = 1;
        C.failReason = "no legal move";
        return false;
    }
    // The ranked list's uses strings, for the blank rule
    // (lab::FirstBlankFreeMove).
    std::vector<std::string> moveUses;
    moveUses.reserve(moves.size());
    for (auto& m : moves) moveUses.push_back(m.uses);
    const solver::Move* chosen = nullptr;
    // Blank letter picker routing (4.7.51, autoplay
    // only): the picker path fires when the solver's TOP
    // move spends the blank exactly once and — with the
    // live check on — the loaded dictionary accepts that
    // move (its livecheck line is logged here, in the
    // usual format). A top move spending the blank twice,
    // or one the live check rejects, falls through to the
    // unchanged blank-rule selection below; topDoubleBlank
    // remembers the double spend so an arm that ends for
    // lack of a blank-free move names it.
    bool pickerMove = false;
    bool topDoubleBlank = false;
    if (blankPicker && lab::MoveUsesBlank(moves[0].uses)) {
        int spends = (int)lab::BlankAssignedLetters(
                         moves[0].uses)
                         .size();
        bool topPasses = true;
        if (liveNodes) {
            lab::LiveMoveCheck chk =
                lab::CheckMoveAgainstLiveDawg(
                    liveNodes->data(), liveNodes->size(),
                    boardIn.letter, S.W, S.H, moves[0].word,
                    moves[0].row, moves[0].col, moves[0].down);
            LabWrite(logId,
                     "%s: livecheck word=%s member=%d "
                     "crosses=%s verdict=%s",
                     logId, moves[0].word.c_str(),
                     chk.mainMember ? 1 : 0,
                     chk.CrossesLog().c_str(),
                     chk.AllMember() ? "pass" : "fail");
            topPasses = chk.AllMember();
            if (!topPasses)
                LabWrite(logId,
                         "%s: livecheck REJECTED word=%s - "
                         "trying next move",
                         logId, moves[0].word.c_str());
        }
        if (lab::RouteBlankTopMove(spends,
                                   liveNodes != nullptr,
                                   topPasses) ==
            lab::BlankTopRoute::kPickerPath) {
            pickerMove = true;
        } else if (spends >= 2) {
            topDoubleBlank = true;
            LabWrite(logId,
                     "%s: top move %s uses the wild card "
                     "twice - falling back to blank-free "
                     "moves",
                     logId, moves[0].word.c_str());
        }
    }
    if (pickerMove) {
        chosen = &moves[0];
    } else if (liveNodes) {
        // Live dictionary walk (4.7.48, autoplay only): the
        // blank rule first — blank moves are never
        // candidates — then each remaining candidate in
        // rank order is tested against the game's loaded
        // DAWG (main word + every cross word) and the first
        // one the loaded dictionary accepts is played.
        bool anyBlankFree =
            lab::FirstBlankFreeMove(moveUses) >= 0;
        for (auto& m : moves) {
            if (lab::MoveUsesBlank(m.uses)) continue;
            lab::LiveMoveCheck chk =
                lab::CheckMoveAgainstLiveDawg(
                    liveNodes->data(), liveNodes->size(),
                    boardIn.letter, S.W, S.H, m.word, m.row,
                    m.col, m.down);
            LabWrite(logId,
                     "%s: livecheck word=%s member=%d "
                     "crosses=%s verdict=%s",
                     logId, m.word.c_str(),
                     chk.mainMember ? 1 : 0,
                     chk.CrossesLog().c_str(),
                     chk.AllMember() ? "pass" : "fail");
            if (chk.AllMember()) {
                chosen = &m;
                break;
            }
            LabWrite(logId,
                     "%s: livecheck REJECTED word=%s - trying "
                     "next move",
                     logId, m.word.c_str());
        }
        if (!anyBlankFree) {
            LabWrite(logId,
                     "%s: all %d moves use a blank - arm ends",
                     logId, (int)moves.size());
            C.failKind = 1;
            C.failReason =
                (blankPicker && topDoubleBlank)
                    ? "top move uses the wild card twice"
                    : "solver found only blank moves";
            return false;
        }
        if (!chosen) {
            C.failKind = 1;
            C.failReason = "no move passes the live dictionary";
            return false;
        }
    } else {
        int pick = lab::FirstBlankFreeMove(moveUses);
        if (pick >= 0) chosen = &moves[pick];
        if (!chosen) {
            LabWrite(logId,
                     "%s: all %d moves use a blank - arm ends",
                     logId, (int)moves.size());
            C.failKind = 1;
            C.failReason =
                (blankPicker && topDoubleBlank)
                    ? "top move uses the wild card twice"
                    : "solver found only blank moves";
            return false;
        }
    }
    if (chosen != &moves[0] && lab::MoveUsesBlank(moves[0].uses))
        LabWrite(logId,
                 "%s: top move %s score=%d uses a blank - "
                 "using %s score=%d instead",
                 logId, moves[0].word.c_str(), moves[0].score,
                 chosen->word.c_str(), chosen->score);
    std::vector<lab::AutoDragStep> steps;
    std::string pfail;
    if (!lab::PlanMoveDrags(letters.data(), S.W, S.H, chosen->word,
                            chosen->row, chosen->col, chosen->down,
                            chosen->uses, rackTiles, steps, pfail)) {
        LabWrite(logId, "%s: ABORT plan failed (%s)", logId,
                 pfail.c_str());
        C.failKind = 1;
        C.failReason = "plan failed";
        return false;
    }
    std::string detail;
    for (auto& st : steps) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s%c@%d from slot %d",
                      detail.empty() ? "" : " ", 'A' + st.letter,
                      st.boardIdx, st.rackSlot);
        detail += buf;
    }
    LabWrite(logId, "%s: plan word=%s score=%d tiles=%d [%s]",
             logId, chosen->word.c_str(), chosen->score,
             (int)steps.size(), detail.c_str());
    V2LogOverridePremium(*chosen, boardIn, S.W, logId);
    C.word = chosen->word;
    C.predicted = chosen->score;
    C.tiles = (int)steps.size();
    C.parcel = S.parcel;
    // --- Geometry: square pixels + plan-time rack pixels ---
    std::vector<double> sqPx(steps.size(), 0), sqPy(steps.size(), 0);
    for (size_t i = 0; i < steps.size(); ++i) {
        int idx = steps[i].boardIdx;
        if (idx < 0 || idx >= S.W * S.H || !okf[idx]) {
            LabWrite(logId,
                     "%s: ABORT square idx=%d has no live "
                     "position",
                     logId, idx);
            C.failKind = 1;
            C.failReason = "target square has no live position";
            return false;
        }
        float sx = 0, sy = 0, sz = 0;
        if (!haveCam ||
            !DragProject(camPick.cam, pos[idx * 3], pos[idx * 3 + 1],
                         pos[idx * 3 + 2], sx, sy, sz) ||
            sz <= 0) {
            LabWrite(logId,
                     "%s: ABORT square idx=%d projection "
                     "failed",
                     logId, idx);
            C.failKind = 1;
            C.failReason = "target square projection failed";
            return false;
        }
        sqPx[i] = sx;
        sqPy[i] = sh - sy;
        if (sqPx[i] < 0 || sqPx[i] >= sw || sqPy[i] < 0 ||
            sqPy[i] >= sh) {
            LabWrite(logId,
                     "%s: ABORT square idx=%d projects "
                     "off-screen",
                     logId, idx);
            C.failKind = 1;
            C.failReason = "target square projects off-screen";
            return false;
        }
        LabWrite(logId,
                 "%s: point step=%d letter=%c square idx=%d "
                 "world=(%.2f,%.2f,%.2f) pixel=(%.1f,%.1f)",
                 logId, (int)i, 'A' + steps[i].letter, idx,
                 pos[idx * 3], pos[idx * 3 + 1], pos[idx * 3 + 2],
                 sqPx[i], sqPy[i]);
    }
    RackWalk planWalk;
    RackWalkRoutes(planWalk);
    int planR1 = planWalk.r1Count;
    int planCand = (int)planWalk.set.cands.size();
    LabWrite(logId, "%s: rack walk plan route1=%d candidates=%d",
             logId, planR1, planCand);
    std::map<int, std::pair<double, double>> slotPx;
    for (size_t i = 0; i < steps.size(); ++i) {
        int slot = steps[i].rackSlot;
        if (slotPx.count(slot)) continue;
        double px = 0, py = 0;
        int route = 0;
        if (!haveCam ||
            !AutoSlotPixel(planWalk, camPick.cam, slot, px, py,
                           route)) {
            LabWrite(logId,
                     "%s: ABORT rack slot %d has no usable "
                     "drop target",
                     logId, slot);
            C.failKind = 1;
            C.failReason = "rack slot has no usable drop target";
            return false;
        }
        slotPx[slot] = {px, py};
        LabWrite(logId,
                 "%s: point rack slot=%d pixel=(%.1f,%.1f) "
                 "src=route%d",
                 logId, slot, px, py, route);
    }
    // --- Blank letter picker (4.7.51, autoplay only) ---
    // The chosen move spends the blank exactly once: drag
    // its non-blank tiles in plan order, then the blank
    // LAST; deep-walk the picker's Grid; identify the
    // needed letter's button; tap it; then submit through
    // this block's own submit tail (the caller's verdict
    // judges the play as usual). Drag aborts keep the
    // existing failure semantics (failKind 2, so the
    // caller's recall path applies). Identification
    // failure and a post-tap SubmitAvailable != 1 end the
    // arm with failKind 1 — no submit, no recall, the
    // tiles stay placed.
    if (pickerMove) {
        char need = lab::BlankAssignedLetters(chosen->uses)[0];
        LabWrite(logId,
                 "%s: blank picker - top move %s uses the "
                 "wild card as %c",
                 logId, chosen->word.c_str(), need);
        std::vector<int> order = lab::BlankProbeDragOrder(steps);
        for (size_t k = 0; k < order.size(); ++k) {
            int si = order[k];
            int slot = steps[si].rackSlot;
            RackWalk W2;
            RackWalkRoutes(W2);
            if (W2.r1Count != planR1 ||
                (int)W2.set.cands.size() != planCand) {
                LabWrite(logId,
                         "%s: ABORT before drag %d - "
                         "drop-target list changed (route1 "
                         "%d->%d, candidates %d->%d); %d "
                         "tile(s) already placed stay placed",
                         logId, (int)k, planR1, W2.r1Count,
                         planCand, (int)W2.set.cands.size(),
                         (int)k);
                C.failKind = 2;
                C.failReason =
                    "drag abort: drop-target list changed";
                return false;
            }
            double px = 0, py = 0;
            int route = 0;
            if (!AutoSlotPixel(W2, camPick.cam, slot, px, py,
                               route)) {
                LabWrite(logId,
                         "%s: ABORT before drag %d - rack "
                         "slot %d no longer has a usable "
                         "target; %d tile(s) already placed "
                         "stay placed",
                         logId, (int)k, slot, (int)k);
                C.failKind = 2;
                C.failReason =
                    "drag abort: rack slot no longer usable";
                return false;
            }
            double planX = slotPx[slot].first,
                   planY = slotPx[slot].second;
            if (!lab::PixelDriftOk(px, py, planX, planY, 6.0)) {
                LabWrite(logId,
                         "%s: ABORT before drag %d - rack "
                         "slot %d moved (plan (%.1f,%.1f) "
                         "now (%.1f,%.1f)); %d tile(s) "
                         "already placed stay placed",
                         logId, (int)k, slot, planX, planY, px,
                         py, (int)k);
                C.failKind = 2;
                C.failReason = "drag abort: rack slot moved";
                return false;
            }
            DragGestureResult G = DragFireGesture(
                (float)px, (float)py, (float)sqPx[si],
                (float)sqPy[si], steps[si].boardIdx, logId,
                stepMs);
            if (!G.built) {
                LabWrite(logId,
                         "%s: ABORT drag %d construction "
                         "FAILED at %s; %d tile(s) already "
                         "placed stay placed",
                         logId, (int)k, G.fail ? G.fail : "?",
                         (int)k);
                C.failKind = 2;
                C.failReason =
                    "drag abort: drag construction failed";
                return false;
            }
            C.tilesPlaced = (int)k + 1;
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1000));
            int sa = DragSubmitAvailable(S.svc);
            LabWrite(logId,
                     "%s: drag %d/%d letter=%c slot=%d -> "
                     "idx=%d submitAvailable=%d",
                     logId, (int)k + 1, (int)order.size(),
                     'A' + steps[si].letter, slot,
                     steps[si].boardIdx, sa);
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1500));
        int submit0 = DragSubmitAvailable(S.svc);
        LabWrite(logId,
                 "%s: blank picker submitAvailable=%d after "
                 "blank drop",
                 logId, submit0);
        LabShotRequest(logId, S.parcel, "picker|" + S.sig);
        std::vector<lab::PickerCandidate> cands;
        bool gridFound = AutoPickerDeepWalk(
            logId, haveCam ? camPick.cam : nullptr, cands);
        lab::PickerPick pk;
        if (gridFound)
            pk = lab::IdentifyPickerLetter(cands, need);
        if (!pk.found) {
            LabWrite(logId,
                     "%s: picker letter=%c not identified "
                     "(grid found=%d, candidates=%d) - arm "
                     "ends, tiles stay placed",
                     logId, need, gridFound ? 1 : 0,
                     (int)cands.size());
            C.failKind = 1;
            C.failReason = "picker letter not identified";
            return false;
        }
        const lab::PickerCandidate& btn = cands[pk.index];
        LabWrite(logId,
                 "%s: picker letter=%c method=%s name='%s' "
                 "pixel=(%.1f,%.1f)",
                 logId, need, pk.method, btn.name.c_str(),
                 btn.px, btn.py);
        DragTapResult PTR =
            DragFireTap((float)btn.px, (float)btn.py, logId);
        LabWrite(logId,
                 "%s: picker tap built=%d downRet=%d "
                 "upRet=%d fail=%s",
                 logId, PTR.built ? 1 : 0, PTR.downRet ? 1 : 0,
                 PTR.upRet ? 1 : 0, PTR.fail ? PTR.fail : "-");
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1500));
        int submit = DragSubmitAvailable(S.svc);
        C.submitAfter = submit;
        if (submit != 1) {
            LabWrite(logId,
                     "%s: STOP submitAvailable=%d after "
                     "picker tap",
                     logId, submit);
            char rb[64];
            std::snprintf(rb, sizeof(rb),
                          "submitAvailable=%d after picker tap",
                          submit);
            C.failKind = 1;
            C.failReason = rb;
            return false;
        }
        C.actionsBefore = DragActionsCount(S.parcel);
        DragTapResult TR = DragFireTap((float)pick.px,
                                       (float)pick.py, logId);
        C.tapBuilt = TR.built;
        LabWrite(logId,
                 "%s: submit tap built=%d downRet=%d "
                 "upRet=%d fail=%s",
                 logId, TR.built ? 1 : 0, TR.downRet ? 1 : 0,
                 TR.upRet ? 1 : 0, TR.fail ? TR.fail : "-");
        LabShotRequest(logId, S.parcel, "submitted|" + S.sig);
        return true;
    }
    // --- Drags ---
    for (size_t i = 0; i < steps.size(); ++i) {
        int slot = steps[i].rackSlot;
        RackWalk W2;
        RackWalkRoutes(W2);
        if (W2.r1Count != planR1 ||
            (int)W2.set.cands.size() != planCand) {
            LabWrite(logId,
                     "%s: ABORT before drag %d - "
                     "drop-target list changed (route1 %d->%d, "
                     "candidates %d->%d); %d tile(s) already "
                     "placed stay placed",
                     logId, (int)i, planR1, W2.r1Count, planCand,
                     (int)W2.set.cands.size(), (int)i);
            C.failKind = 2;
            C.failReason = "drag abort: drop-target list changed";
            return false;
        }
        double px = 0, py = 0;
        int route = 0;
        if (!AutoSlotPixel(W2, camPick.cam, slot, px, py, route)) {
            LabWrite(logId,
                     "%s: ABORT before drag %d - rack slot "
                     "%d no longer has a usable target; %d "
                     "tile(s) already placed stay placed",
                     logId, (int)i, slot, (int)i);
            C.failKind = 2;
            C.failReason = "drag abort: rack slot no longer usable";
            return false;
        }
        double planX = slotPx[slot].first, planY = slotPx[slot].second;
        if (!lab::PixelDriftOk(px, py, planX, planY, 6.0)) {
            LabWrite(logId,
                     "%s: ABORT before drag %d - rack slot "
                     "%d moved (plan (%.1f,%.1f) now (%.1f,%.1f)); "
                     "%d tile(s) already placed stay placed",
                     logId, (int)i, slot, planX, planY, px, py,
                     (int)i);
            C.failKind = 2;
            C.failReason = "drag abort: rack slot moved";
            return false;
        }
        DragGestureResult G =
            DragFireGesture((float)px, (float)py, (float)sqPx[i],
                            (float)sqPy[i], steps[i].boardIdx,
                            logId, stepMs);
        if (!G.built) {
            LabWrite(logId,
                     "%s: ABORT drag %d construction FAILED "
                     "at %s; %d tile(s) already placed stay "
                     "placed",
                     logId, (int)i, G.fail ? G.fail : "?",
                     (int)i);
            C.failKind = 2;
            C.failReason = "drag abort: drag construction failed";
            return false;
        }
        C.tilesPlaced = (int)i + 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        int submit = DragSubmitAvailable(S.svc);
        LabWrite(logId,
                 "%s: drag %d/%d letter=%c slot=%d -> "
                 "idx=%d submitAvailable=%d",
                 logId, (int)i + 1, (int)steps.size(),
                 'A' + steps[i].letter, slot, steps[i].boardIdx,
                 submit);
    }
    // --- Submit ---
    int submit = DragSubmitAvailable(S.svc);
    C.submitAfter = submit;
    if (submit != 1) {
        LabWrite(logId,
                 "%s: STOP submitAvailable=%d after "
                 "placement",
                 logId, submit);
        LabShotRequest(logId, S.parcel, "stop|" + S.sig);
        char rb[64];
        std::snprintf(rb, sizeof(rb),
                      "submitAvailable=%d after placement", submit);
        C.failKind = 2;
        C.failReason = rb;
        return false;
    }
    C.actionsBefore = DragActionsCount(S.parcel);
    DragTapResult TR = DragFireTap((float)pick.px, (float)pick.py,
                                   logId);
    C.tapBuilt = TR.built;
    LabWrite(logId,
             "%s: submit tap built=%d downRet=%d upRet=%d "
             "fail=%s",
             logId, TR.built ? 1 : 0, TR.downRet ? 1 : 0,
             TR.upRet ? 1 : 0, TR.fail ? TR.fail : "-");
    LabShotRequest(logId, S.parcel, "submitted|" + S.sig);
    return true;
}

// After a failed turn: clear the placed-but-unsubmitted
// tiles with a V2 tap on the recall node the cycle's hunt
// identified, wait ~1.5 s, and log the post-recall
// SubmitAvailable — speedtest's recall logic, under the
// autoplay tag. Skipped, with the reason logged, when the
// play was already submitted (no tiles are placed then;
// the same button would only shuffle the rack), when no
// tiles were placed, or when the hunt did not identify a
// recall node (nothing is tapped then).
static void AutoplayRecall(void* svc, int tilesPlaced,
                           bool recallFound, double px, double py,
                           bool playSubmitted) {
    if (playSubmitted) {
        LabWrite("autoplay",
                 "autoplay: recall skipped - the play was "
                 "already submitted");
        return;
    }
    if (tilesPlaced <= 0) {
        LabWrite("autoplay",
                 "autoplay: recall skipped - no tiles were "
                 "placed");
        return;
    }
    if (!recallFound) {
        LabWrite("autoplay",
                 "autoplay: recall node not identified - "
                 "placed tiles left as-is");
        return;
    }
    DragTapResult TR =
        DragFireTap((float)px, (float)py, "autoplay");
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    int sa = DragSubmitAvailable(svc);
    LabWrite("autoplay",
             "autoplay: recall tap built=%d downRet=%d "
             "upRet=%d fail=%s submitAvailable=%d",
             TR.built ? 1 : 0, TR.downRet ? 1 : 0,
             TR.upRet ? 1 : 0, TR.fail ? TR.fail : "-", sa);
}

// One turn of the every-turn loop (4.7.46): a full cycle at
// the arm's fixed cadence; the verdict observation is
// deferred to the tick (stage 1), as in 4.7.44, with the
// summing verdict scan. A cycle that ends before the
// submit tap stops the arm — END-class reasons (hunt miss,
// unreadable state, no legal move, only blank moves) end
// it directly; FAIL-class reasons (a drag abort,
// SubmitAvailable != 1) recall the placed tiles first. A
// failure never cascades into the next turn.
static void AutoplayFire(AutoState& T, const DragSnap& S) {
    AutoCycle C;
    if (!AutoRunCycle("autoplay", S, T.cadenceMs, true, C,
                      T.dictOk ? &T.dictNodes : nullptr,
                      true)) {
        if (C.failKind == 2)
            AutoplayRecall(S.svc, C.tilesPlaced, C.recallFound,
                           C.recallPx, C.recallPy, false);
        LabWrite("autoplay", "autoplay: END reason=%s",
                 C.failReason.c_str());
        T.loop.NoteStop();
        T.stage = 2;
        return;
    }
    T.parcel = C.parcel;
    T.svc = S.svc;
    T.planWord = C.word;
    T.predicted = C.predicted;
    T.actionsBefore = C.actionsBefore;
    T.recallFound = C.recallFound;
    T.recallPx = C.recallPx;
    T.recallPy = C.recallPy;
    T.tilesPlaced = C.tilesPlaced;
    T.stage = 1;
    T.stageDueMs = LabNowMs() + 2500;
}

static void AutoplayTick() {
    AutoState& T = g_autoState;
    int gen = LabArmGeneration();
    if (T.gen != gen) {
        T = AutoState();
        T.gen = gen;
        T.cadenceMs = g_autoplayMs.load();
    }
    int64_t now = LabNowMs();
    if (T.stage == 2) return;
    if (!T.cadenceLogged) {
        LabWrite("autoplay", "autoplay: cadence ms=%d",
                 T.cadenceMs);
        T.cadenceLogged = true;
    }
    if (T.stage == 1) {
        if (now < T.stageDueMs) return;
        int after = DragActionsCount(T.parcel);
        AutoVerdictScan V = AutoScanVerdictSum(
            T.parcel, T.actionsBefore, T.planWord);
        if (V.actionFound && V.wordFound &&
            V.awardedSum == T.predicted) {
            LabWrite("autoplay",
                     "autoplay: VERDICT submitted=1 word=%s "
                     "awarded=%d (entries=%d) predicted=%d",
                     T.planWord.c_str(), V.awardedSum, V.entries,
                     T.predicted);
            LabShotRequest("autoplay", T.parcel,
                           "verdict|" + T.planWord);
            bool capped = T.loop.NoteTurnComplete();
            LabWrite("autoplay",
                     "autoplay: turn %d complete word=%s "
                     "awarded=%d",
                     T.loop.turns, T.planWord.c_str(),
                     V.awardedSum);
            if (capped) {
                LabWrite("autoplay",
                         "autoplay: END reason=turn cap reached");
                T.stage = 2;
                return;
            }
            // Loop back to the wait state: the bot plays,
            // then the next local turn fires the next cycle.
            T.stage = 0;
            T.dwell.Reset();
            T.firePending = false;
            T.lastWhy.clear();
            return;
        }
        // A failed verdict stops the arm (never cascades).
        V2ScoreMismatchNotify();
        std::string reason;
        if (V.actionFound) {
            LabWrite("autoplay",
                     "autoplay: VERDICT submitted=0 wordFound=%d "
                     "awarded=%d (entries=%d) predicted=%d "
                     "actions %d->%d",
                     V.wordFound ? 1 : 0, V.awardedSum, V.entries,
                     T.predicted, T.actionsBefore, after);
            if (!V.wordFound) {
                reason = "word absent from the submitted action";
            } else {
                char buf[96];
                std::snprintf(buf, sizeof(buf),
                              "score mismatch awarded=%d "
                              "predicted=%d",
                              V.awardedSum, T.predicted);
                reason = buf;
            }
        } else {
            LabWrite("autoplay",
                     "autoplay: VERDICT submitted=0 actions %d->%d",
                     T.actionsBefore, after);
            reason = "no new action after submit tap";
        }
        LabShotRequest("autoplay", T.parcel,
                       "verdict|" + T.planWord);
        AutoplayRecall(T.svc, T.tilesPlaced, T.recallFound,
                       T.recallPx, T.recallPy, V.actionFound);
        LabWrite("autoplay", "autoplay: END reason=%s",
                 reason.c_str());
        T.loop.NoteStop();
        T.stage = 2;
        return;
    }
    DragSnap S = DragSnapshot();
    // Session bookkeeping for the loop's stop conditions,
    // ahead of the live gate: the snapshot resolves the
    // session parcel and game id even on the bot's turn
    // (DragSnapshot reads them before the turn check), so
    // a different game id is a session change and a
    // missing parcel runs the 60 s game-gone clock. A
    // bot's turn keeps both resolvable, so waiting out the
    // bot never counts as gone time. The identity compared
    // here is the game's stable GameId, NEVER the parcel
    // pointer (4.7.47): the game swaps in a fresh parcel
    // object for the SAME game when the opponent's move
    // lands, and the 4.7.46 pointer comparison ended the
    // arm on the first bot turn. An unreadable id on a
    // snapshot is not a change (CheckSessionId).
    if (lab::CheckSessionId(T.sessionId, S.gameId) ==
        lab::SessionIdCheck::Changed) {
        LabWrite("autoplay",
                 "autoplay: END reason=game session changed");
        T.loop.NoteStop();
        T.stage = 2;
        return;
    }
    if (T.loop.ObserveGone(T.sessionParcel != nullptr,
                           !PtrOk(S.parcel), now)) {
        LabWrite("autoplay",
                 "autoplay: END reason=game no longer live");
        T.stage = 2;
        return;
    }
    if (!S.live) {
        if (T.lastWhy != S.why) {
            LabWrite("autoplay", "autoplay: waiting (%s)",
                     S.why.c_str());
            T.lastWhy = S.why;
        }
        T.dwell.Reset();
        T.firePending = false;
        return;
    }
    // v2: Adventure sessions run through the same placement
    // input path (same board stack) — implemented, but marked
    // UNTESTED-in-Adventure in the diagnostics and the menu
    // (the Stage 1 lab autoplay excluded Adventure sessions).
    AutoResolve();
    Core& R = CoreRef();
    void* progress = ReadPtr(S.bm, R.oBmProgress);
    V2SetAdventureSession(
        g_auto.kAdvModule &&
        LabFindModule(progress, g_auto.kAdvModule) != nullptr);
    T.lastWhy.clear();
    T.sessionParcel = S.parcel;
    // Session capture (4.7.47): the first live snapshot
    // with a readable GameId fixes the arm's session and
    // logs it; the live path re-dwells when the id it
    // dwells on changes (in practice the first capture —
    // a later different id ends the arm in the pre-gate
    // check above). Parcel pointer changes alone do
    // neither. If the id never reads, log that once and
    // leave session-change detection off.
    if (!S.gameId.empty() && T.liveId != S.gameId) {
        if (T.sessionId.empty()) {
            T.sessionId = S.gameId;
            LabWrite("autoplay", "autoplay: session id=%s",
                     T.sessionId.c_str());
        }
        T.liveId = S.gameId;
        T.dwell.Reset();
        T.firePending = false;
    }
    if (S.gameId.empty() && !T.sessionIdWarned) {
        T.sessionIdWarned = true;
        LabWrite("autoplay",
                 "autoplay: session id unavailable - "
                 "session-change detection off");
    }
    // Live dictionary capture (4.7.48): read the loaded
    // Dawg once per session, retrying on live snapshots
    // until the chain resolves (a game still setting up
    // can have it momentarily unset). Success logs the
    // fingerprint inside AutoReadLiveDict; the cache then
    // serves every turn of the session.
    if (!T.dictOk && !T.dictOff) AutoReadLiveDict(S.bm, T);
    if (T.firePending) {
        if (S.sig != T.fireSig) {
            LabWrite("autoplay",
                     "autoplay: state changed inside the "
                     "unchanged window - re-dwelling (no fire)");
            T.firePending = false;
            T.dwell.Reset();
            return;
        }
        if (now < T.fireDueMs) return;
        T.firePending = false;
        // The first cycle is about to fire: if the live
        // dictionary never resolved, latch the check off
        // for the whole arm (logged once) and behave
        // exactly as 4.7.47.
        if (!T.dictOk && !T.dictOff) {
            T.dictOff = true;
            LabWrite("autoplay",
                     "autoplay: dict chain unreadable - "
                     "livecheck off");
        }
        AutoplayFire(T, S);
        return;
    }
    T.dwell.Observe(S.sig, now);
    if (!T.dwell.Ready(now, 3000)) return;
    if (g_surfaceW.load() <= 0 || g_surfaceH.load() <= 0) return;
    std::string rackStr;
    for (size_t i = 0; i < S.rack.size(); ++i) {
        if (i) rackStr += ",";
        rackStr += S.rack[i].empty() ? std::string("_") : S.rack[i];
    }
    LabWrite("autoplay",
             "autoplay: BEFORE board=%s rack=[%s] rackSrc=%s "
             "submit=%d actions=%d surface=%dx%d",
             S.boardStr.c_str(), rackStr.c_str(), S.rackSrc.c_str(),
             S.submit, S.actions, g_surfaceW.load(),
             g_surfaceH.load());
    LabShotRequest("autoplay", S.parcel, "before|" + S.sig);
    T.fireSig = S.sig;
    T.firePending = true;
    T.fireDueMs = now + 3000;
}

// ---- speedtest (4.7.45) ----
// Brandon's direction (2026-11-30): "we were gonna try to
// do that earlier but we paused that. Do it for this
// version. Test multiple speed rates, one after the other,
// in increments of 5, until it couldnt place the word" —
// the drag-speed ladder for the placement gesture, on the
// device-proven 4.7.44 autoplay machinery. ONE arm plays
// the whole ladder across successive turns of ONE plain
// placement game (bot turns intervene): each turn re-hunts
// the Submit + recall nodes, solves, drags the planned word
// at the turn's rate — the rate is ONLY the drag gesture's
// MOVE interval (lab::SpeedLadder: 45, 40, ..., 5 ms; the
// 50 ms rate is already device-proven, and the gesture's
// 18 MOVEs + 250 ms pre-UP hold never change) — taps
// Submit, and renders the fixed summing verdict:
//   PASS (planned word among the new action's entries AND
//     the summed awarded score == prediction) advances to
//     the next faster rate; a pass at 5 ms logs
//     "speedtest: FLOOR <=5 all rates passed" and ends.
//   FAIL (SubmitAvailable != 1 after placement, no new
//     action, word absent, sum mismatch, any drag abort)
//     recalls the placed tiles via the recall node, logs
//     "speedtest: FLOOR lastPass=%d failedAt=%d" and ends.
//   END without a rate verdict: no legal move / only blank
//     moves (the cycle's END-class), a turn wait over
//     240 s, or the game session changing mid-ladder.
// Screenshots: BEFORE the first ladder turn, then after
// each verdict (SettleGate rules apply).

struct SpeedState {
    int gen = -1;
    lab::SpeedLadder ladder;
    int stage = 0;  // 0 active, 2 done
    const void* sessionParcel = nullptr;
    std::string lastWhy;
    lab::DwellGate dwell;
    bool firePending = false;
    int64_t fireDueMs = 0;
    std::string fireSig;
    int64_t waitSinceMs = -1;  // start of the current turn wait
    bool beforeShot = false;   // BEFORE screenshot requested
};
static SpeedState g_speedState;

// After a FAIL: clear the placed tiles with a V2 tap on the
// recall node this turn's hunt identified, wait ~1.5 s, and
// log the post-recall SubmitAvailable. Skipped — with the
// reason logged — when the play was already submitted (no
// tiles are placed then; the same button would only shuffle
// the rack), when no tiles were placed, or when the hunt
// did not identify a recall node (nothing is tapped then).
static void SpeedRecall(const DragSnap& S, const AutoCycle& C,
                        bool playSubmitted) {
    if (playSubmitted) {
        LabWrite("speedtest",
                 "speedtest: recall skipped - the play was "
                 "already submitted");
        return;
    }
    if (C.tilesPlaced <= 0) {
        LabWrite("speedtest",
                 "speedtest: recall skipped - no tiles were "
                 "placed");
        return;
    }
    if (!C.recallFound) {
        LabWrite("speedtest",
                 "speedtest: recall node not identified - "
                 "placed tiles left as-is");
        return;
    }
    DragTapResult TR = DragFireTap((float)C.recallPx,
                                   (float)C.recallPy, "speedtest");
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    int sa = DragSubmitAvailable(S.svc);
    LabWrite("speedtest",
             "speedtest: recall tap built=%d downRet=%d "
             "upRet=%d fail=%s submitAvailable=%d",
             TR.built ? 1 : 0, TR.downRet ? 1 : 0,
             TR.upRet ? 1 : 0, TR.fail ? TR.fail : "-", sa);
}

// One ladder turn: a full autoplay cycle at the ladder's
// current rate, then the verdict, rendered synchronously
// (the tick blocks, as the fires do).
static void SpeedRunTurn(SpeedState& T, const DragSnap& S) {
    lab::SpeedLadder& L = T.ladder;
    if (!L.NoteTurn()) {
        LabWrite("speedtest",
                 "speedtest: END reason=ladder turn cap reached");
        T.stage = 2;
        return;
    }
    int ms = L.CurrentMs();
    AutoCycle C;
    bool fired = AutoRunCycle("speedtest", S, ms, true, C);
    if (!fired) {
        if (C.failKind == 1) {
            LabWrite("speedtest", "speedtest: END reason=%s",
                     C.failReason.c_str());
            T.stage = 2;
            return;
        }
        LabWrite("speedtest",
                 "speedtest: rate ms=%d result=FAIL reason=%s",
                 ms, C.failReason.c_str());
        SpeedRecall(S, C, false);
        LabWrite("speedtest",
                 "speedtest: FLOOR lastPass=%d failedAt=%d",
                 L.lastPassMs, ms);
        L.NoteFail();
        T.stage = 2;
        return;
    }
    if (!C.tapBuilt) {
        LabWrite("speedtest",
                 "speedtest: rate ms=%d result=FAIL "
                 "reason=submit tap construction failed",
                 ms);
        SpeedRecall(S, C, false);
        LabWrite("speedtest",
                 "speedtest: FLOOR lastPass=%d failedAt=%d",
                 L.lastPassMs, ms);
        L.NoteFail();
        T.stage = 2;
        return;
    }
    // Verdict: give the submitted action ~2.5 s to land in
    // the parcel log, then run the summing scan.
    std::this_thread::sleep_for(std::chrono::milliseconds(2500));
    AutoVerdictScan V =
        AutoScanVerdictSum(C.parcel, C.actionsBefore, C.word);
    if (V.actionFound && V.wordFound &&
        V.awardedSum == C.predicted) {
        LabWrite("speedtest",
                 "speedtest: rate ms=%d word=%s tiles=%d "
                 "awarded=%d predicted=%d result=PASS",
                 ms, C.word.c_str(), C.tiles, V.awardedSum,
                 C.predicted);
        LabShotRequest("speedtest", C.parcel,
                       "verdict|" + C.word);
        if (L.NotePass()) {
            LabWrite("speedtest",
                     "speedtest: FLOOR <=5 all rates passed");
            T.stage = 2;
            return;
        }
        // The next turn's wait clock starts now.
        T.waitSinceMs = LabNowMs();
        return;
    }
    std::string reason;
    if (!V.actionFound) {
        reason = "no new action after submit tap";
    } else if (!V.wordFound) {
        reason = "word absent from the submitted action";
    } else {
        char buf[96];
        std::snprintf(buf, sizeof(buf),
                      "score mismatch awarded=%d predicted=%d",
                      V.awardedSum, C.predicted);
        reason = buf;
    }
    LabWrite("speedtest",
             "speedtest: rate ms=%d result=FAIL reason=%s", ms,
             reason.c_str());
    LabShotRequest("speedtest", C.parcel, "verdict|" + C.word);
    SpeedRecall(S, C, V.actionFound);
    LabWrite("speedtest",
             "speedtest: FLOOR lastPass=%d failedAt=%d",
             L.lastPassMs, ms);
    L.NoteFail();
    T.stage = 2;
}



// ============================================================
// v2 shell — mode modules' presentation state, the custom
// overlay, licensing hookup and the bug report. The tick
// thread publishes snapshots into g_view; the render thread
// (inside the swap hook) only reads them. Mode behaviour
// itself lives in the proven readers above (placement /
// adventure via PlacementTickEntry, daily via DailyPuzzleTick,
// autoplay via AutoplayTick); this section classifies the
// live session, runs the suggestion solve, applies the drift
// refusal rules and draws the menu.
// ============================================================
#include <curl/curl.h>
#include <openssl/ssl.h>
#include <dirent.h>
#include <mutex>
#include <cmath>
#include <ctime>
#include <algorithm>

#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include "license_manager.hpp"
#include "bugreport.hpp"
#include "model.hpp"
#include "daily_puzzle.hpp"
#include "sg_font_generated.h"
#if __has_include("webhook_generated.hpp")
#include "webhook_generated.hpp"
#endif
#ifndef SG_WEBHOOK_URL
#define SG_WEBHOOK_URL ""
#endif

static LicenseManager& g_license = LicenseManager::Get();

static std::atomic<bool> g_menuOpen{true};
static std::atomic<bool> g_v2AutoplayEnabled{false};
static std::atomic<bool> g_v2AdventureSession{false};

static void V2SetAdventureSession(bool adv) {
    g_v2AdventureSession.store(adv);
}

enum class V2Mode { None, Placement, Adventure, Daily, Refused };

struct V2MoveView {
    std::string word;
    int score = 0;
    std::string uses;
};
struct V2PlanRect {
    float px = 0, py = 0, half = 20;
    int step = 0;
    char letter = '?';
};
struct V2View {
    std::mutex mu;
    V2Mode mode = V2Mode::None;
    std::string modeName = "No game detected";
    std::string refusal;
    std::string sessionId;
    std::string dictLine;
    std::string advLine;
    bool localTurn = false;
    bool adventure = false;
    std::vector<V2MoveView> moves;
    std::vector<V2PlanRect> plan;
    // Daily Puzzle view.
    std::string dpKey;
    int dpFound = 0, dpTotal = 0, dpMinScore = 0, dpScore = 0;
    bool dpPremiumTiles = false;
    std::vector<dailypuzzle::Suggestion> dpMissing, dpBonus;
};
static V2View g_view;

// Session-scoped refusal (drift / score-verification). Cleared
// when the game session changes.
static std::string g_v2RefuseSessionId;
static std::string g_v2RefuseNote;
static std::mutex g_v2RefuseMu;

static void V2ScoreMismatchNotify() {
    std::lock_guard<std::mutex> lk(g_view.mu);
    // The autoplay verdict path found awarded != predicted:
    // refuse this session (defence design, RESEARCH-DORMANT).
    std::lock_guard<std::mutex> lk2(g_v2RefuseMu);
    g_v2RefuseSessionId = g_view.sessionId;
    g_v2RefuseNote =
        "Score check failed: the game awarded a different score "
        "than predicted. This mode is refused for this session.";
    g_v2AutoplayEnabled.store(false);
}

static bool V2AutoplayWanted() {
    if (!g_v2AutoplayEnabled.load()) return false;
    if (g_license.Tier() < 2) return false;
    std::lock_guard<std::mutex> lk(g_v2RefuseMu);
    return g_v2RefuseNote.empty();
}

static void V2LicenseInit() {
    g_license.Init(g_vm, LabFileLogger::Get().Dir());
}

// Live Dawg fingerprint through the same chain the autoplay
// live check uses (BoardModel.GameDictionary -> manager ->
// repository -> Dawg._numNodes). Returns numNodes or -1.
static int V2LiveDawgNodes(void* bm, int* outLocale) {
    AutoResolve();
    AutoShared& A = g_auto;
    if (outLocale) *outLocale = -1;
    if (!PtrOk(bm) || A.oBmGameDict < 0 || A.oMgrRepo < 0 ||
        A.oDdDawg < 0 || A.oDawgNumNodes < 0)
        return -1;
    void* mgr = ReadPtr(bm, A.oBmGameDict);
    if (!PtrOk(mgr) || (A.kDictManager && !IsObjOf(mgr, A.kDictManager)))
        return -1;
    void* repo = ReadPtr(mgr, A.oMgrRepo);
    if (!PtrOk(repo) || (A.kDawgDict && !IsObjOf(repo, A.kDawgDict)))
        return -1;
    void* dawg = ReadPtr(repo, A.oDdDawg);
    if (!PtrOk(dawg) || (A.kDawg && !IsObjOf(dawg, A.kDawg)))
        return -1;
    if (outLocale && A.oDdLocale >= 0)
        *outLocale = ReadInt(repo, A.oDdLocale);
    return ReadInt(dawg, A.oDawgNumNodes);
}

// ---- placement solve + highlight plan + score net ----
static std::string g_v2SolveSig;
static std::vector<solver::Move> g_v2PrevMoves;
static int g_v2PrevActions = -1;
static std::string g_v2PrevGameId;

static void V2SolveTick(const DragSnap& S, bool adventure) {
    Core& R = CoreRef();
    if (S.gameId != g_v2PrevGameId) {
        g_v2PrevGameId = S.gameId;
        g_v2PrevMoves.clear();
        g_v2PrevActions = -1;
        g_v2SolveSig.clear();
        std::lock_guard<std::mutex> lk(g_v2RefuseMu);
        if (g_v2RefuseSessionId == S.gameId) {
            // same session: keep the refusal
        } else {
            g_v2RefuseNote.clear();
            g_v2RefuseSessionId.clear();
        }
    }
    // Continuous predicted-vs-awarded net: if the action log
    // grew, check whether a previously published move was
    // played and what the game awarded for it.
    if (g_v2PrevActions >= 0 && S.actions > g_v2PrevActions &&
        !g_v2PrevMoves.empty()) {
        for (const auto& m : g_v2PrevMoves) {
            AutoVerdictScan V =
                AutoScanVerdictSum(S.parcel, g_v2PrevActions, m.word);
            if (V.actionFound && V.wordFound) {
                if (V.awardedSum != m.score) {
                    LabWrite("v2",
                             "v2: score net: word=%s awarded=%d "
                             "predicted=%d - REFUSING session",
                             m.word.c_str(), V.awardedSum, m.score);
                    std::lock_guard<std::mutex> lk(g_v2RefuseMu);
                    g_v2RefuseSessionId = S.gameId;
                    g_v2RefuseNote =
                        "Score check failed: the game awarded a "
                        "different score than predicted for " +
                        m.word + ". This mode is refused for "
                        "this session.";
                    g_v2AutoplayEnabled.store(false);
                } else {
                    LabWrite("v2",
                             "v2: score net: word=%s awarded=%d "
                             "== predicted",
                             m.word.c_str(), V.awardedSum);
                }
                break;
            }
        }
    }
    g_v2PrevActions = S.actions;
    // ScoreScalar refusal (5.0.0-lab.4, D4 defence):
    // DailyPointsDataParcel.ScoreScalar scales the meta
    // tally in ways this build does not model; a read
    // value != 1 refuses the session (an unreadable or
    // absent scalar never refuses).
    if (adventure) {
        float scalar = 0;
        if (V2ReadScoreScalar(S, scalar) && scalar != 1.0f) {
            char nb[192];
            std::snprintf(nb, sizeof(nb),
                          "Score scaling is active in this "
                          "game (ScoreScalar x%.4g) and is "
                          "not modelled. Refused.",
                          (double)scalar);
            bool fresh = false;
            {
                std::lock_guard<std::mutex> lk(g_v2RefuseMu);
                if (g_v2RefuseSessionId != S.gameId ||
                    g_v2RefuseNote != nb) {
                    g_v2RefuseSessionId = S.gameId;
                    g_v2RefuseNote = nb;
                    fresh = true;
                }
            }
            if (fresh)
                LabWrite("v2",
                         "v2: REFUSING session: ScoreScalar="
                         "%.4g != 1 (Adventure)",
                         (double)scalar);
            g_v2AutoplayEnabled.store(false);
            return;
        }
    }
    if (S.sig == g_v2SolveSig) return;

    // Drift check: the loaded dictionary must be the shipped
    // one for the header locale.
    void* header = ReadPtr(S.bm, R.oBmGameHeader);
    int locale = (PtrOk(header) && R.oHeaderLocale >= 0)
                     ? ReadInt(header, R.oHeaderLocale)
                     : -1;
    int dawgLocale = -1;
    int nodes = V2LiveDawgNodes(S.bm, &dawgLocale);
    int expected = model::LiveDawgNodes(locale);
    {
        std::lock_guard<std::mutex> lk(g_view.mu);
        char buf[160];
        std::snprintf(buf, sizeof(buf),
                      "dictionary locale=%d loaded nodes=%d "
                      "expected=%d",
                      locale, nodes, expected);
        g_view.dictLine = buf;
    }
    if (expected > 0 && nodes > 0 && nodes != expected) {
        std::lock_guard<std::mutex> lk(g_v2RefuseMu);
        g_v2RefuseSessionId = S.gameId;
        g_v2RefuseNote =
            "Dictionary drift: the game's loaded word list does "
            "not match this build. This mode is refused until "
            "the suggester is updated.";
        g_v2AutoplayEnabled.store(false);
        LabWrite("v2",
                 "v2: REFUSING session: live dawg nodes=%d "
                 "expected=%d (locale=%d)",
                 nodes, expected, locale);
        return;
    }
    g_v2SolveSig = S.sig;

    std::vector<int> letters;
    std::vector<char> blanks;
    std::vector<int> boardOverrides;
    if (!AutoReadTiles(S.parcel, S.W, S.H, letters, blanks,
                       boardOverrides))
        return;
    solver::BoardIn boardIn;
    for (int i = 0; i < 225; ++i) {
        boardIn.letter[i] =
            i < (int)letters.size() ? letters[i] : -1;
        boardIn.blank[i] =
            i < (int)blanks.size() ? blanks[i] : 0;
        boardIn.scoreOverride[i] =
            i < (int)boardOverrides.size() ? boardOverrides[i]
                                           : -1;
    }
    int floatMerged = 0, changeMerged = 0;
    std::string fail;
    if (!AutoBuildBoard(S, boardIn, floatMerged, changeMerged, fail))
        return;
    int blockedN = AutoMarkBlockedSquares(S.svc, S.W * S.H,
                                          boardIn);
    if (blockedN > 0)
        LabWrite("v2", "v2: blocked squares=%d", blockedN);
    int dict = locale == 2 ? 0 : locale == 10 ? 1 : locale == 1 ? 2 : -1;
    if (dict < 0) return;
    std::vector<int> rackTiles;
    int badTile = -1;
    if (!lab::RackTilesForSolver(S.rack, rackTiles, &badTile)) return;
    // Adventure golden rack overrides (5.0.0-lab.4): the
    // parcel route — the dump holds no rack Tile objects
    // (see V2GoldenRackOverrides). Logged per solve in
    // Adventure so the first device log settles the route.
    std::vector<int> rackOverride(rackTiles.size(), -1);
    if (adventure) {
        std::string parcelStr, matchStr;
        if (V2GoldenRackOverrides(S, rackTiles, rackOverride,
                                  parcelStr, matchStr)) {
            LabWrite("v2",
                     "v2: golden rack parcel=%s "
                     "tileOverrides=<none: rack carries no "
                     "Tile objects (List<string>)>",
                     parcelStr.c_str());
            if (!matchStr.empty())
                LabWrite("v2", "v2: golden rack matched%s",
                         matchStr.c_str());
        }
    }
    solver::Solver engine;
    std::vector<solver::Move> moves = engine.SolveWithDawg(
        boardIn, rackTiles, rackOverride, 10,
        solver::DawgForDict(dict));
    g_v2PrevMoves = moves;
    if (!moves.empty())
        V2LogOverridePremium(moves[0], boardIn, S.W, "v2");

    // Highlight plan for the top move: project its placed
    // squares through the proven camera/position path.
    std::vector<V2PlanRect> plan;
    if (!moves.empty() && g_license.Tier() >= 1) {
        const solver::Move& m = moves[0];
        int want = S.W * S.H;
        std::vector<float> pos;
        std::vector<char> okf;
        std::string src;
        if (DragCollectPositions(S.svc, want, pos, okf, src, "v2")) {
            DragCamPick pick;
            if (DragPickCamera(pos, okf, S.W, S.H, pick, "v2") &&
                pick.cam) {
                auto pxOf = [&](int idx, float* ox, float* oy) {
                    float sx, sy, sz;
                    if (!DragProject(pick.cam, pos[idx * 3],
                                     pos[idx * 3 + 1],
                                     pos[idx * 3 + 2], sx, sy,
                                     sz))
                        return false;
                    int sw = g_surfaceW.load(), sh = g_surfaceH.load();
                    if (sw <= 0 || sh <= 0) return false;
                    *ox = sx;
                    *oy = (float)sh - sy;
                    return true;
                };
                int step = 0;
                for (size_t i = 0; i < m.word.size(); ++i) {
                    int r = m.row + (m.down ? (int)i : 0);
                    int c = m.col + (m.down ? 0 : (int)i);
                    int idx = r * S.W + c;
                    if (idx < 0 || idx >= want) continue;
                    if (boardIn.letter[idx] >= 0) continue;
                    float x, y;
                    if (!okf[idx] || !pxOf(idx, &x, &y)) continue;
                    V2PlanRect pr;
                    pr.px = x;
                    pr.py = y;
                    pr.step = ++step;
                    pr.letter = m.word[i];
                    // Half-size from the neighbour square.
                    pr.half = 30;
                    int nIdx = idx + (m.down ? S.W : 1);
                    float nx, ny;
                    if (nIdx < want && okf[nIdx] &&
                        pxOf(nIdx, &nx, &ny)) {
                        float d = m.down ? std::fabs(ny - y)
                                         : std::fabs(nx - x);
                        if (d > 8 && d < 400) pr.half = d * 0.46f;
                    }
                    plan.push_back(pr);
                }
            }
        }
    }
    {
        std::lock_guard<std::mutex> lk(g_view.mu);
        g_view.moves.clear();
        for (auto& m : moves)
            g_view.moves.push_back({m.word, m.score, m.uses});
        g_view.plan = plan;
        g_view.localTurn = true;
        g_view.adventure = adventure;
    }
    LabWrite("v2", "v2: solve moves=%d top=%s plan=%d adventure=%d",
             (int)moves.size(),
             moves.empty() ? "-" : moves[0].word.c_str(),
             (int)plan.size(), adventure ? 1 : 0);
}

// ---- Daily Puzzle view (suggestions only, by design) ----
static std::string g_v2DpSig;
static void V2DailyViewFill() {
    auto& P = g_dp;
    DpResolveClasses();
    void* svc = DpService();
    void* progress = PtrOk(svc) ? ReadPtr(svc, P.oSvcProgress) : nullptr;
    void* module = LabFindModule(progress, P.kModule);
    if (!module) {
        std::lock_guard<std::mutex> lk(g_view.mu);
        g_view.dpMissing.clear();
        g_view.dpBonus.clear();
        g_view.dpTotal = 0;
        return;
    }
    void* parcel = ReadPtr(module, P.oModData);
    if (!PtrOk(parcel)) return;
    void* keyStr = ReadPtr(parcel, P.oParcelKey);
    std::string key = keyStr ? Api().ReadString(keyStr) : "";
    int minScore = ReadInt(parcel, P.oParcelMinScore);
    std::vector<int> accepted;
    ReadIntListColl(ReadPtr(parcel, P.oParcelAccepted), accepted, 64);
    std::vector<std::string> reqWords;
    int reqTotal = 0;
    void* reqObj = ReadPtr(parcel, P.oParcelReq);
    if (PtrOk(reqObj))
        ReadStringsColl(reqObj, reqWords, 512, &reqTotal,
                        P.wordsSetLayout);
    void* player = ReadPtr(parcel, P.oParcelPlayer);
    std::vector<std::pair<std::string, int>> playedReq, playedBonus;
    int totalScore = 0;
    if (PtrOk(player)) {
        totalScore = ReadInt(player, P.oPlScore);
        ReadStringIntDict(ReadPtr(player, P.oPlReq), playedReq);
        ReadStringIntDict(ReadPtr(player, P.oPlBonus), playedBonus);
    }
    dailypuzzle::Input in;
    in.acceptedSizes = accepted;
    void* coll = ReadPtr(parcel, P.oParcelTiles);
    void* tilesList = PtrOk(coll) ? ReadPtr(coll, P.oCollTiles) : nullptr;
    int tSize = 0;
    void* tItems = tilesList ? ListItems(tilesList, &tSize) : nullptr;
    bool premiumTiles = false;
    if (tItems) {
        for (int i = 0; i < tSize && i < 64; ++i) {
            void* tile = ArrayElemPtr(tItems, (uint32_t)i);
            if (!PtrOk(tile)) continue;
            std::string letter;
            if (CoreRef().oTileContent >= 0) {
                void* ls = *(void**)((char*)tile +
                                     CoreRef().oTileContent + 8);
                if (PtrOk(ls)) letter = Api().ReadString(ls);
            }
            if (letter.empty()) continue;
            dailypuzzle::WheelTile wt;
            wt.letter = std::tolower((unsigned char)letter[0]) - 'a';
            wt.score = ReadInt(tile, P.oPtScore);
            if (ReadInt(tile, P.oPtType) != 0) premiumTiles = true;
            if (wt.letter >= 0 && wt.letter < 26)
                in.wheel.push_back(wt);
        }
    }
    std::map<std::string, int> playedReqMap;
    for (auto& kv : playedReq) {
        std::string w = kv.first;
        for (auto& ch : w) ch = std::tolower((unsigned char)ch);
        playedReqMap[w] = kv.second;
        in.playedRequired.push_back(w);
    }
    for (auto& kv : playedBonus) {
        std::string w = kv.first;
        for (auto& ch : w) ch = std::tolower((unsigned char)ch);
        in.playedBonus.push_back(w);
    }
    for (auto& w : reqWords) {
        std::string lw = w;
        for (auto& ch : lw) ch = std::tolower((unsigned char)ch);
        if (lw.empty()) continue;
        dailypuzzle::RequiredWord rw;
        rw.word = lw;
        auto it = playedReqMap.find(lw);
        rw.score = it != playedReqMap.end() ? it->second : -1;
        in.required.push_back(rw);
    }
    int dict = key.find("en_gb") != std::string::npos ? 0
               : key.find("en_us") != std::string::npos ? 2
                                                        : 1;
    dailypuzzle::Result res =
        dailypuzzle::Solve(in, solver::DawgForDict(dict));
    std::string sig = key + "|" + std::to_string(res.requiredFound) +
                      "|" + std::to_string(totalScore);
    {
        std::lock_guard<std::mutex> lk(g_view.mu);
        g_view.dpKey = key;
        g_view.dpFound = res.requiredFound;
        g_view.dpTotal = reqTotal > 0 ? reqTotal : (int)reqWords.size();
        g_view.dpMinScore = minScore;
        g_view.dpScore = totalScore;
        g_view.dpPremiumTiles = premiumTiles;
        g_view.dpMissing = res.missingRequired;
        g_view.dpBonus = res.bonus;
    }
    int dpTotalLocal = reqTotal > 0 ? reqTotal
                                    : (int)reqWords.size();
    if (sig != g_v2DpSig) {
        g_v2DpSig = sig;
        LabWrite("v2",
                 "v2: daily key=%s found=%d/%d score=%d min=%d "
                 "bonus suggestions=%d premiumTiles=%d",
                 key.c_str(), res.requiredFound, dpTotalLocal,
                 totalScore, minScore, (int)res.bonus.size(),
                 premiumTiles ? 1 : 0);
    }
}

// ---- session classification + per-tick shell work ----
static bool V2NameHas(const std::vector<std::string>& names,
                      const char* sub) {
    for (auto& n : names)
        if (n.find(sub) != std::string::npos) return true;
    return false;
}
static bool V2KnownModule(const std::string& n) {
    static const char* kKnown[] = {
        "ClassicScrabble", "ScrabbleBoost", "Rewards", "Points",
        "TimeLimit", "TurnLimit", "Adventures", "FinishLine",
        "GoldenTile", "PremiumSquareGenerator",
        "RandomPremiumSquare", "TargetScore", "WinningConditions",
        "Metagame", "DailyPuzzle", "SitNGo", "ThresholdRewards",
        "TurnXp", "TurnBoardXp", "DailyPoints", "BlitzTimer",
        "ScrabbleMasters", "PackMania", "MetagameGame",
    };
    for (auto k : kKnown)
        if (n.find(k) != std::string::npos) return true;
    return false;
}

static void V2ShellTick() {
    LabResolveShared();
    Core& R = CoreRef();
    V2Mode mode = V2Mode::None;
    std::string modeName = "No game detected";
    std::string refusal;
    std::string sessionId;
    bool adventure = false;

    void* svc = GameService();
    void* bm = PtrOk(svc) ? ReadPtr(svc, R.oSvcBoardModel) : nullptr;
    void* header = PtrOk(bm) ? ReadPtr(bm, R.oBmGameHeader) : nullptr;
    if (PtrOk(bm) && LabHeaderOk(header)) {
        int modeVal = -1, typeVal = -1;
        if (R.oHeaderGameMode >= 0 &&
            *(const unsigned char*)((const char*)header +
                                    R.oHeaderGameMode))
            modeVal = ReadInt(header, R.oHeaderGameMode + 4);
        if (g_shared.oHdrType >= 0 &&
            *(const unsigned char*)((const char*)header +
                                    g_shared.oHdrType))
            typeVal = ReadInt(header, g_shared.oHdrType + 4);
        void* progress = ReadPtr(bm, R.oBmProgress);
        std::vector<std::string> names = LabModuleNames(progress);
        // Unknown header values refuse (defence design).
        if (modeVal < -1 || modeVal > 15 ||
            (typeVal != -1 && typeVal != 0 && typeVal != 6 &&
             typeVal != 7 && typeVal != 8 && typeVal != 9)) {
            mode = V2Mode::Refused;
            modeName = "Unknown game type";
            refusal =
                "This game reports a mode/type this build does "
                "not know. Refused rather than guessed.";
        } else if (V2NameHas(names, "DailyPuzzle")) {
            mode = V2Mode::Daily;
            modeName = "Daily Puzzle";
            V2DailyViewFill();
        } else if (V2NameHas(names, "SitNGo") || modeVal == 3 ||
                   typeVal == 7 || typeVal == 8) {
            // Arena family: parked by Brandon's direction.
            mode = V2Mode::Refused;
            modeName = typeVal == 7 ? "Arena - Tumbler"
                       : typeVal == 8 ? "Arena - Word Drop"
                                      : "Arena placement";
            refusal =
                "Arena modes are parked in this build. Nothing "
                "is read or played here.";
        } else {
            // Unmodelled composition check.
            std::string unknown;
            for (auto& n : names)
                if (!V2KnownModule(n)) {
                    unknown = n;
                    break;
                }
            if (!unknown.empty()) {
                mode = V2Mode::Refused;
                modeName = "Unmodelled game";
                refusal =
                    "This game composes a module this build has "
                    "not modelled (" +
                    unknown +
                    "). Refused rather than guessed.";
            } else if (V2NameHas(names, "ClassicScrabble") ||
                       typeVal == 6) {
                adventure = V2NameHas(names, "Adventures");
                mode = adventure ? V2Mode::Adventure
                                 : V2Mode::Placement;
                modeName = adventure ? "Adventure" : "Placement game";
            }
        }
    }
    // Placement-family solve on the local turn.
    if (mode == V2Mode::Placement || mode == V2Mode::Adventure) {
        DragSnap S = DragSnapshot();
        if (S.live) {
            sessionId = S.gameId;
            V2SolveTick(S, adventure);
        } else {
            std::lock_guard<std::mutex> lk(g_view.mu);
            g_view.localTurn = false;
            g_view.plan.clear();
        }
    }
    {
        std::lock_guard<std::mutex> lk(g_v2RefuseMu);
        if (!g_v2RefuseNote.empty() &&
            (sessionId.empty() || g_v2RefuseSessionId == sessionId)) {
            refusal = g_v2RefuseNote;
            if (mode == V2Mode::Placement ||
                mode == V2Mode::Adventure)
                mode = V2Mode::Refused;
        }
    }
    {
        std::lock_guard<std::mutex> lk(g_view.mu);
        g_view.mode = mode;
        g_view.modeName = modeName;
        g_view.refusal = refusal;
        if (!sessionId.empty()) g_view.sessionId = sessionId;
        g_view.adventure = adventure ||
                           g_v2AdventureSession.load();
    }
}

// ---- input feed (game thread -> render thread queue) ----
struct V2InputEv {
    int kind = 0;  // 0 pos, 1 button, 2 key, 3 char
    float x = 0, y = 0;
    bool down = false;
    int key = 0;
    unsigned int ch = 0;
};
static std::vector<V2InputEv> g_v2Input;
static std::mutex g_v2InputMu;

static void V2FeedInput(JNIEnv* env, jobject ev) {
    if (!env || !ev) return;
    static jclass kMotion = nullptr, kKey = nullptr;
    static jmethodID mAct = nullptr, mX = nullptr, mY = nullptr;
    static jmethodID mKeyAct = nullptr, mKeyCode = nullptr,
                     mKeyUni = nullptr;
    if (!kMotion) {
        jclass m = env->FindClass("android/view/MotionEvent");
        jclass k = env->FindClass("android/view/KeyEvent");
        if (!m || !k) {
            env->ExceptionClear();
            return;
        }
        kMotion = (jclass)env->NewGlobalRef(m);
        kKey = (jclass)env->NewGlobalRef(k);
        mAct = env->GetMethodID(kMotion, "getAction", "()I");
        mX = env->GetMethodID(kMotion, "getX", "()F");
        mY = env->GetMethodID(kMotion, "getY", "()F");
        mKeyAct = env->GetMethodID(kKey, "getAction", "()I");
        mKeyCode = env->GetMethodID(kKey, "getKeyCode", "()I");
        mKeyUni = env->GetMethodID(kKey, "getUnicodeChar", "()I");
        env->ExceptionClear();
    }
    std::lock_guard<std::mutex> lk(g_v2InputMu);
    if (env->IsInstanceOf(ev, kMotion)) {
        int act = env->CallIntMethod(ev, mAct);
        float x = env->CallFloatMethod(ev, mX);
        float y = env->CallFloatMethod(ev, mY);
        if (act == 0 || act == 2) {  // DOWN / MOVE
            g_v2Input.push_back({0, x, y, false, 0, 0});
            if (act == 0) g_v2Input.push_back({1, x, y, true, 0, 0});
        } else if (act == 1) {  // UP
            g_v2Input.push_back({0, x, y, false, 0, 0});
            g_v2Input.push_back({1, x, y, false, 0, 0});
        }
    } else if (env->IsInstanceOf(ev, kKey)) {
        int act = env->CallIntMethod(ev, mKeyAct);
        int code = env->CallIntMethod(ev, mKeyCode);
        if (act == 0) {  // ACTION_DOWN
            if (code == 24) g_menuOpen.store(true);
            if (code == 25) g_menuOpen.store(false);
            int uni = env->CallIntMethod(ev, mKeyUni);
            if (uni > 0) g_v2Input.push_back({3, 0, 0, false, 0,
                                              (unsigned int)uni});
            g_v2Input.push_back({2, 0, 0, true, code, 0});
        } else if (act == 1) {
            g_v2Input.push_back({2, 0, 0, false, code, 0});
        }
    }
    env->ExceptionClear();
    if (g_v2Input.size() > 512) g_v2Input.erase(g_v2Input.begin(),
                                                g_v2Input.begin() + 256);
}

// ---- bug report ----
static char g_bugCategory[64] = "Other";
static char g_bugDetails[2048] = "";
static std::string g_bugStatus;
static std::mutex g_bugMu;
static std::atomic<bool> g_bugBusy{false};

static long BugCooldownRemainingSec() {
    std::string path =
        LabFileLogger::Get().Dir() + "/sgsuggest.bugreport";
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return 0;
    long long last = 0;
    if (std::fscanf(f, "%lld", &last) != 1) last = 0;
    std::fclose(f);
    long long now = (long long)std::time(nullptr);
    long rem = (long)(120 - (now - last));
    return rem > 0 ? rem : 0;
}
static void BugStampCooldown() {
    std::string path =
        LabFileLogger::Get().Dir() + "/sgsuggest.bugreport";
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f) {
        std::fprintf(f, "%lld", (long long)std::time(nullptr));
        std::fclose(f);
    }
}

static CURLcode BugSslCtxCb(CURL*, void* sslCtx, void*) {
    auto* ctx = (SSL_CTX*)sslCtx;
    DIR* dir = opendir("/system/etc/security/cacerts");
    if (dir) {
        int loaded = 0;
        while (struct dirent* e = readdir(dir)) {
            if (e->d_name[0] == '.') continue;
            std::string path =
                std::string("/system/etc/security/cacerts/") +
                e->d_name;
            if (SSL_CTX_load_verify_locations(ctx, path.c_str(),
                                              nullptr) == 1)
                ++loaded;
        }
        closedir(dir);
        if (loaded > 0) return CURLE_OK;
    }
    SSL_CTX_set_default_verify_paths(ctx);
    return CURLE_OK;
}
static size_t BugBodyCb(void* ptr, size_t size, size_t nmemb,
                        void* ud) {
    ((std::string*)ud)->append((const char*)ptr, size * nmemb);
    return size * nmemb;
}

static void BugReportWorker(std::string category,
                            std::string details) {
    std::vector<bugreport::ZipEntry> entries;
    {
        std::string logPath = LabFileLogger::Get().Path();
        FILE* f = std::fopen(logPath.c_str(), "rb");
        if (f) {
            std::vector<uint8_t> data;
            uint8_t buf[8192];
            size_t n;
            // Last ~512 KB of the log is plenty.
            std::fseek(f, 0, SEEK_END);
            long sz = std::ftell(f);
            long start = sz > 512 * 1024 ? sz - 512 * 1024 : 0;
            std::fseek(f, start, SEEK_SET);
            while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
                data.insert(data.end(), buf, buf + n);
            std::fclose(f);
            entries.push_back({"sgsuggest.log", data});
        }
    }
    {
        // Newest experiment screenshot, if one exists.
        std::string dirPath = LabFileLogger::Get().Dir();
        DIR* d = opendir(dirPath.c_str());
        std::string newest;
        if (d) {
            while (struct dirent* e = readdir(d)) {
                std::string n = e->d_name;
                if (n.rfind("shot-", 0) == 0 &&
                    n.size() > 4 &&
                    n.compare(n.size() - 4, 4, ".png") == 0)
                    if (newest.empty() || n > newest) newest = n;
            }
            closedir(d);
        }
        if (!newest.empty()) {
            FILE* f = std::fopen((dirPath + "/" + newest).c_str(),
                                 "rb");
            if (f) {
                std::vector<uint8_t> data;
                uint8_t buf[8192];
                size_t n;
                while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
                    data.insert(data.end(), buf, buf + n);
                std::fclose(f);
                entries.push_back({newest, data});
            }
        }
    }
    {
        std::lock_guard<std::mutex> lk(g_view.mu);
        std::string diag = "mode: " + g_view.modeName +
                           "\nrefusal: " + g_view.refusal +
                           "\nsession: " + g_view.sessionId +
                           "\n" + g_view.dictLine + "\n";
        entries.push_back(
            {"diagnostics.txt",
             std::vector<uint8_t>(diag.begin(), diag.end())});
    }
    std::vector<uint8_t> zip;
    long code = 0;
    if (bugreport::BuildZip(entries, zip)) {
        auto url = SG_OBF(SG_WEBHOOK_URL);
        if (url.c_str()[0]) {
            static std::once_flag once;
            std::call_once(once,
                           [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
            CURL* curl = curl_easy_init();
            if (curl) {
                std::string payloadJson =
                    "{\"content\":\"Bug report (" + category +
                    ") from suggester v2 " SG_LAB_VERSION_STR
                    "\",\"allowed_mentions\":{\"parse\":[]}}";
                curl_mime* mime = curl_mime_init(curl);
                curl_mimepart* part = curl_mime_addpart(mime);
                curl_mime_name(part, "payload_json");
                curl_mime_data(part, payloadJson.c_str(),
                               payloadJson.size());
                curl_mime_type(part, "application/json");
                part = curl_mime_addpart(mime);
                curl_mime_name(part, "file");
                curl_mime_filename(part, "bugreport.zip");
                curl_mime_data(part, (const char*)zip.data(),
                               zip.size());
                curl_mime_type(part, "application/zip");
                std::string resp;
                char errbuf[CURL_ERROR_SIZE] = {0};
                curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
                curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,
                                 &BugBodyCb);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp);
                curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
                curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);
                curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
                curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
                curl_easy_setopt(curl, CURLOPT_SSL_CTX_FUNCTION,
                                 &BugSslCtxCb);
                curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errbuf);
                curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
                CURLcode rc = curl_easy_perform(curl);
                if (rc == CURLE_OK)
                    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE,
                                      &code);
                else
                    LabWrite("v2", "bugreport: POST failed: %s",
                             errbuf[0] ? errbuf
                                       : curl_easy_strerror(rc));
                curl_mime_free(mime);
                curl_easy_cleanup(curl);
            }
        }
    }
    {
        std::lock_guard<std::mutex> lk(g_bugMu);
        if (code >= 200 && code < 300) {
            BugStampCooldown();
            g_bugStatus = "Bug report sent. Thank you.";
        } else if (!SG_WEBHOOK_URL[0]) {
            g_bugStatus =
                "This build has no report endpoint configured.";
        } else {
            g_bugStatus = "Bug report failed to send.";
        }
    }
    LabWrite("v2", "bugreport: category=%s http=%ld zip=%zu",
             category.c_str(), code, zip.size());
    g_bugBusy.store(false);
}

// ---- render (GL thread, inside the swap hook) ----
static void V2ApplyTheme() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 10.0f;
    st.FrameRounding = 6.0f;
    st.GrabRounding = 6.0f;
    st.WindowPadding = ImVec2(14, 12);
    st.FramePadding = ImVec2(10, 6);
    st.ItemSpacing = ImVec2(10, 8);
    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.08f, 0.11f, 0.97f);
    c[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.11f, 0.15f, 1.0f);
    c[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.10f, 0.14f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.16f, 0.55f, 0.38f, 0.55f);
    c[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.15f, 0.20f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.21f, 0.27f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.10f, 0.35f, 0.24f, 1.0f);
    c[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.16f, 0.12f, 1.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.22f, 0.16f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.10f, 0.42f, 0.28f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.13f, 0.55f, 0.36f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.08f, 0.34f, 0.22f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.10f, 0.35f, 0.24f, 0.8f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.13f, 0.45f, 0.30f, 0.9f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.10f, 0.38f, 0.26f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.35f, 0.95f, 0.60f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.35f, 0.95f, 0.60f, 1.0f);
    c[ImGuiCol_Text] = ImVec4(0.92f, 0.95f, 0.93f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.60f, 0.57f, 1.0f);
    c[ImGuiCol_Separator] = ImVec4(0.16f, 0.55f, 0.38f, 0.4f);
}

static char g_keyBuf[256] = "";
static bool g_pastePending = false;
static std::string g_pasteNote;

static void V2RenderFrame(int w, int h) {
    if (w <= 0 || h <= 0) return;
    static bool init = false;
    if (!init) {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        float fontSize = h * 0.016f;
        if (fontSize < 20.0f) fontSize = 20.0f;
        if (fontSize > 44.0f) fontSize = 44.0f;
        if (!io.Fonts->AddFontFromMemoryTTF(
                (void*)kSgFontRoboto, (int)kSgFontRobotoSize,
                fontSize))
            io.Fonts->AddFontDefault();
        V2ApplyTheme();
        if (!ImGui_ImplOpenGL3_Init("#version 300 es")) {
            LABLOGW("v2: ImGui GL backend init failed");
            return;
        }
        init = true;
        LABLOGI("v2: overlay initialised (%dx%d)", w, h);
    }
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)w, (float)h);
    static auto lastT = std::chrono::steady_clock::now();
    auto nowT = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(nowT - lastT).count();
    lastT = nowT;
    io.DeltaTime = dt > 0.0f && dt < 1.0f ? dt : 1.0f / 60.0f;
    {
        std::lock_guard<std::mutex> lk(g_v2InputMu);
        for (auto& e : g_v2Input) {
            if (e.kind == 0) io.AddMousePosEvent(e.x, e.y);
            else if (e.kind == 1)
                io.AddMouseButtonEvent(0, e.down);
            else if (e.kind == 3)
                io.AddInputCharacter(e.ch);
        }
        g_v2Input.clear();
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    // Highlight (Basic+): the top move's placed squares.
    int tier = g_license.Tier();
    if (tier >= 1) {
        std::vector<V2PlanRect> plan;
        {
            std::lock_guard<std::mutex> lk(g_view.mu);
            plan = g_view.plan;
        }
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        for (auto& pr : plan) {
            dl->AddRectFilled(
                ImVec2(pr.px - pr.half, pr.py - pr.half),
                ImVec2(pr.px + pr.half, pr.py + pr.half),
                IM_COL32(0, 255, 90, 150), 6.0f);
            dl->AddRect(ImVec2(pr.px - pr.half, pr.py - pr.half),
                        ImVec2(pr.px + pr.half, pr.py + pr.half),
                        IM_COL32(0, 255, 90, 255), 6.0f, 0, 3.0f);
            char step[8];
            std::snprintf(step, sizeof(step), "%d", pr.step);
            dl->AddText(ImVec2(pr.px - pr.half + 4,
                               pr.py - pr.half + 2),
                        IM_COL32(0, 45, 18, 255), step);
            char lt[2] = {pr.letter, 0};
            dl->AddText(ImVec2(pr.px - 8, pr.py + pr.half - 26),
                        IM_COL32(0, 45, 18, 255), lt);
        }
    }

    if (g_menuOpen.load()) {
        float winW = w * 0.86f;
        if (winW > 900.0f) winW = 900.0f;
        float winH = h * 0.62f;
        if (winH > 1250.0f) winH = 1250.0f;
        ImGui::SetNextWindowSize(ImVec2(winW, winH),
                                 ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(
            ImVec2((w - winW) * 0.5f, (h - winH) * 0.5f),
            ImGuiCond_FirstUseEver);
        ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
        if (ImGui::Begin("Scrabble GO Suggester v2", nullptr,
                         flags)) {
            ImGui::TextDisabled("Version %s", SG_LAB_VERSION_STR);
            ImGui::SameLine();
            if (tier < 0) {
                ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1),
                                   "Not activated");
            } else {
                ImGui::TextColored(
                    ImVec4(0.35f, 0.95f, 0.6f, 1), "%s",
                    tier == 2 ? "Premium"
                              : tier == 1 ? "Basic" : "Free");
            }
            ImGui::Separator();

            if (tier < 0) {
                // The clipboard read is async (queued on the license
                // worker), so a paste lands frames after the click:
                // poll every frame while a request is pending, the
                // same flow as the product's activation panel.
                if (g_pastePending) {
                    std::string clip;
                    if (g_license.PollClipboardText(clip)) {
                        g_pastePending = false;
                        std::string trimmed = keyauth::Trim(clip);
                        if (trimmed.empty()) {
                            g_pasteNote = "Clipboard is empty";
                            LABLOGI("menu: paste found an empty "
                                    "clipboard");
                        } else {
                            std::snprintf(g_keyBuf, sizeof(g_keyBuf),
                                          "%s", trimmed.c_str());
                            g_pasteNote.clear();
                            LABLOGI("menu: paste filled the key "
                                    "field (length %zu)",
                                    trimmed.size());
                        }
                    }
                }
                ImGui::TextWrapped("%s",
                                   g_license.PanelStatusText()
                                       .c_str());
                ImGui::InputText("License key", g_keyBuf,
                                 sizeof(g_keyBuf));
                if (ImGui::Button("Paste key")) {
                    g_license.RequestClipboardText();
                    g_pastePending = true;
                    g_pasteNote.clear();
                    LABLOGI("menu: Paste pressed (clipboard "
                            "requested)");
                }
                ImGui::SameLine();
                if (ImGui::Button("Activate") && g_keyBuf[0]) {
                    g_license.ActivateAsync(g_keyBuf);
                }
                ImGui::TextWrapped(
                    "%s", !g_pasteNote.empty()
                              ? g_pasteNote.c_str()
                              : g_license.LastMessage().c_str());
            } else {
                V2View v;
                {
                    std::lock_guard<std::mutex> lk(g_view.mu);
                    v.mode = g_view.mode;
                    v.modeName = g_view.modeName;
                    v.refusal = g_view.refusal;
                    v.dictLine = g_view.dictLine;
                    v.moves = g_view.moves;
                    v.localTurn = g_view.localTurn;
                    v.adventure = g_view.adventure;
                    v.dpKey = g_view.dpKey;
                    v.dpFound = g_view.dpFound;
                    v.dpTotal = g_view.dpTotal;
                    v.dpMinScore = g_view.dpMinScore;
                    v.dpScore = g_view.dpScore;
                    v.dpPremiumTiles = g_view.dpPremiumTiles;
                    v.dpMissing = g_view.dpMissing;
                    v.dpBonus = g_view.dpBonus;
                }
                ImGui::Text("Game: %s", v.modeName.c_str());
                if (!v.dictLine.empty())
                    ImGui::TextDisabled("%s", v.dictLine.c_str());
                if (!v.refusal.empty()) {
                    ImGui::TextColored(ImVec4(1, 0.45f, 0.4f, 1),
                                       "%s", v.refusal.c_str());
                }
                ImGui::Separator();

                if (v.mode == V2Mode::Placement ||
                    v.mode == V2Mode::Adventure) {
                    if (v.adventure)
                        ImGui::TextDisabled(
                            "Adventure auto-play shares the "
                            "placement input path; it is UNTESTED "
                            "in Adventure.");
                    if (!v.localTurn) {
                        ImGui::TextWrapped(
                            "Waiting for your turn.");
                    } else if (v.moves.empty()) {
                        ImGui::TextWrapped("No moves found.");
                    } else {
                        for (size_t i = 0; i < v.moves.size();
                             ++i) {
                            ImGui::Text("%2zu. %-12s %4d   %s",
                                        i + 1,
                                        v.moves[i].word.c_str(),
                                        v.moves[i].score,
                                        v.moves[i].uses.c_str());
                        }
                    }
                    bool ap = g_v2AutoplayEnabled.load();
                    if (tier >= 2) {
                        if (ImGui::Checkbox("Auto-play (Premium)",
                                            &ap))
                            g_v2AutoplayEnabled.store(ap);
                        ImGui::TextDisabled(
                            "Drag cadence 10 ms (built-in "
                            "default).");
                    } else {
                        ImGui::TextDisabled(
                            "Auto-play requires Premium.");
                    }
                    if (tier < 1)
                        ImGui::TextDisabled(
                            "Highlight requires Basic or "
                            "Premium.");
                } else if (v.mode == V2Mode::Daily) {
                    if (tier < 2) {
                        ImGui::TextWrapped(
                            "Daily Puzzle requires Premium.");
                    } else {
                        ImGui::Text("Progress: %d / %d words, "
                                    "score %d (goal %d)",
                                    v.dpFound, v.dpTotal,
                                    v.dpScore, v.dpMinScore);
                        ImGui::TextDisabled(
                            "Suggestions only: wheel tile "
                            "positions were never captured, so "
                            "this mode has no highlight and no "
                            "auto-play.");
                        if (v.dpPremiumTiles)
                            ImGui::TextColored(
                                ImVec4(1, 0.8f, 0.4f, 1),
                                "Premium tiles on the wheel: "
                                "bonus-word scores may differ.");
                        if (!v.dpMissing.empty()) {
                            ImGui::Text("Still needed:");
                            for (auto& sg : v.dpMissing) {
                                if (sg.score >= 0)
                                    ImGui::Text("  %s  (%d)",
                                                sg.word.c_str(),
                                                sg.score);
                                else
                                    ImGui::Text("  %s",
                                                sg.word.c_str());
                            }
                        }
                        if (!v.dpBonus.empty()) {
                            ImGui::Text("Bonus words:");
                            int shown = 0;
                            for (auto& sg : v.dpBonus) {
                                if (shown++ >= 12) break;
                                ImGui::Text("  %s  (%d)",
                                            sg.word.c_str(),
                                            sg.score);
                            }
                        }
                    }
                } else if (v.mode == V2Mode::Refused) {
                    ImGui::TextWrapped(
                        "This mode is not active in this build. "
                        "See the note above.");
                } else {
                    ImGui::TextWrapped(
                        "Open a game and your moves will appear "
                        "here.");
                }

                ImGui::Separator();
                if (ImGui::CollapsingHeader("Bug report")) {
                    static const char* kCats[] = {
                        "Highlight wrong", "No moves shown",
                        "Wrong move or score",
                        "Game mode not supported", "Menu problem",
                        "Other"};
                    static int catIdx = 5;
                    if (ImGui::Combo("Category", &catIdx, kCats,
                                     6)) {
                        std::snprintf(g_bugCategory,
                                      sizeof(g_bugCategory), "%s",
                                      kCats[catIdx]);
                    }
                    ImGui::InputTextMultiline(
                        "Details", g_bugDetails,
                        sizeof(g_bugDetails), ImVec2(0, 120));
                    long cd = BugCooldownRemainingSec();
                    bool busy = g_bugBusy.load();
                    if (busy) {
                        ImGui::TextDisabled("Sending...");
                    } else if (cd > 0) {
                        ImGui::TextDisabled(
                            "Please wait %ld s before another "
                            "report.",
                            cd);
                    } else if (ImGui::Button("Send bug report")) {
                        g_bugBusy.store(true);
                        std::thread(BugReportWorker,
                                    std::string(g_bugCategory),
                                    std::string(g_bugDetails))
                            .detach();
                    }
                    std::string st;
                    {
                        std::lock_guard<std::mutex> lk(g_bugMu);
                        st = g_bugStatus;
                    }
                    if (!st.empty())
                        ImGui::TextWrapped("%s", st.c_str());
                }
                ImGui::Separator();
                ImGui::TextDisabled(
                    "Volume Up opens this menu, Volume Down "
                    "closes it.");
            }
        }
        ImGui::End();
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ---- Tick loop + bootstrap ----

static void TickLoop() {
    // v2 mode machine: readers self-gate on the live session;
    // the shell tick publishes the view (mode, suggestions,
    // highlight plan, refusal state) for the render thread.
    long iter = 0;
    for (;;) {
        ++iter;
        if (g_license.Tier() >= 1) AdsPinTick();
        PlacementTickEntry();
        DailyPuzzleTick();
        V2ShellTick();
        if (V2AutoplayWanted()) AutoplayTick();
        if (iter % 25 == 0)
            LABLOGI("v2: heartbeat iter=%ld injectCalls=%ld",
                    iter, g_injectCalls.load());
        LabShotPoll();
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
}

static bool WaitForLib(const char* name, int tries) {
    for (int i = 0; i < tries; ++i) {
        void* h = dlopen(name, RTLD_NOLOAD | RTLD_NOW);
        if (h) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    return false;
}

static void Bootstrap() {
    LabFileLogger::Get().Init();
    LABLOGI("v2: scrabble-go-suggester-v2 payload %s starting "
            "(placement family + Adventure + Daily Puzzle; "
            "arena modes parked)",
            SG_LAB_VERSION_STR);

    // Capture plumbing: install the swap hook (retry while
    // libunity.so finishes loading).
    for (int i = 0; i < 60 && !InstallSwapHook(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    if (!g_origSwap)
        LABLOGE("lab: eglSwapBuffers hook FAILED - screenshots "
                "unavailable, experiments continue");

    // Input hook: inline-hook the nativeInjectEvent function
    // itself (see the input-hook section above). Retried for
    // ~20 s — the registration table the finder reads can lag
    // libunity's load. Failure is not fatal: the readers do not
    // need it, but the menu then gets no input and autoplay
    // cannot synthesize events.
    for (int i = 0; i < 40 && !g_inputHookDone; ++i) {
        InstallInputHook();
        if (g_inputHookDone) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (!g_inputHookInstalled &&
        LabInputHookMode() == lab::InputHookMode::kPatch)
        LABLOGW("v2: input hook NOT installed - menu input and "
                "autoplay synthesis unavailable (see the finder "
                "lines above)");

    if (!WaitForLib("libil2cpp.so", 240)) {
        LABLOGE("lab: libil2cpp.so never appeared - experiments dark");
        return;
    }
    bool apiOk = false;
    for (int i = 0; i < 120 && !apiOk; ++i) {
        apiOk = Api().Load();
        if (!apiOk)
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (!apiOk) {
        LABLOGE("lab: il2cpp API resolve FAILED after retries");
        return;
    }
    void* domain = nullptr;
    for (int i = 0; i < 240 && !domain; ++i) {
        domain = Api().Domain();
        if (!domain)
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (!domain) {
        LABLOGE("lab: il2cpp domain never came up - experiments dark");
        return;
    }
    Api().EnsureThreadAttached();
    LABLOGI("v2: resolver ready (domain %p) - starting tick loop",
            domain);
    CoreRef();
    LabResolveShared();
    V2LicenseInit();
    TickLoop();
}

static void* BootstrapEntry(void*) {
    Bootstrap();
    return nullptr;
}

static std::atomic<bool> g_initStarted{false};

// Payload entry point (ABI unchanged so the existing lab stub
// loads this lib as-is). The second argument is the stub's
// nativeInjectEvent pointer: v2 cross-checks it against the
// registration table, and (the product's behaviour) hooks that
// very function when it validates — the table scan is the other
// source of the entry to inline-hook. The "originals" the hooks
// forward to are the A64HookFunction trampolines.
extern "C" JNIEXPORT int JNICALL
SgPayloadInit(JavaVM* vm, void* nativeInjectFn) {
    if (!vm) return -1;
    bool expected = false;
    if (!g_initStarted.compare_exchange_strong(expected, true))
        return 0;
    g_vm = vm;
    g_stubInjectFn = nativeInjectFn;
    pthread_t thread;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    int rc = pthread_create(&thread, &attr, BootstrapEntry, nullptr);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        g_initStarted.store(false);
        return rc;
    }
    return 0;
}
