#include "drill.h"
#include "scoring.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace drill {
namespace {
std::string key(const std::string& token) {
    std::string s;
    for (unsigned char ch : token)
        if (std::isalnum(ch) || ch == '\'') s += (char)std::tolower(ch);
    return s;
}

bool punctuation(const std::string& s) {
    return !s.empty() && s.find_last_of(".?!,:;") == s.size() - 1;
}

// 연음·약화는 화자와 문맥에 따라 다르다. 실제 배우의 발음을 판정하는 용도가 아니다.
const char* tip(const std::string& a, const std::string& b) {
    static const std::unordered_map<std::string, const char*> tips = {
        {"did you", "did you  ·  d와 y가 만나 ‘디쥬’처럼 들리는지 들어 보세요."},
        {"would you", "would you  ·  끝의 d와 다음 y를 붙여 ‘우쥬’처럼 이어 보세요."},
        {"could you", "could you  ·  ‘쿠쥬’처럼 두 단어가 이어지는지 들어 보세요."},
        {"don't you", "don't you  ·  t와 y가 만나 ‘돈츄’처럼 들릴 수 있어요."},
        {"want to", "want to  ·  빠르게 말할 때 ‘워너’처럼 짧아질 수 있어요."},
        {"going to", "going to  ·  뒤에 동작이 오면 ‘거너’처럼 짧게 들릴 수 있어요."},
        {"have to", "have to  ·  ‘해야 한다’는 뜻일 때 v가 f처럼 들릴 수 있어요."},
        {"has to", "has to  ·  두 단어 사이에 쉬지 말고 s에서 t로 이어 보세요."},
        {"let me", "let me  ·  t가 약해져 ‘레미’처럼 들릴 수 있어요."},
        {"give me", "give me  ·  빠르게 이어지면 ‘기미’처럼 들릴 수 있어요."},
        {"kind of", "kind of  ·  of를 짧고 가볍게 붙여 보세요."},
        {"a lot", "a lot  ·  a는 가볍게, lot은 더 또렷하게 말해 보세요."},
        {"out of", "out of  ·  out의 끝소리를 다음 모음에 이어 보세요."},
        {"pick it", "pick it  ·  k 다음에 모음을 더 넣지 말고 바로 it으로 이어 보세요."},
        {"take it", "take it  ·  k를 다음 it의 첫소리처럼 붙여 보세요."},
        {"get it", "get it  ·  미국식 영어에서는 두 모음 사이 t가 짧은 ㄹ처럼 들릴 수 있어요."},
        {"what are", "what are  ·  are가 약해질 때 두 단어가 어떻게 붙는지 들어 보세요."},
        {"can you", "can you  ·  can을 짧고 가볍게 말하고 바로 you로 이어 보세요."},
        {"to the", "to the  ·  두 단어를 짧게 지나가며 뒤 단어에 힘을 실어 보세요."}
    };
    const auto it = tips.find(a + " " + b);
    return it == tips.end() ? nullptr : it->second;
}

bool needsNext(const std::string& s) {
    static const std::unordered_set<std::string> weak = {
        "a","an","the","my","your","our","this","these","his","her","their","its","to","of","in","at","with","on",
        "from","for","by","and","or","if","but","that","as","when","because","will","would","could","should","can",
        "i","we","they","he","she","i'm","you're","we're","it's","very","don't","didn't","doesn't","not","mr","dr"
    };
    return weak.count(s) > 0;
}

// 경계 앞뒤의 파형에서 에너지가 작은 곳을 찾되, 긴 무음으로 쏠리지 않게 거리를 함께 본다.
int quietEdge(int ms, int radius, const std::vector<float>& peaks, int binMs) {
    if (binMs <= 0 || radius < binMs || peaks.size() < 6) return ms;
    const int n = (int)(peaks.size() / 2);
    float best = 1e9f;
    int cut = ms;
    for (int i = std::max(1, (ms - radius + binMs - 1) / binMs); i < n - 1 && i * binMs <= ms + radius; ++i) {
        float energy = 0;
        for (int k = i - 1; k <= i + 1; ++k)
            energy += std::max(std::abs(peaks[2*k]), std::abs(peaks[2*k+1]));
        const float cost = energy + 0.15f * std::abs(i * binMs - ms) / radius;
        if (cost < best) { best = cost; cut = i * binMs; }
    }
    return cut;
}
}  // namespace

int Plan::steps() const {
    if (parts.empty()) return 0;
    return (int)parts.size() + (slow < 0.99f ? 2 : parts.size() > 1 ? 1 : 0);
}

const Part& Plan::part(int step) const {
    return step >= 0 && step < (int)parts.size() ? parts[step] : whole;
}

float Plan::rate(int step) const {
    if (step < (int)parts.size()) return slow;
    return step == steps() - 1 ? 1.f : (1.f + slow) * 0.5f;
}

int Plan::replyMs(int step, bool relaxed) const {
    const auto& p = part(step);
    const int duration = (int)((p.endMs - p.startMs) / rate(step));
    const int normal = std::max(1900, duration + duration / 4 + 600);
    return relaxed ? normal + normal / 2 : normal;
}

Plan make(const std::string& text, int start, int end, const std::vector<Word>& spoken,
          const std::vector<float>& peaks, int binMs, bool shorter) {
    Plan plan;
    if (end <= start) return plan;
    std::istringstream input(text);
    std::vector<std::string> keys;
    std::vector<int> weight{0};
    for (std::string token; input >> token;) {
        plan.words.push_back({token,0,0});
        keys.push_back(key(token));
        weight.push_back(weight.back() + std::clamp((int)keys.back().size(), 2, 9) + 2);
    }
    const int n = (int)plan.words.size();
    if (!n) return plan;
    plan.observed.resize(n);

    // 채점에서 뺀 추임새나 효과음 때문에 다음 단어의 번호가 밀리지 않도록 원문으로 다시 매핑한다.
    std::vector<int> match(n,-1), pause(n+1), edge(n+1,-1);
    edge[0] = start;
    edge[n] = end;
    if (!spoken.empty() && n <= 256) {
        std::vector<std::string> heard;
        for (const auto& w : spoken) heard.push_back(w.text);
        const auto tokens = scoringTokens(text);
        const auto m = alignTokens(text, heard, Lang::En, true);
        size_t t = 0;
        int last = start;
        for (int i = 0; i < n && t < tokens.size(); ++i) {
            if (plan.words[i].text != tokens[t]) continue;
            const int j = m[t++];
            if (j < 0) continue;
            const auto& w = spoken[j];
            if (w.endMs <= w.startMs || w.endMs <= last || w.startMs >= end) continue;
            match[i] = j;
            plan.observed[i] = {w.text, std::max(start,w.startMs), std::min(end,w.endMs)};
            last = w.endMs;
            ++plan.matched;
        }
    }
    // 인식 시각이 있는 경계를 먼저 정하고, 비는 곳만 양옆 경계 사이에 보간한다.
    int anchor = 0;
    for (int i = 1; i <= n; ++i) {
        if (i < n) {
            const int a = match[i-1], b = match[i];
            if (a < 0 && b < 0) continue;
            int at = a >= 0 ? spoken[a].endMs : spoken[b].startMs;
            if (a >= 0 && b >= 0) {
                pause[i] = std::max(0, spoken[b].startMs - at);
                at += (spoken[b].startMs - at) / 2;
            }
            if (at < edge[anchor] + 45 * (i - anchor) || at > end - 45 * (n - i)) continue;
            edge[i] = at;
        }
        for (int k = anchor + 1; k < i; ++k)
            edge[k] = edge[anchor] + (int)((long long)(edge[i]-edge[anchor]) * (weight[k]-weight[anchor]) / (weight[i]-weight[anchor]));
        anchor = i;
    }
    for (int i = 1; i < n; ++i) {
        const int radius = std::min({match[i] >= 0 || match[i-1] >= 0 ? 60 : 150,
                                     (edge[i]-edge[i-1])/3, (edge[i+1]-edge[i])/3});
        edge[i] = quietEdge(edge[i], radius, peaks, binMs);
    }
    for (int i = 0; i < n; ++i) {
        plan.words[i].startMs = edge[i];
        plan.words[i].endMs = edge[i+1];
    }
    auto part = [&](int a, int b) {
        Part p{a,b,edge[a],edge[b],{},{}};
        for (int i = a; i < b; ++i) {
            if (i > a) p.text += " ";
            p.text += plan.words[i].text;
            if (i > a && p.hint.empty() && !punctuation(plan.words[i-1].text))
                if (const char* h = tip(keys[i-1], keys[i])) p.hint = h;
        }
        return p;
    };
    plan.whole = part(0,n);
    if (end-start < 800 || n > 256) { plan.parts.push_back(plan.whole); return plan; }

    // 뒤에 한 단어만 남지 않도록 전체 구절 길이와 절·쉼·연음 위치를 함께 최적화한다.
    const int target = shorter ? 2 : 3, maxWords = shorter ? 3 : 5;
    std::vector<int> best(n+1), next(n);
    for (int a = n-1; a >= 0; --a) {
        best[a] = 100000000;
        for (int b = a+1; b <= n && b-a <= maxWords; ++b) {
            const int count = b-a, duration = edge[b]-edge[a];
            int cost = best[b] + 24 + 13 * (count-target) * (count-target);
            if (count == 1) cost += 70;
            if (duration < 380) cost += 130;
            if (duration > 2050) cost += (duration - 2050) / 16;
            if (b < n) {
                if (punctuation(plan.words[b-1].text)) cost -= 34;
                else {
                    if (needsNext(keys[b-1])) cost += 70;
                    if (tip(keys[b-1], keys[b])) cost += 95;
                    if (keys[b]=="and" || keys[b]=="but" || keys[b]=="because" || keys[b]=="if") cost -= 22;
                }
                cost -= std::min(42, pause[b]/5);
            }
            if (cost <= best[a]) { best[a] = cost; next[a] = b; }
        }
    }
    for (int i = 0; i < n; i = next[i]) {
        auto p = part(i,next[i]);
        // 이어 말하는 소리가 경계에 걸릴 때를 위한 아주 짧은 여유. 저장한 구간은 넘지 않는다.
        p.startMs = std::max(start, p.startMs-55);
        p.endMs = std::min(end, p.endMs+45);
        plan.parts.push_back(std::move(p));
    }
    return plan;
}
}  // namespace drill
