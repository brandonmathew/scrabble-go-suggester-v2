# Scrabble GO Suggester v2

A from-scratch rebuild of the Scrabble GO suggester payload: a
native C++ game lib loaded by the existing stub through the
`SgPayloadInit(JavaVM*, void*)` ABI. The stub downloads only
the payload named by the channel manifest — nothing is
bundled in the APK.

## Layout (layered, per the rebuild research)

- `sdk/` — platform shell: IL2CPP resolver, GOT/input hooks,
  per-build-seed string obfuscation (`sgobf.h`), JSON, logging.
- `core/` — pure logic (host-tested): rack/dictionary helpers,
  the live-DAWG membership walk, autoplay cadence and loop
  rules, the blank-picker letter identification.
- `model/` — the generated-model constants for the current
  game build (enum tables, live Dawg node fingerprints).
- `solvers/` — one DAWG core with strategies: placement DFS,
  Daily Puzzle wheel enumeration; the three locale tables.
- `shell/` — KeyAuth licensing (exact-match tiers), the bug
  report zip builder.
- `src/payload.cpp` — mode modules + presentation: the
  placement/Adventure readers, the Daily Puzzle reader, the
  auto-play state machine, the custom ImGui overlay.
- `tests/` — host test suite (no device needed).
- `tools/` — per-build seed, font header and webhook header
  generators. The bug-report webhook is injected at build
  time into the build directory only; it is never committed.

## Mode support

| Mode | Suggestions | Highlight | Auto-play |
| --- | --- | --- | --- |
| Placement family (Modern/Classic, Gauntlet/Blitz/Tournament variants) | yes | yes (Basic+) | yes (Premium) |
| Adventure | yes | yes (Basic+) | implemented via the placement input path — **untested in Adventure** |
| Daily Puzzle | yes (Premium) | no — wheel positions never captured | no |
| Arena (SitNGo / Tumbler / Word Drop) | parked | parked | parked |
| Showdown / Duels / Education / Rush | no device data yet | — | — |
| Word Summit / Objectives / Express | not present in this client build — detected compositions refuse with a menu note | | |

Drift defence: each session verifies the game's loaded
dictionary fingerprint and inventories the module list; a
drifted or unmodelled mode refuses with a clear menu note
instead of degrading silently, and a predicted-vs-awarded
score mismatch refuses the session.

Tiers (KeyAuth, subscription name in slot 0, exact match):
Free = placement suggestions only; Basic = + highlight and
the NoAds pin; Premium = everything (Adventure, Daily
Puzzle, auto-play).

## Build

    ./build.sh        # NDK r27c, arm64-v8a; output in build/

Host tests:

    g++ -std=c++17 -I. -I sdk tests/test_host.cpp \
        solvers/dawg_gb.cpp solvers/dawg_naspa.cpp \
        solvers/dawg_us.cpp -o /tmp/test_v2 && /tmp/test_v2

Auto-play drag cadence is 10 ms by default (the proven V2
input recipe otherwise: 18 MOVEs, final MOVE exactly on
target, ~250 ms hold, UP on target).
