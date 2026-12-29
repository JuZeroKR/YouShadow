#include "transcript.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#include "json.hpp"

using json = nlohmann::json;

namespace transcript {

namespace {

// [Music], [laughter], [ __ ] 같은 대괄호 표기 제거
std::string stripTags(std::string s) {
    for (;;) {
        size_t a = s.find('[');
        if (a == std::string::npos) break;
        size_t b = s.find(']', a);
        if (b == std::string::npos) { s.erase(a); break; }
        s.erase(a, b - a + 1);
    }
    return s;
}

std::vector<Word> collectWords(const json& doc) {
    std::vector<Word> words;
    if (!doc.contains("events")) return words;

    bool newSpeaker = false;
    for (const auto& ev : doc["events"]) {
        if (!ev.contains("segs")) continue;
        const int evStart = ev.value("tStartMs", 0);
        const int evDur = ev.value("dDurationMs", 0);
        const int evEnd = evStart + evDur;

        for (const auto& seg : ev["segs"]) {
            std::string utf8 = stripTags(seg.value("utf8", ""));
            const int offset = seg.value("tOffsetMs", 0);
            // >> 가 단독 seg 이거나 첫 단어에 붙은 경우 모두 다음 단어로 넘긴다.
            for (size_t pos = 0;;) {
                size_t marker = utf8.find(">>", pos);
                std::istringstream ss(utf8.substr(pos, marker - pos));
                for (std::string tok; ss >> tok;) {
                    const int start = std::max(words.empty() ? 0 : words.back().startMs, evStart + offset);
                    words.push_back({tok, start, evEnd, newSpeaker});
                    newSpeaker = false;
                }
                if (marker == std::string::npos) break;
                newSpeaker = true;
                pos = marker + 2;
            }
        }
    }
    return words;
}

size_t utf8Len(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n;
    return n;
}

// 일본어 문장 끝: 。！？ 또는 ASCII . ? !  (닫는 괄호/따옴표가 뒤에 와도 인식)
bool endsSentenceJa(const std::string& w) {
    auto chars = jp::splitChars(w);
    while (!chars.empty()) {
        unsigned cp = jp::decodeFirst(chars.back());
        if (cp == 0x300D || cp == 0x300F || cp == 0xFF09 || cp == ')' || cp == '"' || cp == '\'') { chars.pop_back(); continue; }
        return cp == 0x3002 || cp == 0xFF01 || cp == 0xFF1F || cp == '.' || cp == '?' || cp == '!';
    }
    return false;
}

// 일본어는 띄어쓰기 없이 잇되, 영숫자끼리 맞닿으면 공백을 둔다
void appendJa(std::string& out, const std::string& w) {
    if (!out.empty()) {
        unsigned char a = out.back(), b = w.empty() ? 0 : (unsigned char)w[0];
        if (a < 0x80 && b < 0x80 && std::isalnum(a) && std::isalnum(b)) out += ' ';
    }
    out += w;
}

// 조각 끝에 오면 어색한 기능어 (관사 · 전치사 · 접속사 · 대명사 · 조동사). 긴 문장을 길이 때문에 자를 때 이런 단어 뒤에서는 자르지 않는다
bool isFunctionWord(std::string w) {
    while (!w.empty() && !std::isalnum((unsigned char)w.back()) && w.back() != '\'') w.pop_back();
    for (auto& c : w) c = (char)std::tolower((unsigned char)c);
    static const char* const kWords[] = {
        "a", "an", "the", "to", "of", "and", "or", "but", "in", "on", "at", "for", "with", "by", "from", "as", "than", "that", "this",
        "these", "those", "my", "your", "his", "her", "its", "our", "their", "i", "you", "he", "she", "it", "we", "they", "is", "are",
        "was", "were", "be", "been", "am", "do", "does", "did", "have", "has", "had", "will", "would", "can", "could", "should", "not",
        "so", "if", "because", "when", "then", "there", "what", "which", "who", "whom", "how", "very", "really", "just", "also",
        "i'm", "i've", "i'll", "you're", "we're", "they're", "it's", "that's", "there's", "he's", "she's", "don't", "doesn't", "didn't",
        "can't", "won't", "gonna", "wanna", "into", "about", "like", "some", "every", "any", "no", "much", "more", "most"};
    for (const char* k : kWords) if (w == k) return true;
    return false;
}

// 문장 i 다음에 이 단어가 오면 새 절이 시작되는 것으로 본다 (그 앞에서 자르기 좋다)
bool startsClause(std::string w) {
    for (auto& c : w) c = (char)std::tolower((unsigned char)c);
    static const char* const kWords[] = {"and", "but", "so", "because", "which", "who", "when", "if", "or", "then", "while", "although", "though", "unless", "until", "where"};
    for (const char* k : kWords) if (w == k) return true;
    return false;
}

bool endsClause(const std::string& w) {
    if (w.empty()) return false;
    const char c = w.back();
    return c == ',' || c == ';' || c == ':' || c == '"' || (w.size() >= 2 && w[w.size() - 1] == '-' && w[w.size() - 2] == '-');
}

// 한 큐 안에서 같은 시작 시각을 공유하는 단어들만 글자 수로 시간을 나눈다.
// 실제 단어별 시각은 유지하고, 다음 큐가 겹치면 그 시작까지만 쓴다.
void distributeTimes(std::vector<Word>& words) {
    for (size_t a = 0, b; a < words.size(); a = b) {
        b = a + 1;
        while (b < words.size() && words[b].startMs == words[a].startMs) ++b;
        const int start = words[a].startMs;
        int end = words[b - 1].endMs;
        if (end <= start) end = b < words.size() ? words[b].startMs : start + 300;
        if (b < words.size()) end = std::min(end, words[b].startMs);
        end = std::max(start, end);
        if (b == a + 1) { words[a].endMs = end; continue; }
        size_t total = 0, used = 0;
        for (size_t i = a; i < b; ++i) total += utf8Len(words[i].text) + 1;
        for (size_t i = a; i < b; ++i) {
            words[i].startMs = start + (int)((end - start) * (long long)used / total);
            used += utf8Len(words[i].text) + 1;
            words[i].endMs = start + (int)((end - start) * (long long)used / total);
        }
    }
}

std::string lower(std::string w) {
    for (char& c : w) c = (char)std::tolower((unsigned char)c);
    return w;
}

bool titleOrInitial(const std::string& w) {
    const std::string t = lower(w);
    return t == "mr." || t == "mrs." || t == "ms." || t == "dr." || t == "prof." ||
           t == "e.g." || t == "i.e." || (w.size() == 2 && w[1] == '.' && std::isupper((unsigned char)w[0]));
}

// "How are you"처럼 대명사로 끝나는 말도 화자가 바뀌면 완결될 수 있다.
bool needsContinuation(const std::string& w) {
    const std::string t = lower(w);
    return t == "a" || t == "an" || t == "the" || t == "to" || t == "of" || t == "and" ||
           t == "but" || t == "or" || t == "my" || t == "your" || t == "our" || t == "their" ||
           t == "for" || t == "into" || t == "because" || t == "if" || t == "with";
}

bool endsEnglish(std::string w, const std::string& next) {
    while (!w.empty() && (w.back() == '"' || w.back() == '\'' || w.back() == ')')) w.pop_back();
    for (const char* q : {"”", "’"}) {
        if (w.size() >= 3 && w.compare(w.size() - 3, 3, q) == 0) w.resize(w.size() - 3);
    }
    if (w.empty()) return false;
    if (w.back() == '!' || w.back() == '?') return true;
    if (w.back() != '.' || titleOrInitial(w)) return false;
    // U.S. policy, 3 p.m. today, Well... maybe
    return w.find('.') == w.size() - 1 || next.empty() || !std::islower((unsigned char)next.front());
}

// 영어 문장 전체를 보고 나눌 위치를 고른다. 한 곳만 보고 잘라서 맨 끝에 두세 단어가
// 남지 않게 한다. 쉼표, 새 절, 발화 사이 쉼을 선호하고 기능어 바로 뒤는 피한다.
int breakCost(const Word& left, const Word& right) {
    if (titleOrInitial(left.text)) return 400;
    const bool comma = endsClause(left.text);
    if (!comma && isFunctionWord(left.text)) return 240;
    const int gap = std::max(0, right.startMs - left.endMs);
    // 자동 자막은 끝 시각이 다음 단어 시작과 같아 쉼이 지워진다. 긴 간격은 약한 단서로만 쓴다.
    const int interval = right.startMs - left.startMs;
    const std::string next = lower(right.text);
    int cost = 100;
    if (comma) cost -= 85;
    if (startsClause(next)) cost -= 55;
    else if (next == "i" || next == "we" || next == "you" || next == "he" || next == "she" ||
             next == "they" || next == "it" || next == "i'm" || next == "that's") cost -= 34;
    cost -= std::clamp(gap / 7, 0, 70);
    if (!gap) cost -= std::clamp((interval - 450) / 12, 0, 35);
    return std::max(0, cost);
}

void splitEnglishRun(const std::vector<Word>& words, size_t first, size_t end, std::vector<Segment>& out) {
    const size_t n = end - first;
    std::vector<int> costs(n + 1, 0), boundary(n + 1, 0);
    for (size_t i = 1; i < n; ++i) boundary[i] = breakCost(words[first + i - 1], words[first + i]);
    std::vector<size_t> next(n);
    for (size_t a = n; a-- > 0;) {
        int best = -1;
        for (size_t b = a + 1; b <= n && b - a <= 40; ++b) {
            const int count = (int)(b - a);
            const int ms = words[first + b - 1].endMs - words[first + a].startMs;
            int cost = costs[b] + 60 + std::max(0, 6 - count) * 30 +
                       std::max(0, count - 18) * 7 + std::max(0, ms - 8000) / 100;
            cost += boundary[b];
            if (best < 0 || cost <= best) { best = cost; next[a] = b; }
        }
        costs[a] = best;
    }
    for (size_t a = 0; a < n; a = next[a]) {
        const size_t b = next[a];
        Segment s;
        s.startMs = words[first + a].startMs;
        s.endMs = words[first + b - 1].endMs;
        for (size_t i = a; i < b; ++i) {
            if (i != a) s.text += ' ';
            s.text += words[first + i].text;
        }
        out.push_back(std::move(s));
    }
}

}  // namespace

bool continuesEnglish(const std::string& left, const std::string& right) {
    if (left.empty() || right.empty()) return false;
    const std::string last = left.substr(left.find_last_of(" \t") + 1);
    if (endsEnglish(last, right) || last.empty() || last.back() == '-' || last.back() == ':') return false;
    return std::islower((unsigned char)right.front()) || titleOrInitial(last) || needsContinuation(last);
}

std::vector<Segment> splitWords(std::vector<Word> words, Lang lang) {
    std::vector<Segment> segs;
    if (words.empty()) return segs;
    const bool ja = lang == Lang::Ja;

    distributeTimes(words);
    if (!ja) {
        size_t first = 0;
        for (size_t i = 0; i < words.size(); ++i) {
            if (i + 1 < words.size()) {
                const auto& w = words[i];
                const auto& next = words[i + 1];
                const int gap = next.startMs - w.endMs;
                const bool pause = gap >= 1300 || (gap >= 800 && !isFunctionWord(w.text) && !titleOrInitial(w.text));
                // 자동 자막의 >> 는 말이 겹칠 때도 붙는다. 관사/전치사 등으로 끝나는
                // 미완성 대사 또는 한 단어짜리 추임새만 따로 연습하게 만들지 않는다.
                const bool turn = next.speakerStart && !needsContinuation(w.text) &&
                                  (i > first || w.endMs - w.startMs >= 300);
                if (!turn && !pause && !endsEnglish(w.text, next.text)) continue;
            }
            splitEnglishRun(words, first, i + 1, segs);
            first = i + 1;
        }
    } else {
        // 자막 한 줄 안에 문장이 여러 개면 (。！？ 뒤에서) 미리 나눠 둔다. 시간은 글자 수에 비례해 배분.
        std::vector<Word> split;
        for (const auto& w : words) {
            auto chars = jp::splitChars(w.text);
            std::vector<std::string> pieces;
            std::string cur;
            for (size_t k = 0; k < chars.size(); ++k) {
                cur += chars[k];
                unsigned cp = jp::decodeFirst(chars[k]);
                if (cp == 0x3002 || cp == 0xFF01 || cp == 0xFF1F) {
                    // 뒤따르는 닫는 괄호/따옴표는 같은 조각에 둔다
                    while (k + 1 < chars.size()) {
                        unsigned n = jp::decodeFirst(chars[k + 1]);
                        if (n == 0x300D || n == 0x300F || n == 0xFF09) cur += chars[++k];
                        else break;
                    }
                    pieces.push_back(cur);
                    cur.clear();
                }
            }
            if (!cur.empty()) pieces.push_back(cur);
            if (pieces.size() <= 1) { split.push_back(w); continue; }
            const size_t total = std::max<size_t>(1, utf8Len(w.text));
            const int dur = std::max(200, w.endMs - w.startMs);
            int t = w.startMs;
            for (size_t k = 0; k < pieces.size(); ++k) {
                int span = (int)((long long)dur * utf8Len(pieces[k]) / total);
                int end = k + 1 == pieces.size() ? w.endMs : t + span;
                split.push_back({pieces[k], t, std::max(end, t + 50), k == 0 && w.speakerStart});
                t = end;
            }
        }
        words.swap(split);
        size_t begin = 0;
        int length = 0;
        for (size_t i = 0; i < words.size(); ++i) {
            length += (int)utf8Len(words[i].text);
            const bool last = i + 1 == words.size();
            const int gap = last ? 0 : words[i + 1].startMs - words[i].endMs;
            if (!last && !words[i + 1].speakerStart && !endsSentenceJa(words[i].text) &&
                gap < 800 && !(length >= 15 && gap >= 250) && length < 40) continue;
            Segment s;
            s.startMs = words[begin].startMs;
            s.endMs = words[i].endMs;
            for (size_t k = begin; k <= i; ++k) appendJa(s.text, words[k].text);
            if (!segs.empty() && !words[begin].speakerStart && length <= 3 &&
                s.startMs - segs.back().endMs < 500 && !endsSentenceJa(segs.back().text)) {
                segs.back().endMs = s.endMs;
                appendJa(segs.back().text, s.text);
            } else {
                segs.push_back(std::move(s));
            }
            begin = i + 1;
            length = 0;
        }
    }

    // 끝 부분에 약간의 여유를 주되 다음 세그먼트와 겹치지 않게 한다.
    for (size_t i = 0; i < segs.size(); ++i) {
        int pad = std::max(segs[i].endMs + 200, segs[i].startMs + 300);
        if (i + 1 < segs.size()) pad = std::min(pad, segs[i + 1].startMs);
        segs[i].endMs = std::max(pad, segs[i].startMs + 1);
        segs[i].idx = (int)i;
    }
    return segs;
}

std::vector<Segment> parseJson3(const std::string& path, Lang lang) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("자막 파일을 열 수 없음: " + path);
    json doc = json::parse(in, nullptr, true, true);
    return splitWords(collectWords(doc), lang);
}

void save(const std::vector<Segment>& segs, const std::string& path) {
    json arr = json::array();
    for (const auto& s : segs) {
        arr.push_back({{"idx", s.idx}, {"start", s.startMs}, {"end", s.endMs}, {"text", s.text}});
    }
    std::ofstream out(path);
    out << arr.dump(2);
}

std::vector<Segment> load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return {};
    json arr = json::parse(in);
    std::vector<Segment> segs;
    for (const auto& j : arr) {
        segs.push_back({j["idx"], j["start"], j["end"], j["text"]});
    }
    return segs;
}

std::string formatTime(int ms) {
    int total = ms / 1000;
    char buf[32];
    snprintf(buf, sizeof buf, "%02d:%02d.%d", total / 60, total % 60, (ms % 1000) / 100);
    return buf;
}

}  // namespace transcript
