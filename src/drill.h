#pragma once

#include "transcript.h"

// 영어 발음 연습 전용. 기존 문장 목록·채점 기준은 그대로 둔다.
namespace drill {
struct Part {
    int first = 0, last = 0;    // 단어 인덱스 [first, last)
    int startMs = 0, endMs = 0; // 영상 절대 시각
    std::string text;
    std::string hint;
};

struct Plan {
    std::vector<Word> words;
    // 원음에서 실제로 대응한 구간만 보존한다. 보간한 단어의 text 는 비워 둔다.
    std::vector<Word> observed;
    std::vector<Part> parts;
    Part whole;
    int matched = 0;
    float slow = 0.70f;

    // 각 구절 → 문장 전체 중간 속도 → 문장 전체 원속도
    int steps() const;
    const Part& part(int step) const;
    float rate(int step) const;
    int replyMs(int step, bool relaxed) const;
};

// 인식한 원음 단어가 없으면 자막 글자 수와 파형의 작은 쉼으로 경계를 추정한다.
Plan make(const std::string& text, int startMs, int endMs, const std::vector<Word>& spoken,
          const std::vector<float>& peaks, int binMs, bool shorter = false);
}  // namespace drill
