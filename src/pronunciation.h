#pragma once

#include "drill.h"

namespace pronunciation {
struct Detail {
    std::string word, alone, connected;
    std::string link, silent;
    int syllable = 0, syllables = 0;
    bool estimated = false;
};

struct Guide {
    std::vector<Detail> words;
    std::string reading, links, silent, emphasis;
    bool timed = false, measured = false, estimated = false;
    int focus = -1; // 이 구절에서 가장 두드러진 단어
};

bool dictionaryReady();
bool isWord(const std::string& lower);
// 모든 시각은 영상 기준 ms. 확인되지 않은 구간은 원음의 강세나 쉼으로 간주하지 않는다.
Guide make(const drill::Plan& plan, const drill::Part& part, const std::vector<float>& peaks, int binMs);
}  // namespace pronunciation
