
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

extern const uint32_t kDawgGbNodes[];
extern const uint32_t kDawgGbCount;
extern const uint32_t kDawgGbWords;
extern const uint32_t kDawgNaspaNodes[];
extern const uint32_t kDawgNaspaCount;
extern const uint32_t kDawgNaspaWords;
extern const uint32_t kDawgUsNodes[];
extern const uint32_t kDawgUsCount;
extern const uint32_t kDawgUsWords;

namespace solver {

inline int LetterValue(int l) {
    static const int kVals[26] = {1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3,
                                  1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
    return (l >= 0 && l < 26) ? kVals[l] : 0;
}

struct Dawg {
    const uint32_t* nodes = nullptr;
    uint32_t count = 0;

    static inline int Letter(uint32_t n) { return (int)(n & 31u); }
    static inline bool LastChild(uint32_t n) { return (n >> 5) & 1u; }
    static inline bool EndOfWord(uint32_t n) { return (n >> 5) & 4u; }
    static inline uint32_t Child(uint32_t n) { return n >> 8; }
    static constexpr uint32_t kNoList = 0xFFFFFFu;
    static constexpr uint32_t kNone = 0xFFFFFFFFu;

    uint32_t FindEdge(uint32_t head, int l) const {
        if (head == kNoList || head >= count) return kNone;
        uint32_t i = head;
        for (;;) {
            uint32_t n = nodes[i];
            if (Letter(n) == l) return i;
            if (LastChild(n)) return kNone;
            if (++i >= count) return kNone;
        }
    }

    bool HasWord(const char* w, size_t len) const {
        uint32_t head = 0;
        uint32_t e = kNone;
        for (size_t i = 0; i < len; ++i) {
            e = FindEdge(head, w[i] - 'a');
            if (e == kNone) return false;
            head = Child(nodes[e]);
        }
        return e != kNone && EndOfWord(nodes[e]);
    }
    bool HasWord(const std::string& w) const { return HasWord(w.data(), w.size()); }
};

inline Dawg GameDawg() { return Dawg{kDawgGbNodes, kDawgGbCount}; }

enum DictId : int {
    kDictUnsupported = -1,
    kDictGb = 0,
    kDictNaspa = 1,
    kDictUs = 2,
};

inline Dawg DawgForDict(int id) {
    switch (id) {
        case kDictGb: return Dawg{kDawgGbNodes, kDawgGbCount};
        case kDictNaspa: return Dawg{kDawgNaspaNodes, kDawgNaspaCount};
        case kDictUs: return Dawg{kDawgUsNodes, kDawgUsCount};
        default: return Dawg{};
    }
}

inline uint32_t DawgWordCount(int id) {
    switch (id) {
        case kDictGb: return kDawgGbWords;
        case kDictNaspa: return kDawgNaspaWords;
        case kDictUs: return kDawgUsWords;
        default: return 0;
    }
}

inline const char* DictBundleName(int id) {
    switch (id) {
        case kDictGb: return "en_gb";
        case kDictNaspa: return "en_naspa";
        case kDictUs: return "en_us";
        default: return "unsupported";
    }
}

struct BoardIn {
    int W = 15, H = 15;
    int letter[225];
    bool blank[225];
    uint8_t tm[225];
    uint8_t wm[225];
    bool start[225];
    // Per-square score override (Adventure golden tiles):
    // -1 = none; otherwise an existing tile on the square
    // scores this instead of its face value, and the value
    // replaces the letter score before premiums in cross
    // sums. Premiums never apply to existing tiles, so this
    // is a plain substitution for board tiles.
    int scoreOverride[225];
    // Blocked squares (Adventure Template Invalid): can
    // never hold a tile — words may neither be placed on
    // them nor pass through them.
    bool blocked[225];
    bool bingo = true;
    BoardIn() {
        std::memset(letter, -1, sizeof(letter));
        std::memset(blank, 0, sizeof(blank));
        std::memset(tm, 1, sizeof(tm));
        std::memset(wm, 1, sizeof(wm));
        std::memset(start, 0, sizeof(start));
        for (int i = 0; i < 225; ++i) scoreOverride[i] = -1;
        std::memset(blocked, 0, sizeof(blocked));
    }
    int FaceValue(int idx) const {
        return letter[idx] < 0 ? 0 : (blank[idx] ? 0 : LetterValue(letter[idx]));
    }
    // What an existing tile on idx contributes to any word
    // through it: its score override when it has one, else
    // its face value.
    int ScoreValue(int idx) const {
        return scoreOverride[idx] >= 0 ? scoreOverride[idx]
                                       : FaceValue(idx);
    }
};

struct Move {
    std::string word;
    int score = 0;
    int row = 0, col = 0;
    bool down = false;
    std::string uses;
    // Parallel to uses: '1' where the placed tile carried a
    // score override (a golden rack tile), '0' otherwise.
    std::string usesOv;
    int tilesUsed = 0;
    std::string placeKey;
    int cellR = 0, cellC = 0;
};

struct Solver {
    Dawg dawg;
    BoardIn b;
    bool transposed = false;
    uint32_t crossMask[225];
    int crossSum[225];
    bool hasCross[225];
    bool anchor[225];
    bool boardEmpty = true;
    // Rack as tile instances (not counts) so a per-slot
    // score override (a golden rack tile) stays attached to
    // the tile that carries it: rkLetter -1 = blank tile,
    // rkOverride -1 = no override.
    int rkLetter[16];
    int rkOverride[16];
    bool rkUsed[16];
    int rkCount = 0;
    std::vector<Move> moves;

    void ComputeCrossChecks() {
        for (int r = 0; r < b.H; ++r) {
            for (int c = 0; c < b.W; ++c) {
                int idx = r * b.W + c;
                crossMask[idx] = 0x3FFFFFFu;
                crossSum[idx] = 0;
                hasCross[idx] = false;
                if (b.letter[idx] >= 0 || b.blocked[idx]) continue;
                int up = r - 1;
                while (up >= 0 && b.letter[up * b.W + c] >= 0) --up;
                int down = r + 1;
                while (down < b.H && b.letter[down * b.W + c] >= 0) ++down;
                int runTiles = (r - 1 - up) + (down - r - 1);
                if (runTiles == 0) continue;
                hasCross[idx] = true;
                int sum = 0;
                std::string pre, post;
                for (int rr = up + 1; rr < r; ++rr) {
                    pre += (char)('a' + b.letter[rr * b.W + c]);
                    sum += b.ScoreValue(rr * b.W + c);
                }
                for (int rr = r + 1; rr < down; ++rr) {
                    post += (char)('a' + b.letter[rr * b.W + c]);
                    sum += b.ScoreValue(rr * b.W + c);
                }
                crossSum[idx] = sum;
                uint32_t mask = 0;
                std::string w = pre + "?" + post;
                for (int l = 0; l < 26; ++l) {
                    w[pre.size()] = (char)('a' + l);
                    if (dawg.HasWord(w)) mask |= (1u << l);
                }
                crossMask[idx] = mask;
            }
        }
    }

    void ComputeAnchors() {
        boardEmpty = true;
        for (int i = 0; i < b.W * b.H; ++i)
            if (b.letter[i] >= 0) boardEmpty = false;
        for (int r = 0; r < b.H; ++r) {
            for (int c = 0; c < b.W; ++c) {
                int idx = r * b.W + c;
                bool a = false;
                if (b.letter[idx] < 0 && !b.blocked[idx]) {
                    if (boardEmpty) {
                        a = b.start[idx];
                    } else {
                        a = (r > 0 && b.letter[idx - b.W] >= 0) ||
                            (r + 1 < b.H && b.letter[idx + b.W] >= 0) ||
                            (c > 0 && b.letter[idx - 1] >= 0) ||
                            (c + 1 < b.W && b.letter[idx + 1] >= 0);
                    }
                }
                anchor[idx] = a;
            }
        }
    }

    char wordBuf[32];
    char usesBuf[16];
    int placedIdx[16];
    int placedLetter[16];
    bool placedBlank[16];
    bool placedOv[16];

    void Record(int r, int startC, int len, int placed, int mainSum,
                int wmProd, int crossTotal) {
        Move m;
        m.word.assign(wordBuf, wordBuf + len);
        for (auto& ch : m.word) ch = (char)(ch - 'a' + 'A');
        m.score = mainSum * wmProd + crossTotal +
                  (placed == 7 && b.bingo ? 50 : 0);
        m.tilesUsed = placed;
        m.uses.assign(usesBuf, usesBuf + placed);
        m.usesOv.clear();
        for (int i = 0; i < placed; ++i)
            m.usesOv += placedOv[i] ? '1' : '0';
        if (transposed) {
            m.row = startC;
            m.col = r;
            m.down = true;
        } else {
            m.row = r;
            m.col = startC;
            m.down = false;
        }
        std::string key;
        for (int i = 0; i < placed; ++i) {
            int idx = placedIdx[i];
            int rr = transposed ? idx % b.W : idx / b.W;
            int cc = transposed ? idx / b.W : idx % b.W;
            if (i == 0) { m.cellR = rr; m.cellC = cc; }
            key += std::to_string(rr * 15 + cc);
            key += ':';
            key += (char)('a' + placedLetter[i]);
            key += ';';
        }
        m.placeKey = key;
        moves.push_back(std::move(m));
    }

    void Extend(int r, int c, uint32_t head, int len, bool wordEndsHere,
                int placed, int mainSum, int wmProd, int crossTotal,
                bool connected, int startC, int coverCol) {
        auto covers = [&]() {
            return coverCol < 0 || (startC <= coverCol && coverCol < c);
        };
        if (c >= b.W) {
            if (wordEndsHere && placed >= 1 && len >= 2 && connected && covers())
                Record(r, startC, len, placed, mainSum, wmProd, crossTotal);
            return;
        }
        int idx = r * b.W + c;
        if (b.letter[idx] >= 0) {
            int l = b.letter[idx];
            uint32_t e = dawg.FindEdge(head, l);
            if (e == Dawg::kNone) return;
            wordBuf[len] = (char)('a' + l);
            Extend(r, c + 1, Dawg::Child(dawg.nodes[e]), len + 1,
                   Dawg::EndOfWord(dawg.nodes[e]), placed,
                   mainSum + b.ScoreValue(idx), wmProd, crossTotal, true,
                   startC, coverCol);
            return;
        }
        if (b.blocked[idx]) {
            // A blocked square can never hold a tile: a
            // word may end in front of it, never on or
            // through it.
            if (wordEndsHere && placed >= 1 && len >= 2 && connected &&
                covers())
                Record(r, startC, len, placed, mainSum, wmProd,
                       crossTotal);
            return;
        }
        if (wordEndsHere && placed >= 1 && len >= 2 && connected && covers())
            Record(r, startC, len, placed, mainSum, wmProd, crossTotal);
        if (head == Dawg::kNoList) return;
        uint32_t mask = crossMask[idx];
        if (!mask) return;
        int tm = b.tm[idx], wm = b.wm[idx];
        uint32_t i = head;
        for (;;) {
            uint32_t n = dawg.nodes[i];
            int l = Dawg::Letter(n);
            if (mask & (1u << l)) {
                // Real-tile placements: one branch per
                // DISTINCT score override among the unused
                // rack tiles of this letter (normally a
                // single branch — every tile plain; a golden
                // tile of the same letter adds one more). The
                // placed tile's value is its override when it
                // has one, else the letter value; the square's
                // letter multiplier applies on top of either,
                // then the word multipliers (the standard
                // rule — word-multiplier stacking on an
                // override is device-proven; the score net
                // guards the rest).
                int seenOv[16];
                int nSeenOv = 0;
                for (int t = 0; t < rkCount; ++t) {
                    if (rkUsed[t] || rkLetter[t] != l) continue;
                    int ov = rkOverride[t];
                    bool dup = false;
                    for (int s = 0; s < nSeenOv; ++s)
                        if (seenOv[s] == ov) { dup = true; break; }
                    if (dup) continue;
                    seenOv[nSeenOv++] = ov;
                    rkUsed[t] = true;
                    int v = ov >= 0 ? ov : LetterValue(l);
                    int crossAdd = hasCross[idx]
                                       ? (crossSum[idx] + v * tm) * wm
                                       : 0;
                    wordBuf[len] = (char)('a' + l);
                    usesBuf[placed] = (char)('A' + l);
                    placedIdx[placed] = idx;
                    placedLetter[placed] = l;
                    placedBlank[placed] = false;
                    placedOv[placed] = ov >= 0;
                    Extend(r, c + 1, Dawg::Child(n), len + 1,
                           Dawg::EndOfWord(n), placed + 1,
                           mainSum + v * tm, wmProd * wm,
                           crossTotal + crossAdd,
                           connected || anchor[idx], startC, coverCol);
                    rkUsed[t] = false;
                }
                // Blank placement: any unused blank tile
                // (interchangeable — one branch). A blank
                // scores 0 as any letter; overrides never
                // apply to blanks.
                for (int t = 0; t < rkCount; ++t) {
                    if (rkUsed[t] || rkLetter[t] >= 0) continue;
                    rkUsed[t] = true;
                    wordBuf[len] = (char)('a' + l);
                    usesBuf[placed] = (char)('a' + l);
                    placedIdx[placed] = idx;
                    placedLetter[placed] = l;
                    placedBlank[placed] = true;
                    placedOv[placed] = false;
                    Extend(r, c + 1, Dawg::Child(n), len + 1,
                           Dawg::EndOfWord(n), placed + 1,
                           mainSum, wmProd * wm, crossTotal +
                               (hasCross[idx] ? crossSum[idx] * wm : 0),
                           connected || anchor[idx], startC, coverCol);
                    rkUsed[t] = false;
                    break;
                }
            }
            if (Dawg::LastChild(n)) break;
            if (++i >= dawg.count) break;
        }
    }

    void GenerateOneDirection() {
        ComputeCrossChecks();
        ComputeAnchors();
        for (int r = 0; r < b.H; ++r) {
            int coverCol = -1;
            if (boardEmpty) {
                for (int c = 0; c < b.W; ++c)
                    if (b.start[r * b.W + c]) coverCol = c;
                if (coverCol < 0) continue;
            }
            for (int s = 0; s < b.W; ++s) {
                if (s > 0 && b.letter[r * b.W + s - 1] >= 0) continue;
                if (boardEmpty && s > coverCol) continue;
                Extend(r, s, 0, 0, false, 0, 0, 1, 0, false, s, coverCol);
            }
        }
    }

    // rackOverride is parallel to rackTiles (-1 = no
    // override; a short or empty vector means no overrides
    // at all). Overrides on blank tiles are ignored: a
    // blank scores 0 as any letter.
    std::vector<Move> SolveWithDawg(const BoardIn& in,
                                    const std::vector<int>& rackTiles,
                                    const std::vector<int>& rackOverride,
                                    int topN, const Dawg& d) {
        moves.clear();
        rkCount = 0;
        for (size_t i = 0; i < rackTiles.size() && rkCount < 16; ++i) {
            int t = rackTiles[i];
            if (t >= 26) continue;
            rkLetter[rkCount] = t;
            rkOverride[rkCount] =
                (i < rackOverride.size() && t >= 0)
                    ? rackOverride[i]
                    : -1;
            rkUsed[rkCount] = false;
            ++rkCount;
        }
        dawg = d;
        b = in;
        transposed = false;
        GenerateOneDirection();
        BoardIn t;
        t.W = in.H;
        t.H = in.W;
        for (int r = 0; r < in.H; ++r)
            for (int c = 0; c < in.W; ++c) {
                int src = r * in.W + c, dst = c * in.W + r;
                t.letter[dst] = in.letter[src];
                t.blank[dst] = in.blank[src];
                t.tm[dst] = in.tm[src];
                t.wm[dst] = in.wm[src];
                t.start[dst] = in.start[src];
                t.scoreOverride[dst] = in.scoreOverride[src];
                t.blocked[dst] = in.blocked[src];
                t.bingo = in.bingo;
            }
        b = t;
        transposed = true;
        GenerateOneDirection();
        std::sort(moves.begin(), moves.end(),
                  [](const Move& a, const Move& c) {
                      if (a.placeKey != c.placeKey) return a.placeKey < c.placeKey;
                      return a.score > c.score;
                  });
        moves.erase(std::unique(moves.begin(), moves.end(),
                                [](const Move& a, const Move& c) {
                                    return a.placeKey == c.placeKey;
                                }),
                    moves.end());
        for (auto& m : moves) {
            if (m.tilesUsed != 1) continue;
            int r = m.cellR, c = m.cellC;
            int placedLetter = -1;
            {
                size_t colon = m.placeKey.find(':');
                if (colon != std::string::npos)
                    placedLetter = m.placeKey[colon + 1] - 'a';
            }
            if (placedLetter < 0) continue;
            auto runWord = [&](bool horiz, int& sr, int& sc) {
                int dr = horiz ? 0 : 1, dc = horiz ? 1 : 0;
                int r0 = r, c0 = c;
                for (;;) {
                    int pr = r0 - dr, pc = c0 - dc;
                    if (pr < 0 || pc < 0 || in.letter[pr * in.W + pc] < 0)
                        break;
                    r0 = pr; c0 = pc;
                }
                std::string w;
                int rr = r0, cc = c0;
                while (rr < in.H && cc < in.W) {
                    int li = (rr == r && cc == c)
                                 ? placedLetter
                                 : in.letter[rr * in.W + cc];
                    if (li < 0) break;
                    w += (char)('A' + li);
                    rr += dr; cc += dc;
                }
                sr = r0; sc = c0;
                return w;
            };
            int asr, asc, dsr, dsc;
            std::string aw = runWord(true, asr, asc);
            std::string dw = runWord(false, dsr, dsc);
            if (dw.size() > aw.size()) {
                m.word = dw; m.down = true; m.row = dsr; m.col = dsc;
            } else {
                m.word = aw; m.down = false; m.row = asr; m.col = asc;
            }
        }
        std::sort(moves.begin(), moves.end(),
                  [](const Move& a, const Move& c) {
                      if (a.score != c.score) return a.score > c.score;
                      if (a.word != c.word) return a.word < c.word;
                      if (a.row != c.row) return a.row < c.row;
                      if (a.col != c.col) return a.col < c.col;
                      return a.down < c.down;
                  });
        if ((int)moves.size() > topN) moves.resize((size_t)topN);
        return moves;
    }

    std::vector<Move> SolveWithDawg(const BoardIn& in,
                                    const std::vector<int>& rackTiles,
                                    int topN, const Dawg& d) {
        return SolveWithDawg(in, rackTiles, std::vector<int>(),
                             topN, d);
    }

    std::vector<Move> Solve(const BoardIn& in, const std::vector<int>& rackTiles,
                            int topN) {
        return SolveWithDawg(in, rackTiles, topN, GameDawg());
    }
};

}
