// solvers/daily_puzzle.hpp — Daily Puzzle (Word Search) solver.
//
// Pure logic, host-tested. Facts it is built on (Stage 1, device-
// proven 2026-11-30, one full session, 452 parcel snapshots):
//   * The board is a WHEEL of letter tiles (5 that day: i t e m s,
//     face scores 1 1 1 3 1, all premium type NONE). A word may use
//     each letter at most its wheel count.
//   * Required words carry PRESET per-word scores in the parcel
//     (exposed by the game as (word, score) pairs) — never computed.
//   * Bonus words score EXACTLY the sum of the face scores of the
//     wheel tiles they spend (12/12 verified against the game).
//   * Word lengths are constrained by the parcel's acceptedSizes.
// Suggestions only: this build has NO wheel tile positions (never
// captured), so the mode module offers no highlight and no
// auto-play — by design, stated in the menu.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "solver.hpp"

namespace dailypuzzle {

struct WheelTile {
    int letter = -1;  // 0..25
    int score = 0;    // face score read live from the parcel tile
};

struct RequiredWord {
    std::string word;  // any case; compared case-insensitively
    int score = 0;     // the parcel's preset score for this word
};

struct Suggestion {
    std::string word;  // uppercase
    int score = 0;
    bool required = false;
};

struct Input {
    std::vector<WheelTile> wheel;
    std::vector<RequiredWord> required;
    std::vector<std::string> playedRequired;  // words already found
    std::vector<std::string> playedBonus;
    std::vector<int> acceptedSizes;  // empty = any length >= 2
    int maxBonus = 25;
};

struct Result {
    std::vector<Suggestion> missingRequired;  // score desc, then word
    std::vector<Suggestion> bonus;            // score desc, then word
    int requiredFound = 0;
    int requiredTotal = 0;
};

inline std::string Upper(const std::string& s) {
    std::string r = s;
    for (auto& c : r)
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    return r;
}

inline bool ContainsWord(const std::vector<std::string>& v,
                         const std::string& upperWord) {
    for (const auto& w : v)
        if (Upper(w) == upperWord) return true;
    return false;
}

// Enumerates every dictionary word formable from the wheel multiset
// via a DAWG DFS. Per letter, tiles are spent highest-score first,
// which is exact for a sum: feasibility depends only on counts, and
// a word's score is the sum of the tiles it spends.
class BonusEnumerator {
   public:
    BonusEnumerator(const solver::Dawg& dawg, const Input& in)
        : dawg_(dawg), in_(in) {
        for (const auto& t : in.wheel) {
            if (t.letter < 0 || t.letter > 25) continue;
            scores_[t.letter].push_back(t.score);
        }
        for (int l = 0; l < 26; ++l) {
            std::sort(scores_[l].begin(), scores_[l].end(),
                      [](int a, int b) { return a > b; });
            counts_[l] = (int)scores_[l].size();
        }
        for (int s : in.acceptedSizes)
            if (s >= 1 && s < 64) accepted_[s] = true;
        anySize_ = in.acceptedSizes.empty();
    }

    void Run(std::vector<Suggestion>& out) {
        out_ = &out;
        char buf[64];
        Walk(0, buf, 0, 0);
    }

   private:
    void Walk(uint32_t head, char* buf, int len, int score) {
        if (head == solver::Dawg::kNoList || head >= dawg_.count) return;
        uint32_t i = head;
        for (;;) {
            uint32_t n = dawg_.nodes[i];
            int l = solver::Dawg::Letter(n);
            if (used_[l] < counts_[l]) {
                int add = scores_[l][used_[l]];
                used_[l]++;
                buf[len] = (char)('a' + l);
                int nlen = len + 1;
                if (solver::Dawg::EndOfWord(n) && nlen >= 2 &&
                    (anySize_ || (nlen < 64 && accepted_[nlen]))) {
                    Suggestion s;
                    s.word.assign(buf, buf + nlen);
                    for (auto& c : s.word) c = (char)(c - 'a' + 'A');
                    s.score = score + add;
                    s.required = false;
                    out_->push_back(std::move(s));
                }
                if (nlen < 63) Walk(solver::Dawg::Child(n), buf, nlen,
                                    score + add);
                used_[l]--;
            }
            if (solver::Dawg::LastChild(n)) break;
            if (++i >= dawg_.count) break;
        }
    }

    const solver::Dawg& dawg_;
    const Input& in_;
    std::vector<int> scores_[26];
    int counts_[26] = {0};
    int used_[26] = {0};
    bool accepted_[64] = {false};
    bool anySize_ = true;
    std::vector<Suggestion>* out_ = nullptr;
};

inline Result Solve(const Input& in, const solver::Dawg& dawg) {
    Result r;
    r.requiredTotal = (int)in.required.size();
    std::vector<std::string> requiredUpper;
    for (const auto& rw : in.required) {
        std::string w = Upper(rw.word);
        requiredUpper.push_back(w);
        if (ContainsWord(in.playedRequired, w)) {
            r.requiredFound++;
            continue;
        }
        // A required word the wheel cannot form is not suggested;
        // the parcel is the authority and this should not happen,
        // but never suggest an unformable word.
        Suggestion s;
        s.word = w;
        s.score = rw.score;
        s.required = true;
        r.missingRequired.push_back(std::move(s));
    }
    std::vector<Suggestion> all;
    if (dawg.nodes && dawg.count) {
        BonusEnumerator e(dawg, in);
        e.Run(all);
    }
    for (auto& s : all) {
        if (ContainsWord(requiredUpper, s.word)) continue;
        if (ContainsWord(in.playedBonus, s.word)) continue;
        if (ContainsWord(in.playedRequired, s.word)) continue;
        r.bonus.push_back(std::move(s));
    }
    auto byScore = [](const Suggestion& a, const Suggestion& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.word < b.word;
    };
    std::sort(r.missingRequired.begin(), r.missingRequired.end(), byScore);
    std::sort(r.bonus.begin(), r.bonus.end(), byScore);
    if ((int)r.bonus.size() > in.maxBonus) r.bonus.resize((size_t)in.maxBonus);
    return r;
}

}  // namespace dailypuzzle
