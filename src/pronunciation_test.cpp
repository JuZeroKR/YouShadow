#include "pronunciation.h"
#include "subtitle.h"

#include <cstdio>

namespace {
int failures=0;
void check(bool ok, const char* name) {
    if (!ok) { std::fprintf(stderr,"FAIL %s\n",name); ++failures; }
}
pronunciation::Guide guide(const std::string& text) {
    auto p=drill::make(text,0,2800,{}, {},10);
    return pronunciation::make(p,p.whole,{},10);
}
}

int main(int argc,char** argv) {
    check(pronunciation::dictionaryReady(),"CMUdict is packaged");
    check(subtitle::splitGlued("Can you getthe mail?",pronunciation::isWord)=="Can you get the mail?","glued words");
    check(guide("Going to London.").reading.find("거너")==std::string::npos &&
          guide("Going to do it.").reading.find("거너")==0,"destination vs future");
    const auto line=guide("Did you get the birthday cards?");
    check(line.reading=="디쥬 겟 더 벌스데이 카즈" && line.links=="did + you","connected speech");
    check(!line.timed && !line.measured && !line.estimated,"no measured claims without audio");
    const auto silent=guide("I know you could write and listen.");
    check(silent.words.size()==7 && silent.words[1].silent=="k" && silent.words[3].silent=="l" &&
          silent.words[4].silent.find("w")!=std::string::npos && silent.words[6].silent=="t","silent consonants");
    check(guide("Cat.").silent.empty() && guide("Hi!").links.empty(),"no invented rule");
    check(guide("Watch the light.").silent=="light (gh)" && guide("Laugh!").silent.empty(),"gh changes");
    check(guide("Pick it up.").links=="pick + it  ·  it + up","consonant linking");
    check(guide("Get it.").reading=="게릿" && guide("Did, you?").links.empty(),"flap and punctuation");
    check(guide("Police.").words.front().syllable==2 && guide("Police.").emphasis.find("2")!=std::string::npos,
          "lexical stress");
    check(guide("I’m ready.").reading==guide("I'm ready.").reading,"apostrophes");
    check(guide("FBI 42").reading.find("에프")!=std::string::npos && !guide("42").reading.empty(),"initials and numbers");
    auto oov=guide("Zuplinax!");
    check(oov.estimated && !oov.reading.empty() && oov.silent.empty(),"unknown name fallback");
    check(guide("...").reading.empty() && guide("").words.empty(),"non speech");
    std::vector<float> peaks(400,0.13f);
    for (int i=0;i<40;++i) peaks[i]=0.73f;
    auto timed=drill::make("Did you leave?",0,2000,{{"Did",0,200},{"you",230,410},{"leave",430,1000}},peaks,10);
    auto g=pronunciation::make(timed,timed.whole,peaks,10);
    check(g.measured && g.focus==0 && g.timed && g.reading.find("디쥬")==0,"timed stress and reduction");
    timed.observed[1].startMs=370;
    check(pronunciation::make(timed,timed.whole,peaks,10).links.empty(),"respect actor pause");
    timed.observed[1].startMs=230;
    for (int i=27;i<=56;++i) peaks[i]=0;
    check(pronunciation::make(timed,timed.whole,peaks,10).links.empty(),"quiet boundary");
    const auto clear=drill::make("Did you?",0,1100,{{"Did",0,450},{"you",450,1080}},{},10);
    check(pronunciation::make(clear,clear.whole,{},10).reading=="디드 유","slow speech");
    check(!pronunciation::make(clear,clear.whole,std::vector<float>(220),10).measured,"silence");
    const auto shortPart=drill::make("I know that you could help us.",0,3200,{},{},10,true);
    for (const auto& part:shortPart.parts) {
        auto p=pronunciation::make(shortPart,part,{},10);
        check((int)p.words.size()==part.last-part.first && !p.reading.empty(),"guide per drill fragment");
    }
    for (int i=1;i<argc;++i) {
        const auto p=guide(argv[i]);
        std::printf("%s | %s | %s | %s | %s\n",argv[i],p.reading.c_str(),p.links.c_str(),p.silent.c_str(),p.emphasis.c_str());
    }
    std::printf("pronunciation_test: %d failure(s)\n",failures);
    return failures ? 1:0;
}
