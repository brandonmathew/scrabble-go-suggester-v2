// model/model.hpp — GENERATED-MODEL CONSTANTS for Scrabble GO 1.116.0
// (versionCode 1981160001, Unity 6000.0.62f1, metadata v31).
//
// Phase 0 "dump-pipeline-lite": these tables are transcribed from the
// current dump (dump.cs enums) and the device-proven dictionary
// fingerprints recorded during Stage 1. They are the values the
// runtime health check compares the LIVE game against; a mismatch is
// drift and the affected mode refuses (Brandon's rule: refuse with a
// clear note, never degrade silently).
//
// Regenerate by re-dumping the game and updating this file; the
// host tests pin every value below.
#pragma once

#include <cstdint>

namespace model {

// ---- Game identity -------------------------------------------------
inline constexpr const char* kGameVersionName = "1.116.0";
inline constexpr long kGameVersionCode = 1981160001L;

// ---- Scrabble.Common.Enums.GameMode (dump.cs, 17 values) -----------
enum GameMode : int {
    kModeUnknown = -1,
    kModeClassic = 0,
    kModeModern = 1,
    kModeTournament = 2,
    kModeSitNGo = 3,        // Arena wrapper
    kModeDuel = 4,
    kModeExpress = 5,
    kModeDailyPuzzle = 6,
    kModeShowdown = 7,
    kModeAdventure = 8,
    kModeEducation = 9,
    kModeBlitz = 10,
    kModeScrabbleDotCom = 11,
    kModeGauntlet = 12,
    kModeModernPve = 13,
    kModeObjective = 14,
    kModeWordSummit = 15,
};

// ---- Scrabble.Common.Enums.GameType (dump.cs) ----------------------
enum GameType : int {
    kTypeUndefined = 0,
    kTypeScrabble = 6,      // placement family (incl. Adventure)
    kTypeTumbler = 7,       // Arena — PARKED, not in this build
    kTypeWordFind = 8,      // Arena Word Drop — PARKED
    kTypeAnagram = 9,       // rides the Daily Puzzle header
};

// ---- ArenaTypes (dump.cs) ------------------------------------------
enum ArenaType : int { kArenaScrabble = 1, kArenaTumbler = 2, kArenaWordDrop = 3 };

// ---- GameLocale (GameHeaderDataParcel.GameLocale, device-proven) ---
enum GameLocale : int {
    kLocaleEnUs = 1,        // -> en_us
    kLocaleEnGb = 2,        // -> en_gb
    kLocaleEnNaspa = 10,    // -> en_naspa
};

// ---- Live Dawg fingerprints ----------------------------------------
// The node count of the DAWG the game itself has LOADED, read live
// from Dawg._numNodes (Stage 1, device-proven 2026-11-30: Brandon's
// phone loaded exactly these values). Anything else = a downloaded
// bundle revision / drift.
inline constexpr int LiveDawgNodes(int locale) {
    switch (locale) {
        case kLocaleEnNaspa: return 244887;
        case kLocaleEnGb: return 343506;
        case kLocaleEnUs: return 206629;
        default: return -1;
    }
}

// ---- Compiled-in solver DAWG tables --------------------------------
// Node counts of the packed tables in solvers/dawg_*.cpp (decoded
// from the game's own shipped bundles; a different packing from the
// live Dawg, hence different counts — do not confuse the two).
inline constexpr uint32_t kSolverDawgNodesGb = 192457;
inline constexpr uint32_t kSolverDawgWordsGb = 280887;
inline constexpr uint32_t kSolverDawgNodesNaspa = 138553;
inline constexpr uint32_t kSolverDawgWordsNaspa = 196601;
inline constexpr uint32_t kSolverDawgNodesUs = 126347;
inline constexpr uint32_t kSolverDawgWordsUs = 161818;

// ---- PremiumTile.Type (Tumbler/WordFind parcels, dump.cs) ----------
enum PremiumType : int {
    kPremiumDisabled = -1,
    kPremiumNone = 0,
    kPremiumDL = 1,
    kPremiumDW = 2,
    kPremiumTL = 3,
    kPremiumTW = 4,
};

// ---- BoardSquareMultiplier (BoardLayout squares, device legend) ----
// 1=DL 2=TL 3=DW 4=TW 5=Remove (Stage 1 placement logs).
enum SquareMult : int {
    kSqNone = 0, kSqDL = 1, kSqTL = 2, kSqDW = 3, kSqTW = 4, kSqRemove = 5,
};

// ---- SquareTemplate (Adventure special squares, dump.cs) -----------
enum SquareTemplate : int {
    kTplDefault = 0,
    kTplPremium = 1,
    kTplGenerator = 2,
    kTplFlying = 3,
    kTplGoldenTile = 4,
    kTplAdventuresPremium = 5,
    kTplAdventuresDefault = 6,
    kTplRandomPremium = 7,
    kTplFinishLine = 8,
    kTplInvalid = 9,
};

// ---- WinningCondition byte flags (Adventure, dump.cs) --------------
enum WinCond : uint8_t { kWinTargetScore = 1, kWinFinishLine = 2 };

}  // namespace model
