// 문장 나누기와 채점 회귀 테스트. 음성 모델, 네트워크, 사용자 DB 없이 실행한다.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "db.h"
#include "scoring.h"
#include "subtitle.h"
#include "transcript.h"

namespace {
int failures = 0;
void check(bool ok, const char* name) {
    if (!ok) { ++failures; std::fprintf(stderr, "FAIL %s\n", name); }
}

void testSegments() {
    using transcript::splitWords;
    const auto manual = splitWords({{"Dr.",100,4100}, {"Lee",100,4100}, {"left.",100,4100},
                                    {"Why?",100,4100}, {"Please",4100,5300}, {"wait.",4100,5300}});
    check(manual.size() == 3 && manual[0].text == "Dr. Lee left." && manual[0].startMs == 100 &&
          manual[0].endMs == manual[1].startMs && manual[1].startMs > 100 && manual[1].endMs == 4100 &&
          manual[2].startMs == 4100, "manual captions distribute timestamps and respect titles");
    const auto turns = splitWords({{"Let's",0,300}, {"go",300,600}, {"Okay.",600,810,true}, {"Wait!",810,1300}});
    check(turns.size() == 3 && turns[0].text == "Let's go" && turns[1].endMs == 810, "speaker and short reply");
    const auto answer = splitWords({{"How",0,250}, {"are",250,400}, {"you",400,600}, {"Fine!",600,1020,true}});
    check(answer.size() == 2 && answer[1].text == "Fine!", "speaker change after pronoun");
    const auto title = splitWords({{"Meet",0,350}, {"Ms.",350,550}, {"Park.”",550,1000}, {"Ready?",1000,1600}});
    check(title.size() == 2 && title[0].endMs == 1000, "title and curly quotation");
    const auto gap = splitWords({{"Take",0,200}, {"the",200,400}, {"train.",1250,1750},
                                 {"Try",2000,2200}, {"again",2200,2450}, {"Tomorrow.",4000,4500}});
    check(gap.size() == 3 && gap[0].text == "Take the train." && gap[1].text == "Try again", "hesitation vs pause");
    std::vector<Word> many;
    for (int i = 0; i < 42; ++i) {
        const char* word = i == 19 ? "home," : i == 20 ? "because" : i == 39 ? "the" : i == 41 ? "end." : "word";
        many.push_back({word, i*300, (i+1)*300});
    }
    const auto longRun = splitWords(many);
    check(longRun.size() == 2 && longRun[0].endMs == 6000 && longRun[1].startMs == 6000 &&
          longRun[1].endMs >= 12600 && longRun[1].text.rfind("because ", 0) == 0, "long sentence balanced at clause");
    const auto ja = splitWords({{"今日は。明日は？",0,3000}}, Lang::Ja);
    check(ja.size() == 2 && ja[0].endMs == ja[1].startMs && ja[1].text == "明日は？", "Japanese punctuation");
    const auto cues = subtitle::cuesToLines({{0,1100,"I was looking for"}, {1150,2200,"my keys."},
                                             {2300,3100,"- Sure. - Thanks."}, {3200,3800,"it works"},
                                             {4700,5200,"again."}});
    check(cues.size() == 5 && cues[0].text == "I was looking for my keys." && cues[0].endMs == 2200 &&
          cues[1].text == "Sure." && cues[2].text == "Thanks." && cues[4].idx == 4, "local continuity and dialogue");
    const auto ko = subtitle::alignLines(cues, {{0,1100,"열쇠를"}, {1150,2200,"찾고 있었어."}});
    check(ko[0] == "열쇠를 찾고 있었어.", "translation follows joined cues");
}

void testRecordProtection() {
    Db db;
    std::string err;
    if (!db.open(":memory:", &err)) { check(false, err.c_str()); return; }
    db.upsertVideo("empty", "Test", 1500);
    db.upsertSegments("empty", {{0,0,1500,"Hello."}});
    db.setSegWords("empty", 0, "[]");
    check(!db.hasRecords("empty"), "automatic timing cache alone permits resplit");
    check(db.setPracticeSpan("empty", 0, {100, 1150}) && db.hasRecords("empty") &&
          db.totalPractices() == 0, "manual trim preserves numbering without adding a practice");
    check(!db.setPracticeSpan("empty", 0, {-20, 100}) && !db.setPracticeSpan("empty", 0, {250, 200}) &&
          db.practiceSpans("empty").at(0).startMs == 100, "reject invalid edits");
    check(db.setPracticeSpan("empty", 0, {0, 1420}) && db.practiceSpans("empty").at(0).endMs == 1420 &&
          db.practiceSpans("empty~v3").empty(), "edits are per video");
    check(db.clearPracticeSpan("empty", 0) && !db.hasRecords("empty"), "reset returns to automatic timing");
    db.setPracticeSpan("empty", 0, {0, 1420});
    db.deleteVideo("empty");
    check(db.practiceSpans("empty").empty(), "remove overrides with video");
    db.upsertVideo("caption", "Test", 1500);
    db.upsertSegments("caption", {{0,0,1500,"Callme."}});
    db.setBookmark("caption", 0, true);
    check(db.setPracticeSpan("caption", 0, {80, 1300, "Call me."}) &&
          db.practiceSpans("caption").at(0).text == "Call me.", "caption correction");
    const auto edited = db.bookmarks();
    check(edited.size() == 1 && edited[0].text == "Call me." && edited[0].startMs == 80, "review uses corrected text and timing");
    db.clearPracticeSpan("caption", 0);
    const auto restored = db.bookmarks();
    check(restored.size() == 1 && restored[0].text == "Callme." && restored[0].startMs == 0, "restore original caption");
    db.setBookmark("saved", 0, true);
    db.setExplanation("explained", 0, "{}");
    db.setReading("read", 0, "{}");
    db.addPractice({"practiced", 0, "listen", Db::now(), "", 85});
    for (const char* id : {"saved", "explained", "read", "practiced"})
        check(db.hasRecords(id), "preserve sentence-indexed records");
    check(!db.hasRecords("practiced~v3"), "separate split has independent history");
}

void testScoring() {
    auto exact = [](const std::string& a, const std::string& b) {
        const auto r = scoreTranscript(a, b);
        return r.accuracy == 100 && r.total == r.matched && (int)r.marks.size() == r.total;
    };
    check(exact("I’m sure you won't.", "I am sure you will not"), "contractions to phrases");
    check(exact("I am sure you will not.", "I'm sure you won't."), "phrases to contractions");
    check(exact("We can't go.", "we cannot go"), "cannot");
    check(exact("I'm 21 today.", "i am twenty-one today") && exact("twenty one", "21"), "small numbers");
    check(exact("well-known", "well known") && exact("99%", "ninety nine percent"), "hyphen and percent");
    check(exact("everyday life", "every day life") && !exact("3.5", "35"), "word boundary and decimal point");
    check(exact("Now, please!", "Um [loud noise], now uh please"), "fillers and sound tags");
    check(!exact("We were home.", "We’re home.") && !exact("well", "we'll") && !exact("I can go", "I can't go"), "different meanings");
    const auto extra = scoreTranscript("Please come home", "Please please come home");
    check(extra.extra == 1 && extra.matched == 3 && extra.accuracy == 75, "repeated word costs points");
    const auto missing = scoreTranscript("Please come home", "please home");
    check(missing.missing == 1 && missing.marks[1].kind == WordMark::Missing && std::fabs(missing.accuracy - 66.67f) < 0.01f, "missing word");
    const auto wrong = scoreTranscript("Please come home", "please come back");
    check(wrong.wrong == 1 && wrong.marks[2].heard == "back", "substitution");
    check(scoreTranscript("cat dog", "dog cat").matched == 1, "prefer real matches on ties");
    check(scoreTranscript("カメラ！", "かめら", Lang::Ja).accuracy == 100, "Japanese reading");
    check(scoreTranscript("um", "").total == 0 && scoreTranscript("go", "").accuracy == 0, "empty input");
    check(!scoreTranscript("please", "[music] uh").hasAnswer() && scoreTranscript("please", "wrong").hasAnswer(), "no answer vs wrong");
    const auto anchored = alignTokens("the years ahead", {"outside", "ears", "ahead"}, Lang::En, true);
    check(anchored == std::vector<int>({-1,1,2}), "do not time a sentence from unrelated dialogue");
    std::vector<float> audio(16000);
    audio[200] = 1.f;
    check(!hasScorableAudio(audio, 16000), "ignore silence with click");
    for (int i = 0; i < 1600; ++i) audio[i] = (i%2 ? 0.02f : -0.02f);
    check(hasScorableAudio(audio, 16000), "quiet signal");
}
}  // namespace

int main() {
    testSegments();
    testRecordProtection();
    testScoring();
    std::printf("practice_test: %d failure(s)\n", failures);
    return failures;
}
