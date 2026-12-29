#pragma once
#include <string>
#include <vector>

#include "lang.h"

struct Segment {
    int idx = 0;
    int startMs = 0;
    int endMs = 0;
    std::string text;
};

// 타임스탬프가 붙은 단어. 자막(json3)이나 whisper 결과에서 만든다.
struct Word {
    std::string text;
    int startMs = 0;
    int endMs = 0;
    bool speakerStart = false;  // 유튜브의 >> 표시는 글자 대신 경계로 남긴다
};

namespace transcript {

// 문장 나누기 규칙의 판. 바뀌면 (학습 기록이 없는 영상에 한해) 저장된 segments.json 을 다시 만든다
constexpr int kSplitVersion = 3;

// 로컬 자막의 두 큐가 한 영어 문장의 앞뒤 조각인지 판별한다.
bool continuesEnglish(const std::string& left, const std::string& right);

// 단어 목록을 문장 부호 / 침묵 / 길이 기준으로 문장 세그먼트로 나눈다.
// 일본어는 글자 수 기준으로 끊고 띄어쓰기 없이 잇는다.
std::vector<Segment> splitWords(std::vector<Word> words, Lang lang = Lang::En);

// 유튜브 json3 자막 파일을 문장 단위 세그먼트로 나눈다.
std::vector<Segment> parseJson3(const std::string& path, Lang lang = Lang::En);

// 한 번 나눈 세그먼트는 고정해 두기 위해 파일로 저장/로드한다.
void save(const std::vector<Segment>& segs, const std::string& path);
std::vector<Segment> load(const std::string& path);

std::string formatTime(int ms);

}  // namespace transcript
