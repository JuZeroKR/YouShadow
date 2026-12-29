#include "scoring.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <unordered_map>

namespace {

struct Tok {
    std::string display;
    std::string norm;
};

// 비교에만 확장형을 쓴다. 화면 표시와 파형의 단어 번호는 원문 기준을 유지한다.
std::string normalize(const std::string& w) {
    std::string key;
    for (size_t i = 0; i < w.size(); ++i) {
        const unsigned char c = w[i];
        if (std::isalnum(c)) key += (char)std::tolower(c);
        else if ((c == '.' || c == ':') && i && i + 1 < w.size() &&
                 std::isdigit((unsigned char)w[i-1]) && std::isdigit((unsigned char)w[i+1])) key += (char)c;
        else if (w.compare(i, 3, "’") == 0) { key += '\''; i += 2; }
        else if (c == '\'' || c == '-') key += (char)c;
    }
    const auto a = key.find_first_not_of("'-");
    if (a == std::string::npos) return {};
    key = key.substr(a, key.find_last_not_of("'-") - a + 1);
    static const std::unordered_map<std::string, std::string> expanded = {
        {"i'm","i am"}, {"you're","you are"}, {"we're","we are"}, {"they're","they are"},
        {"it's","it is"}, {"he's","he is"}, {"she's","she is"}, {"that's","that is"},
        {"there's","there is"}, {"what's","what is"}, {"let's","let us"},
        {"i've","i have"}, {"you've","you have"}, {"we've","we have"}, {"they've","they have"},
        {"i'll","i will"}, {"you'll","you will"}, {"he'll","he will"}, {"she'll","she will"},
        {"it'll","it will"}, {"we'll","we will"}, {"they'll","they will"},
        {"can't","can not"}, {"cannot","can not"}, {"won't","will not"},
        {"don't","do not"}, {"doesn't","does not"}, {"didn't","did not"},
        {"isn't","is not"}, {"aren't","are not"}, {"wasn't","was not"}, {"weren't","were not"},
        {"haven't","have not"}, {"hasn't","has not"}, {"hadn't","had not"},
        {"couldn't","could not"}, {"wouldn't","would not"}, {"shouldn't","should not"},
        {"mustn't","must not"}, {"could've","could have"}, {"would've","would have"}, {"should've","should have"}
    };
    if (auto it = expanded.find(key); it != expanded.end()) return it->second;
    // Whisper 가 아포스트로피를 빠뜨리기도 한다. were / we're, well / we'll 등은 구별한다.
    static const std::unordered_map<std::string, std::string> plain = [] {
        std::unordered_map<std::string, std::string> m;
        for (const auto& kv : expanded) {
            std::string k = kv.first;
            k.erase(std::remove(k.begin(), k.end(), '\''), k.end());
            if (k != "were" && k != "well" && k != "hell" && k != "shell" && k != "ill" &&
                k != "its" && k != "lets" && k != "wont" && k != "cant" && k != "whats") m[k] = kv.second;
        }
        return m;
    }();
    if (auto it = plain.find(key); it != plain.end()) return it->second;
    if (key == "everyday") return "every day";
    if (key == "alright") return "all right";
    if (key.size() <= 2 && (key.size() == 1 || key[0] != '0') && key.find_first_not_of("0123456789") == std::string::npos) {
        static const char* const small[] = {"zero","one","two","three","four","five","six","seven","eight","nine",
                                            "ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"};
        static const char* const tens[] = {"","","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety"};
        int n = std::stoi(key);
        std::string number = n < 20 ? small[n] : tens[n / 10];
        if (n >= 20 && n % 10) number += std::string(" ") + small[n % 10];
        if (w.find('%') != std::string::npos) number += " percent";
        return number;
    }
    key.erase(std::remove(key.begin(), key.end(), '\''), key.end());
    std::replace(key.begin(), key.end(), '-', ' ');
    return key;
}

// 채점에서 무시할 것: 추임새, whisper 의 효과음 표기 "(clicking)" / "[music]"
bool isFiller(const std::string& n) {
    static const char* fillers[] = {"uh", "um", "umm", "uhh", "hmm", "hm", "mm", "ah", "er", "erm", "mhm"};
    for (const char* f : fillers) if (n == f) return true;
    return false;
}

std::vector<Tok> tokenize(const std::string& s) {
    std::vector<Tok> toks;
    std::istringstream ss(s);
    std::string w;
    char close = 0;
    while (ss >> w) {
        if (!close && (w[0] == '(' || w[0] == '[')) close = w[0] == '(' ? ')' : ']';
        if (close) {
            if (w.find(close) != std::string::npos) close = 0;
            continue;
        }
        std::string n = normalize(w);
        if (!n.empty() && !isFiller(n)) toks.push_back({w, n});
    }
    return toks;
}

// 일본어: 글자 단위. 구두점/공백은 빼고, 가타카나는 히라가나로, 전각 영숫자는 반각 소문자로 맞춰 비교한다.
std::vector<Tok> tokenizeJa(const std::string& s) {
    std::vector<Tok> toks;
    for (const auto& ch : jp::splitChars(s)) {
        unsigned cp = jp::decodeFirst(ch);
        if (cp < 0x80) {
            if (!std::isalnum((int)cp)) continue;
            toks.push_back({ch, std::string(1, (char)std::tolower((int)cp))});
            continue;
        }
        if (jp::isJapanesePunct(cp) || cp == 0x3000) continue;
        std::string norm = ch;
        if (cp >= 0xFF10 && cp <= 0xFF5A) norm = std::string(1, (char)std::tolower((int)(cp - 0xFF10 + '0')));
        else norm = jp::katakanaToHiragana(ch);
        toks.push_back({ch, norm});
    }
    return toks;
}

}  // namespace

ScoreResult scoreTranscript(const std::string& reference, const std::string& hypothesis, Lang lang) {
    const auto R = lang == Lang::Ja ? tokenizeJa(reference) : tokenize(reference);
    const auto H = lang == Lang::Ja ? tokenizeJa(hypothesis) : tokenize(hypothesis);
    const size_t n = R.size(), m = H.size();

    // 편집 횟수가 같으면 실제로 맞은 단어가 더 많은 정렬을 고른다.
    // 1:2 / 2:1 등은 정규형이 정확히 같은 경우에만 허용한다 (I'm ↔ I am).
    struct Cell {
        int edits = 0, hits = 0;
        int ref = 0, hyp = 0;
    };
    std::vector<std::vector<Cell>> dp(n + 1, std::vector<Cell>(m + 1));
    for (size_t i = 1; i <= n; ++i) dp[i][0] = {(int)i, 0, 1, 0};
    for (size_t j = 1; j <= m; ++j) dp[0][j] = {(int)j, 0, 0, 1};
    for (size_t i = 1; i <= n; ++i) {
        for (size_t j = 1; j <= m; ++j) {
            Cell best{(int)(i+j)+1};
            auto consider = [&](int nr, int nh, bool equal) {
                const auto& prev = dp[i-nr][j-nh];
                const int edits = prev.edits + !equal, hits = prev.hits + (equal ? nr : 0);
                if (edits < best.edits || (edits == best.edits && hits > best.hits)) best = {edits, hits, nr, nh};
            };
            consider(1, 1, R[i-1].norm == H[j-1].norm);
            consider(1, 0, false);
            consider(0, 1, false);
            auto phrase = [&](const std::string& one, const std::vector<Tok>& many, size_t end, bool reverse) {
                if (one.find(' ') == std::string::npos || end < 2) return;
                std::string joined = many[end-1].norm;
                for (int k = 2; k <= 4 && (size_t)k <= end && joined.size() < one.size(); ++k) {
                    joined = many[end-k].norm + " " + joined;
                    if (joined == one) consider(reverse ? k : 1, reverse ? 1 : k, true);
                }
            };
            phrase(R[i-1].norm, H, j, false);
            phrase(H[j-1].norm, R, i, true);
            dp[i][j] = best;
        }
    }

    ScoreResult r;
    r.total = (int)n;
    r.heard = hypothesis;
    size_t i = n, j = m;
    while (i || j) {
        const auto& c = dp[i][j];
        if (!c.ref) {
            r.marks.push_back({H[j-1].display, "", WordMark::Extra});
            ++r.extra;
        } else if (!c.hyp) {
            r.marks.push_back({R[i-1].display, "", WordMark::Missing});
            ++r.missing;
        } else if (c.hits > dp[i-c.ref][j-c.hyp].hits) {
            for (int k = 0; k < c.ref; ++k) r.marks.push_back({R[i-1-k].display, "", WordMark::Match});
            r.matched += c.ref;
        } else {
            r.marks.push_back({R[i-1].display, H[j-1].display, WordMark::Wrong});
            ++r.wrong;
        }
        i -= c.ref;
        j -= c.hyp;
    }
    std::reverse(r.marks.begin(), r.marks.end());
    r.accuracy = n ? 100.0f * r.matched / (float)(r.total + r.extra) : 0.0f;
    return r;
}

bool hasScorableAudio(const std::vector<float>& pcm, int sampleRate) {
    // 10 ms 프레임 중 적어도 6개가 -60 dBFS 이상. 클릭 한 번만으로는 통과하지 않는다.
    const size_t frame = (size_t)std::max(1, sampleRate / 100);
    int active = 0;
    for (size_t a = 0; a + frame <= pcm.size(); a += frame) {
        double sum = 0;
        for (size_t i = a; i < a + frame; ++i) sum += pcm[i] * pcm[i];
        if (sum >= frame * 1e-6 && ++active >= 6) return true;
    }
    return false;
}

std::vector<std::string> scoringTokens(const std::string& text, Lang lang) {
    std::vector<std::string> out;
    for (const auto& t : (lang == Lang::Ja ? tokenizeJa(text) : tokenize(text))) out.push_back(t.display);
    return out;
}

std::vector<int> alignTokens(const std::string& reference, const std::vector<std::string>& hypTokens, Lang lang, bool reliableOnly) {
    const auto R = lang == Lang::Ja ? tokenizeJa(reference) : tokenize(reference);
    std::vector<std::string> H;
    for (const auto& h : hypTokens) {
        auto t = lang == Lang::Ja ? tokenizeJa(h) : tokenize(h);
        // 인식 단어 하나가 토큰 하나가 아닐 수 있다 (추임새 → 0개, 일본어 → 여러 글자). 첫 토큰의 정규형으로 대표하고 빈 것은 빈 문자열
        H.push_back(t.empty() ? std::string() : t[0].norm);
    }
    const size_t n = R.size(), m = H.size();
    // 치환 비용은 두 단어가 비슷할수록 싸다 (ears ↔ years 0.3, ears ↔ yeah 0.7). 비용이 같은 길이 여럿일 때
    // 엉뚱한 단어에 붙는 것을 막는다 — whisper 가 잘못 들은 단어는 대개 원래 단어와 철자가 비슷하다
    auto subCost = [&](size_t i, size_t j) -> float {
        const std::string& a = R[i].norm;
        const std::string& b = H[j];
        if (b.empty()) return 1.f;
        if (a == b) return 0.f;
        std::vector<int> prev(b.size() + 1), cur(b.size() + 1);
        for (size_t y = 0; y <= b.size(); ++y) prev[y] = (int)y;
        for (size_t x = 1; x <= a.size(); ++x) {
            cur[0] = (int)x;
            for (size_t y = 1; y <= b.size(); ++y)
                cur[y] = std::min({prev[y - 1] + (a[x - 1] == b[y - 1] ? 0 : 1), prev[y] + 1, cur[y - 1] + 1});
            std::swap(prev, cur);
        }
        const float d = (float)prev[b.size()] / (float)std::max(a.size(), b.size());
        return 0.3f + 0.7f * d;
    };
    std::vector<std::vector<float>> dp(n + 1, std::vector<float>(m + 1, 0.f));
    for (size_t i = 0; i <= n; ++i) dp[i][0] = (float)i;
    for (size_t j = 0; j <= m; ++j) dp[0][j] = (float)j;
    for (size_t i = 1; i <= n; ++i)
        for (size_t j = 1; j <= m; ++j)
            dp[i][j] = std::min({dp[i - 1][j - 1] + subCost(i - 1, j - 1), dp[i - 1][j] + 1.f, dp[i][j - 1] + 1.f});
    std::vector<int> map(n, -1);
    size_t i = n, j = m;
    const float eps = 1e-4f;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0) {
            const float cost = subCost(i - 1, j - 1);
            if (std::fabs(dp[i][j] - (dp[i - 1][j - 1] + cost)) < eps) {
                // 넓혀 읽은 원음에서 무관한 이웃 대사에 붙은 치환은 시각 보정에 쓰지 않는다.
                if (!reliableOnly || cost <= 0.55f) map[i - 1] = (int)(j - 1);
                --i; --j;
                continue;
            }
        }
        if (i > 0 && std::fabs(dp[i][j] - (dp[i - 1][j] + 1.f)) < eps) --i;
        else --j;
    }
    return map;
}
