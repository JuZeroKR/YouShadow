#include "pronunciation.h"
#include "paths.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace pronunciation {
namespace {
using Phones = std::vector<std::string>;
using Strings = std::unordered_map<std::string, std::string>;
using Set = std::unordered_set<std::string>;

void append(std::string& line, const std::string& value, const char* sep = "  ·  ") {
    if (value.empty()) return;
    if (!line.empty()) line += sep;
    line += value;
}

const Strings& dictionary() {
    // CMUdict 원본의 첫 발음. 같은 철자의 이형은 아래에서 문맥에 따라 보정한다.
    static const Strings entries = [] {
        auto root = std::filesystem::u8path(paths::exeDir());
#ifdef __APPLE__
        if (root.filename() == "MacOS") root = root.parent_path() / "Resources";
#endif
        std::ifstream in(root / "cmudict.dict");
        Strings data;
        data.reserve(130000);
        for (std::string line; std::getline(in, line);) {
            const auto space = line.find(' ');
            if (space == std::string::npos || !space || line[space-1] == ')') continue;
            const auto comment = line.find_first_of("#\r",space+1);
            data.emplace(line.substr(0,space),line.substr(space+1,comment-space-1));
        }
        return data;
    }();
    return entries;
}

std::string normalize(const std::string& word) {
    std::string s;
    for (size_t i = 0; i < word.size(); ++i) {
        unsigned char c = word[i];
        if (c < 128 && (std::isalnum(c) || c == '\'' || c == '-')) s += (char)std::tolower(c);
        else if (word.compare(i,3,"’")==0) { s += '\''; i += 2; }
    }
    const auto start = s.find_first_not_of("'-");
    if (start == std::string::npos) return {};
    return s.substr(start,s.find_last_not_of("'-")-start+1);
}

bool ends(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size()-suffix.size(),suffix.size(),suffix)==0;
}

Phones split(const std::string& input) {
    Phones phones;
    std::istringstream in(input);
    for (std::string p; in>>p;) phones.push_back(p);
    return phones;
}

bool vowel(const std::string& ph) {
    return !ph.empty() && ph.back()>='0' && ph.back()<='2';
}

std::string number(int n) {
    static const char* small[] = {"zero","one","two","three","four","five","six","seven","eight","nine",
        "ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"};
    static const char* tens[] = {"","","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety"};
    if (n<20) return small[n];
    const int div = n<100 ? 10 : n<1000 ? 100 : 1000;
    std::string out = n<100 ? tens[n/10] : number(n/div) + (n<1000 ? " hundred" : " thousand");
    return n%div ? out + " " + number(n%div) : out;
}

// 철자만 남아 있는 새 이름·신조어를 위한 제한적인 대체 규칙.
Phones guess(const std::string& key) {
    static const char* letters[]={"AE0","B","K","D","EH0","F","G","HH","IH0","JH","K","L","M","N","AA0","P","K","R","S","T","AH0","V","W","K S","IY0","Z"};
    static const std::pair<std::string,std::string> groups[] = {
        {"tion","SH AH0 N"},{"tch","CH"},{"igh","AY0"},{"ch","CH"},{"sh","SH"},{"th","TH"},
        {"ck","K"},{"ph","F"},{"ee","IY0"},{"ea","IY0"},{"ng","NG"},{"oo","UW0"},
        {"ai","EY0"},{"ay","EY0"},{"ou","AW0"},{"ow","OW0"},{"er","ER0"},{"qu","K W"}
    };
    std::string s;
    for (size_t i=0; i<key.size();) {
        size_t old=i;
        for (const auto& g:groups) {
            if (key.compare(i,g.first.size(),g.first)) continue;
            append(s,g.second," ");
            i+=g.first.size();
            break;
        }
        if (old!=i) continue;
        const char c=key[i++];
        if (c<'a' || c>'z' || (i>1 && key[i-2]==c)) continue;
        if (i==key.size() && c=='e' && i>3 && key.find_first_of("aiouy")!=std::string::npos) continue;
        append(s,letters[c-'a']," ");
    }
    return split(s);
}

Phones lookup(const std::string& key, const std::string& raw, bool& estimated) {
    static const char* alphabet[]={"EY1","B IY1","S IY1","D IY1","IY1","EH1 F","JH IY1","EY1 CH","AY1","JH EY1","K EY1","EH1 L","EH1 M","EH1 N","OW1","P IY1","K Y UW1","AA1 R","EH1 S","T IY1","Y UW1","V IY1","D AH1 B AH0 L Y UW0","EH1 K S","W AY1","Z IY1"};
    static const Set initials={"us","uk","usa","ai","fbi","cia","tv","nyc","la","dj","dna","atm","pc","ceo","id","ok","cd","dc","it"};
    const auto& dict = dictionary();
    bool spell = key.size()>1 && key.size()<=6 && raw.find_first_of("abcdefghijklmnopqrstuvwxyz")==std::string::npos &&
                 (initials.count(key) || key.find_first_of("aeiouy")==std::string::npos);
    if (key=="it" && raw.find("I.T.")==std::string::npos) spell=false;
    auto entry=dict.find(key);
    if (!spell && entry!=dict.end()) return split(entry->second);
    if (key.empty()) return {};
    Phones result;
    auto add=[&](const Phones& p){ result.insert(result.end(),p.begin(),p.end()); };
    if (key.size()<=6 && key[0]!='0' && key.find_first_not_of("0123456789")==std::string::npos) {
        for (const auto& k:split(number(std::stoi(key)))) {
            auto it=dict.find(k);
            add(it==dict.end()?guess(k):split(it->second));
        }
        return result;
    }
    if (key.find('-')!=std::string::npos) {
        std::istringstream parts(key);
        for (std::string s; std::getline(parts,s,'-');)
            if (!s.empty()) add(lookup(s,s,estimated));
        return result;
    }
    if (spell || key.find_first_of("0123456789")!=std::string::npos) {
        for (char c:key) {
            if (c>='a' && c<='z') add(split(alphabet[c-'a']));
            if (c>='0' && c<='9') {
                auto it=dict.find(number(c-'0'));
                add(it!=dict.end()?split(it->second):guess(number(c-'0')));
            }
        }
        return result;
    }
    estimated=true;
    return guess(key);
}

// 한글 자모 조합. 받침으로 붙일 수 있는 끝소리만 붙여 모음 삽입을 줄인다.
std::string utf8(int cp) {
    std::string out;
    out += char(0xe0 | (cp>>12));
    out += char(0x80 | ((cp>>6)&63));
    out += char(0x80 | (cp&63));
    return out;
}
int onset(const std::string& c) {
    static const std::unordered_map<std::string,int> initial={
        {"G",0},{"N",2},{"D",3},{"DH",3},{"L",5},{"R",5},{"M",6},{"B",7},{"V",7},
        {"S",9},{"SH",9},{"TH",9},{"JH",12},{"Z",12},{"ZH",12},{"CH",14},{"K",15},
        {"T",16},{"P",17},{"F",17},{"HH",18}
    };
    auto i=initial.find(c);
    return i==initial.end() ? 11 : i->second;
}

std::string render(const Phones& p) {
    static const std::unordered_map<std::string,int> middle={
        {"AA",0},{"AE",1},{"AH",4},{"AO",8},{"AW",0},{"AY",0},{"EH",5},{"ER",4},{"EY",5},
        {"IH",20},{"IY",20},{"OW",8},{"OY",8},{"UH",13},{"UW",13}
    };
    std::vector<int> result;
    auto syllable=[&](int a,int b){result.push_back(0xac00+(a*21+b)*28);};
    auto close=[&](const std::string& c, bool final) {
        int tail= c=="K" ? 1 : c=="N" ? 4 : c=="T" ? 19 : c=="L" ? 8 :
                  c=="M" ? 16 : c=="P" ? 17 : c=="NG" ? 21 : 0;
        if (!result.empty() && (result.back()-0xac00)%28==0) {
            if (tail) { result.back()+=tail; return; }
            if (c=="R") return;
        }
        if (c=="R" && final && !result.empty()) return;
        syllable(onset(c),c=="SH" ? 16 : c=="CH" || c=="JH" || c=="ZH" || c=="Y" ? 20 : c=="W" ? 13 : 18);
    };
    size_t begin=0;
    for (size_t i=0;i<p.size();++i) {
        if (!vowel(p[i])) continue;
        const std::string v=p[i].substr(0,p[i].size()-1);
        auto found=middle.find(v);
        if (found==middle.end()) continue;
        int mid=found->second;
        size_t last=i;
        std::string glide;
        if (last>begin && (p[last-1]=="W" || p[last-1]=="Y")) glide=p[--last];
        std::string c;
        if (last>begin && p[last-1]!="NG") c=p[--last];
        for (size_t k=begin;k<last;++k) close(p[k],false);
        if (glide=="W") mid=mid==20 ? 16 : mid==1 || mid==5 ? 15 : mid==0 || v=="AH" ? 9 : mid==4 ? 14 : mid;
        if (glide=="Y" || c=="SH" || c=="ZH") mid=mid==0 ? 2 : mid==1 || mid==5 ? 7 : mid==4 ? 6 : mid==8 ? 12 : mid==13 ? 17 : mid;
        // 미국 영어에서 강세 모음과 약한 모음 사이의 t/d가 짧게 스치는 경우.
        if ((c=="T" || c=="D") && i>=2 && vowel(p[i-2]) && p[i-2].back()=='1' && p[i].back()=='0') c="R";
        if (c=="L" && begin>0 && i==begin+1 && !result.empty() && (result.back()-0xac00)%28==0) result.back()+=8;
        syllable(onset(c),mid);
        if (v=="AY" || v=="EY" || v=="OY") syllable(11,20);
        if (v=="AW" || v=="OW") syllable(11,13);
        begin=i+1;
    }
    for (size_t k=begin;k<p.size();++k) close(p[k],true);
    std::string out;
    for (int cp:result) out+=utf8(cp);
    return out;
}

std::string silentLetters(std::string k, const Phones& phones) {
    if (k.size()<2 || phones.empty()) return {};
    auto begins=[&](const char* s){return !k.compare(0,std::char_traits<char>::length(s),s);};
    auto has=[&](const char* p){return std::find(phones.begin(),phones.end(),p)!=phones.end();};
    std::string silent;
    if (begins("kn") && phones[0]=="N") append(silent,"k");
    if (begins("wr") && phones[0]=="R") append(silent,"w");
    if (begins("gn") && phones[0]=="N") append(silent,"g");
    if ((begins("ps") || begins("pn")) && phones[0]!="P") append(silent,"p");
    if (begins("wh") && phones[0]=="HH") append(silent,"w");
    if (k.front()=='h' && vowel(phones[0])) append(silent,"h");
    if (ends(k,"'s")) k.resize(k.size()-2);
    if (k.size()>3 && k.back()=='s') k.pop_back();
    if ((ends(k,"mb") || begins("debt") || begins("doubt") || begins("subtle")) && !has("B")) append(silent,"b");
    if ((k.find("igh")!=std::string::npos || k.find("ough")!=std::string::npos || k.find("augh")!=std::string::npos ||
         begins("eight") || begins("weigh") || begins("neigh") || begins("though")) && !has("G") && !has("F")) append(silent,"gh");
    if ((begins("would") || begins("could") || begins("should") || begins("walk") || begins("talk") ||
         begins("calm") || begins("salmon") || begins("half") || begins("folk")) && !has("L")) append(silent,"l");
    if ((begins("listen") || begins("often") || begins("castle") || begins("fasten") || begins("whistle") ||
         begins("christmas") || begins("soften") || begins("ballet")) && !has("T")) append(silent,"t");
    if ((k=="two" || begins("answer") || begins("sword")) && !has("W")) append(silent,"w");
    if ((ends(k,"ign") || ends(k,"eign")) && !has("G")) append(silent,"g");
    if (begins("receipt") && !has("P")) append(silent,"p");
    if (k=="wednesday" || k=="handsome" || k=="sandwich") {
        if (!has("D") || k=="wednesday") append(silent,k=="wednesday"?"첫 d":"d");
    }
    if (ends(k,"mn") && !has("N")) append(silent,"n");
    // 마지막 e가 독립적인 소리를 내지 않는 경우. -le, -ee, -ie 등의 철자 조합은 따로 세지 않는다.
    if (k.size()>=3 && ends(k,"e") && std::string("bcdfgkmnpstvxz").find(k[k.size()-2])!=std::string::npos &&
        !vowel(phones.back()) && k[k.size()-3]!='e') append(silent,"끝 e");
    return silent;
}

struct Evidence {
    int ms=0;
    float strength=0;
    int gap=-1;
    bool pause=false;
};

float level(const std::vector<float>& peaks, int bin) {
    return std::max(std::abs(peaks[2*bin]),std::abs(peaks[2*bin+1]));
}

Evidence measure(const Word& word, const Word* next, const std::vector<float>& peaks, int binMs) {
    Evidence e;
    if (word.text.empty()) return e;
    e.ms=std::max(0,word.endMs-word.startMs);
    if (next && !next->text.empty()) {
        e.gap=std::max(0,next->startMs-word.endMs);
        e.pause=e.gap>=150;
    }
    if (binMs<=0 || peaks.empty()) return e;
    const int n=(int)(peaks.size()/2);
    const int begin=std::clamp(word.startMs/binMs,0,n), end=std::clamp(word.endMs/binMs,0,n);
    // 짧은 충격음에 끌리지 않게 상위 30% 지점의 파형 크기를 쓴다.
    if (end-begin<4 || end-begin>500) return e;
    std::vector<float> levels;
    for (int i=begin;i<end;++i) levels.push_back(level(peaks,i));
    auto q=levels.begin()+levels.size()*7/10;
    std::nth_element(levels.begin(),q,levels.end());
    e.strength=*q;
    if (e.gap>=0 && !e.pause && e.strength>0.01f) {
        int quiet=0;
        for (int i=std::max(0,end-90/binMs);i<std::min(n,end+(e.gap+90)/binMs);++i) {
            quiet=level(peaks,i)<e.strength*0.10f ? quiet+binMs : 0;
            if (quiet>=130) {e.pause=true; break;}
        }
    }
    return e;
}

bool weakWord(const std::string& k) {
    static const Set weak={"a","an","and","or","but","as","at","by","for","in","of","on","the","to","from","with",
        "am","is","are","was","were","been","be","have","has","had","do","does","did","would","could","should","will",
        "can","you","your","i","he","his","her","it","we","they","my","me","him","them","that","this","there","some"};
    return weak.count(k)!=0;
}

// 자주 쓰는 단어의 한글 근사. 문장 안에서 음소가 넘어간 경우에는 변형된 발음을 우선한다.
std::string baseReading(const std::string& key, const Phones& phones) {
    static const Strings readings={
        {"the","더"},{"that","댓"},{"this","디스"},{"these","디즈"},{"those","도우즈"},{"they","데이"},
        {"their","데어"},{"there","데어"},{"where","웨어"},{"here","히어"},{"you're","유어"},{"your","유어"},
        {"her","허"},{"who","후"},{"are","아"},{"our","아워"},{"hour","아워"},{"a","어"},{"an","앤"},
        {"you","유"},{"and","앤드"},{"of","어브"},{"i'm","아임"},{"i'll","아일"},{"i'd","아이드"},
        {"it's","잇츠"},{"that's","댓츠"},{"was","워즈"},{"what","왓"},{"water","워러"},{"were","워"},
        {"one","원"},{"want","원트"},{"wants","원츠"},{"won't","워운트"},{"when","웬"},{"why","와이"},
        {"world","월드"},{"work","워크"},{"word","워드"},{"would","우드"},{"could","쿠드"},{"should","슈드"},
        {"friend","프렌드"},{"right","라잇"},{"night","나잇"},{"write","라잇"},{"light","라잇"},
        {"little","리럴"},{"people","피플"},{"english","잉글리시"},{"birthday","벌스데이"},{"cards","카즈"},
        {"good","굿"},{"look","룩"},{"coffee","커피"},{"really","리얼리"},{"hello","헬로우"},{"put","풋"},
        {"ready","레디"},{"thanksgiving","땡스기빙"},{"tomorrow","투마로우"},{"about","어바웃"},
        {"thanks","땡크스"},{"thank","땡크"},{"think","씽크"},{"through","쓰루"},{"know","노우"},
        {"don't","도운트"},{"can't","캔트"},{"get","겟"},{"gonna","거너"},{"wanna","워너"},
        {"going","고잉"},{"go","고우"},{"okay","오케이"},{"ok","오케이"},{"listen","리슨"},
        {"often","오픈"},{"again","어겐"},{"can","캔"},{"yeah","예"},{"no","노우"},{"yes","예스"},
        {"very","베리"},{"we","위"},{"with","위드"},{"new","뉴"},{"better","베러"},{"sorry","쏘리"}
    };
    auto it=readings.find(key);
    return it==readings.end()?render(phones):it->second;
}

struct Item {
    std::string key;
    Phones original, live;
    Evidence sound;
    bool boundary=false, joined=false;
    std::string reduced;
};

bool startsVowel(const Item& w) {return !w.live.empty() && vowel(w.live.front());}

void connect(Item& a, Item& b, Detail& detail, const Item* following) {
    if (a.boundary || a.live.empty() || b.live.empty() || a.sound.pause) return;
    const std::string pair=a.key+" "+b.key;
    const bool timed=a.sound.gap>=0;
    // 또박또박 분리해 말할 때 축약 표기를 강요하지 않는다.
    const bool quick=!timed || (a.sound.gap<75 && a.sound.ms+b.sound.ms<660);
    const auto& last=a.live.back();
    auto join=[&](const std::string& why){
        detail.link=pair+"  "+why;
        b.joined=true;
    };
    // 목적지 앞의 going to를 gonna로 바꾸지 않도록 흔한 동사 원형 앞에서만 축약을 제안한다.
    static const Set verbs={"do","go","be","have","get","make","take","need","see","say","ask","tell","look","leave",
        "give","show","come","call","work","try","let","start","stop","keep","help","find","talk","meet","bring",
        "stay","buy","eat","run","hear","send","happen","want","know","play","watch","wait","pay","lose","win","change"};
    if (quick && (pair=="want to" || pair=="let me" || pair=="give me" ||
                  ((pair=="going to" || pair=="got to") && following && verbs.count(following->key)))) {
        a.reduced=pair=="want to" ? "워" : pair=="going to" ? "거" : pair=="got to" ? "가" : pair=="let me" ? "레" : "기";
        b.reduced=b.key=="me"?"미":pair=="got to"?"러":"너";
        join("가볍게 줄이기");
        return;
    }
    if (quick && (pair=="what are" || pair=="what do" || pair=="do you" || pair=="don't know" || pair=="for a")) {
        if (pair=="what are" || pair=="what do") {a.reduced="워";b.reduced="러";}
        if (pair=="for a") {a.reduced="퍼";b.reduced="러";}
        if (pair=="do you") {if (a.reduced.empty()) a.reduced="두";b.reduced="유";}
        if (pair=="don't know") {a.reduced="돈";b.reduced="노우";}
        join("가볍게 이어 읽기");
        return;
    }
    if (quick && (last=="D" || last=="T" || last=="S" || last=="Z") && b.live.front()=="Y" && b.key=="you") {
        b.reduced=last=="D"?"쥬":last=="T"?"츄":last=="S"?"슈":"쥬";
        join(last=="D" ? "d + y" : last=="T" ? "t + y" : last=="S" ? "s + y" : "z + y");
        a.live.pop_back();
        if (a.key=="don't") a.reduced="돈";
        if (a.key=="what") a.reduced="와";
        if (a.key=="would") a.reduced="우";
        if (a.key=="could") a.reduced="쿠";
        if (a.key=="should") a.reduced="슈";
        return;
    }
    if (pair=="have to" || pair=="has to") {
        if (quick) {a.reduced=pair=="have to"?"해프":"해스"; join(pair=="have to"?"v가 f에 가깝게":"s를 짧게");}
        return;
    }
    if (a.key=="the" && startsVowel(b)) {a.reduced="디"; join("모음 앞에서 디");return;}
    if (a.live.size()<=1 || !a.reduced.empty()) return;
    if (!vowel(last) && startsVowel(b) && last!="NG") {
        const bool flap=(last=="T" || last=="D") && vowel(a.live[a.live.size()-2]) &&
                        (b.live[0].back()=='0' || weakWord(b.key) || b.key=="up" || b.key=="out") && quick;
        std::string move=flap ? "R":last;
        join(flap?"짧게 ㄹ처럼":"끝소리 이어 읽기");
        a.live.pop_back();
        b.live.insert(b.live.begin(),move);
        b.reduced.clear();
    } else if (quick && last==b.live.front() && !vowel(last) && last!="R" && last!="L") {
        join("같은 자음 한 번");
        a.live.pop_back();
        if (a.key=="what") a.reduced="왓";
    }
}
}  // namespace

bool dictionaryReady() {return !dictionary().empty();}
bool isWord(const std::string& lower) {return dictionary().count(lower)>0;}

Guide make(const drill::Plan& plan, const drill::Part& part, const std::vector<float>& peaks, int binMs) {
    Guide guide;
    if (part.first<0 || part.last>(int)plan.words.size() || part.first>=part.last) return guide;
    const int n=part.last-part.first;
    std::vector<Item> items(n);
    guide.words.resize(n);
    float loudest=0, quietest=1;
    int measuredCount=0;
    for (int i=0;i<n;++i) {
        auto& w=items[i];
        auto& d=guide.words[i];
        const size_t j=part.first+i;
        w.key=normalize(plan.words[j].text);
        d.word=plan.words[j].text;
        w.boundary=d.word.find_first_of(".?!,:;")!=std::string::npos || ends(d.word,"—");
        w.original=lookup(w.key,d.word,d.estimated);
        w.live=w.original;
        if (w.original.empty()) continue;
        d.alone=baseReading(w.key,w.original);
        if (!d.estimated) d.silent=silentLetters(w.key,w.original);
        for (const auto& ph:w.original) {
            if (vowel(ph)) ++d.syllables;
            if (ph.back()=='1' && !d.syllable && !d.estimated) d.syllable=d.syllables;
        }
        if (j<plan.observed.size()) {
            w.sound=measure(plan.observed[j],i+1<n && j+1<plan.observed.size()?&plan.observed[j+1]:nullptr,peaks,binMs);
            guide.timed=guide.timed || w.sound.ms>0;
            if (w.sound.strength>0.008f) {
                loudest=std::max(loudest,w.sound.strength);
                quietest=std::min(quietest,w.sound.strength);
                ++measuredCount;
            }
        }
        guide.estimated=guide.estimated || d.estimated;
    }
    guide.measured=measuredCount>=std::max(2,(n+1)/2) && loudest>quietest*1.25f;
    float best=-1;
    for (int i=0;i<n;++i) {
        const auto& w=items[i];
        if (w.original.empty()) continue;
        // 원음 근거가 약하면 강세 연습 후보만 제안한다. 단어 길이에 비례해 편향되지 않게 보정한다.
        float score=weakWord(w.key)?0.f:0.8f;
        if (guide.measured) {
            if (w.sound.strength<=0.008f) continue;
            score=0.78f*w.sound.strength/loudest+
                  0.22f*std::min(1.f,w.sound.ms/(300.f*std::max(1,guide.words[i].syllables)));
        }
        if (score>=best) {guide.focus=i;best=score;}
    }
    for (int i=0;i<n;++i) {
        auto& w=items[i];
        if (i==guide.focus || i+1==n || w.boundary || w.sound.pause) continue;
        if (w.sound.ms>0 && (w.sound.ms>240 || (guide.measured && w.sound.strength>loudest*0.8f))) continue;
        if (w.key=="to") w.reduced="터";
        if (w.key=="and") w.reduced="언";
        if (w.key=="for" && !startsVowel(items[i+1])) w.reduced="퍼";
        if (w.key=="can") w.reduced="컨";
        if (w.key=="of") w.reduced="어브";
    }
    for (int i=0;i+1<n;++i)
        connect(items[i],items[i+1],guide.words[i],i+2<n ? &items[i+2] : nullptr);
    for (int i=0;i<n;++i) {
        const auto& w=items[i];
        auto& d=guide.words[i];
        d.connected=!w.reduced.empty()?w.reduced:w.live==w.original?d.alone:render(w.live);
        if (d.connected.empty()) d.connected=d.alone;
        if (w.joined) guide.reading+=d.connected;
        else append(guide.reading,d.connected," ");
        if (i+1<n && (w.boundary || w.sound.pause) && !d.connected.empty()) guide.reading+=" /";
        if (!d.link.empty()) append(guide.links,w.key+" + "+items[i+1].key);
        if (!d.silent.empty()) append(guide.silent,w.key+" ("+d.silent+")");
        if (i==guide.focus) {
            guide.emphasis=w.key;
            if (d.syllables>1 && d.syllable) guide.emphasis+="  "+std::to_string(d.syllable)+"음절째";
        }
    }
    return guide;
}
}  // namespace pronunciation
