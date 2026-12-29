# YouShadow

**한국어** | [English](README.en.md)

유튜브 영상으로 영어 쉐도잉을 연습하는 데스크톱 앱 (C++, Windows / macOS).

링크 하나만 넣으면 영상과 영어 자막을 받아 문장 단위로 나눠 주고, 문장별로 반복 재생 · 쉐도잉 · 따라말하기 녹음을 한 뒤 whisper 음성 인식으로 발음을 채점합니다. 연습 기록은 SQLite에 쌓이고, 간격 반복 방식으로 복습할 문장을 골라 줍니다.

![시연](docs/demo.gif)

## 화면

| 학습 화면 | 홈 (라이브러리) |
|---|---|
| ![학습 화면](docs/study.png) | ![홈](docs/home.png) |

![채점](docs/scoring.png)

![단어 뜻](docs/word.png)

![일본어 모드](docs/japanese.png)

## 빠른 영어 대사 따라 하기

1. 영어 영상에서 한 문장을 선택하고 **F**를 누르세요. 기본 설정에서는 짧은 구절을 **0.70배속**으로 듣고, 노란 막대가 줄어드는 동안 직접 말합니다. 구절 연습이 끝나면 문장 전체를 **0.85배속**과 **원속도**로 한 번씩 듣고 따라 합니다.
2. 놓친 소리가 있으면 단어를 눌러 배우의 원음을 다시 들어 보세요. 시스템에 영어 음성이 있으면 [또박또박 듣기]로 합성 음성과 비교할 수 있습니다. **R**은 현재 단계를 처음부터 다시 재생합니다.
3. 어렵다면 [더 짧게]와 [말할 시간 늘리기]를 켜세요. 시작 속도는 0.55배까지 낮출 수 있습니다. [이 단계 반복]은 듣기와 말할 시간을 함께 반복합니다. **Space**로 멈추거나 해당 단계를 다시 시작하고 **← →**로 단계를 옮깁니다.
4. **H**로 원문을 가린 채 한 번 더 따라 해 보세요. **F** 또는 **Esc**로 나갑니다. 발음 연습은 마이크를 켜지 않으며 기록에 연습 횟수나 점수를 추가하지 않습니다. **E**를 누르면 문장 전체를 듣고 녹음하는 따라말하기 모드로 전환됩니다.

단어 위치는 원음 인식 결과를 우선 사용합니다. 인식 모델이 없거나 일부 단어가 맞지 않으면 자막과 파형으로 위치를 추정하므로 인접한 소리가 섞일 수 있습니다. 문장 시작이나 끝이 어긋나면 **G**로 조정하세요. 한국어 자막은 문장 전체의 뜻입니다. 연음과 약화 힌트는 흔히 들을 수 있는 발음의 예시이며 화자에 따라 달라집니다.

## 기능

- **영상 불러오기**: 유튜브 URL → yt-dlp 로 720p 영상과 영어 자막(json3) 다운로드. 자막이 없거나 유튜브가 자막 요청을 막으면 whisper.cpp 로 대본을 만든다
- **내 영상 파일**: mkv · mp4 · avi · mov · webm 등 PC 에 있는 영상도 [파일 열기] 나 창에 끌어다 놓기로 연다. 같은 폴더의 같은 이름 자막(.smi / .srt / .vtt, `이름.en.srt` 같은 변형 포함) 을 자동으로 읽고, 없으면 영상 안의 영어 자막 트랙을 뽑고, 그것도 없으면 whisper 로 대본을 만든다. SMI 는 CP949 · UTF-8 · UTF-16 을 모두 읽고 여러 언어가 섞여 있으면 영어 클래스를 고른다. 같은 이름의 자막이 여러 개면(.smi 와 .srt 등) 영어가 가장 많은 것을 쓴다. 영상은 복사하지 않고 원본 경로만 기억한다
  - **대사 단위 문장**은 화자 표시가 있는 대사(`- Yes. - Thank you.`)를 나누고, 영어 문장이 여러 큐에 걸치면 0.4초 이내에 이어지는 조각을 제한적으로 합칩니다. 한국어 자막도 새 구간에 맞춰 표시합니다. 붙은 문장 부호 뒤를 띄우고 제작자 주소나 기호만 있는 줄은 뺍니다.
  - **한국어 자막**: SMI 안의 한국어 클래스나 영상 옆의 `이름_k.srt` / `이름.ko.srt` 를 찾아 시간이 겹치는 영어 대사에 붙인다. 영상 자막 아래와 문장 목록에 함께 보이고, [한국어 자막] 체크(단축키 K) 로 끄면 뜻 없이 듣고 따라 하는 연습을 할 수 있다
- **일본어 학습 모드**: 홈 화면에서 학습 언어를 영어 / 일본어 중 고른다. 일본어 영상은 일본어 자막을 받고, 문장을 형태소 단위로 나눠 각 단어 아래에 **한국어 발음**을, 자막 아래에 문장 전체의 발음을 보여 준다 (한자를 못 읽어도 따라 말할 수 있게). 단어를 클릭하면 기본형 · 읽기(히라가나) · 한국어 발음 · 품사 · 영어 뜻이 뜬다
  - **오프라인 사전**: [일본어 사전 받기] 로 약 17MB 팩을 한 번 받으면 단어 분할 · 읽기 · 발음 · 뜻이 모두 AI 없이 나온다. 분할은 MeCab 의 IPADIC 사전과 같은 비터비 탐색을 자체 구현한 것이고(`src/jadict.cpp`), 뜻은 JMdict(일영 사전) 의 영어 풀이다. 조사 は→와, 장음(とうきょう→토쿄) 같은 발음 규칙은 사전의 발음 필드를 따른다
  - AI 는 자동으로 호출되지 않는다. 팝업의 [AI 로 한국어 설명] 을 누를 때만 한 번 호출하고 결과를 저장한다. 사전이 없을 때의 대체로 [이 문장만 AI 로] 버튼도 있다
  - 채점은 whisper 다국어 small 모델(466MB) 로 하되, 원문과 인식 결과를 모두 읽기(히라가나)로 바꿔 비교하므로 한자/가나 표기 차이는 틀린 것으로 잡히지 않는다
  - 발음 소리: 일본어 음성이 있으면 그것으로(Windows 는 설정 > 음성 추가 > 일본어, Mac 은 Kyoko 내장), 없으면 한국어 음성이 한국어 발음 표기를 대신 읽어 준다
  - [읽기·발음 표시] 체크(단축키 P) 를 끄면 단어 아래 발음, 읽기/발음 줄, 자막 아래 발음, 문장 목록의 발음이 모두 숨겨져 직접 읽는 연습을 할 수 있다. 단어를 클릭하면 팝업에서만 확인
- **문장 분할**은 유튜브 자막과 Whisper 대본의 문장 부호와 쉼을 기준으로 합니다. 영어에서는 화자 전환(`>>`)과 `Dr.` 같은 약어를 구분합니다. 긴 발화는 앞뒤 조각의 길이와 재생 시간, 쉼표와 접속사 위치를 함께 고려해 최대 40단어 단위로 나눕니다. 한 자막에 여러 문장이 같은 시각으로 묶였으면 글자 수에 비례해 구간을 추정합니다. 일본어는 。！？와 글자 수를 기준으로 나눕니다.
  - **기존 영상**은 원본 자막이 있고 학습 기록이 없으면 다시 열 때 새 규칙을 적용합니다. 연습 기록, 북마크, 저장한 표현, AI 해설이나 읽기가 있는 이전 분할본은 그대로 유지합니다. [문장] 탭에서 [새 분할로 열기]를 누르면 같은 영상이 홈에 [새 분할]로 따로 등록됩니다. 기존 기록·녹음은 원래 항목에 남고 새 분할본의 진도는 처음부터 쌓입니다. 영상과 음성 파일은 공유합니다.
  - **문장 검색**은 Ctrl+F로 엽니다. 화면에 표시 중인 원문 또는 한국어 자막을 검색하고 Enter로 첫 결과를 재생합니다. [초기화]로 전체 목록에 돌아옵니다.
  - **문장 구간 조정**은 문장을 선택하고 G를 누르면 열립니다. 파형 양쪽 손잡이를 드래그하거나 0.1초·0.5초 버튼으로 시작과 끝을 조정하세요. 원래 구간 앞뒤 3초 안에서 바꿀 수 있습니다. [미리 듣기]와 [저장 후 듣기]는 연습 횟수에 포함되지 않습니다.
  - **영어 자막 교정**은 같은 창에서 가능합니다. 원문 표시를 켜고 잘못 붙은 단어나 오타를 고치면 다음 채점과 받아쓰기, 복습에 적용됩니다. 원본 파일과 과거 점수는 유지됩니다. [원래대로]를 누르면 해당 문장의 구간과 문구가 함께 초기화됩니다.
  - **학습 화면**에서 [목록 접기]로 영상을 넓게 보고 Ctrl+F로 목록과 검색을 다시 열 수 있습니다. [재생 설정]에서 음량, 자동 정지, 무음 감지, 파형 맞추기를 바꿀 수 있습니다. 좁은 창에서는 반복 횟수도 이곳에서 조절합니다.
- **재생**: libmpv 로 영상 재생. 문장 클릭 재생, 반복, 속도 0.5x~1.5x (피치 유지), 자유 재생 중 현재 문장 하이라이트
- **연습 모드**
  - 쉐도잉: 원본과 동시에 말하기 (영상이 끝나도 말을 마칠 때까지 녹음)
  - 따라말하기: 듣고 → 말하고 → 원본과 내 녹음 이어서 비교
  - 녹음만: 원본 듣기 없이 바로 녹음 (같은 문장 반복 연습)
  - 무음 감지 자동 종료 (배경 소음을 재서 감도 자동 조절), Space 로 수동 종료
- **채점**은 Whisper가 인식한 문장이나 받아쓰기 답안을 원문과 맞춰 빠짐·다름·추가를 구분합니다. 정확도는 `맞은 단어 수 ÷ (원문 단어 수 + 추가 단어 수)`입니다. 일본어는 글자를 셉니다. 추임새와 효과음 표기를 제외하고, 흔한 영어 축약형(`I'm`과 `I am`), 0~99의 숫자와 영어 표기, 하이픈으로 묶인 단어를 띄어 쓴 경우를 같은 답으로 인정합니다. 음성 인식 오류도 점수에 영향을 줄 수 있습니다.
  - 녹음이 너무 짧거나 거의 무음일 때, 인식된 단어가 없을 때는 점수를 비워 둡니다. [기록] 탭의 [최근 녹음 다시 채점]은 기존 점수를 유지하고 새 결과만 화면에 보여 줍니다.
  - 영어에서 원문과 대응하는 단어가 너무 적으면 소리 비교를 생략합니다. 서로 다른 단어를 억지로 짝지어 발음 힌트를 주는 경우를 줄였습니다. 직접 조정한 구간은 앞뒤 여유 시간 없이 선택한 원음만 비교합니다.
  - **발음 (소리 유사도)**: 정확도가 "whisper 가 받아 적은 글자" 를 원문과 비교하는 것이라면, 발음 점수는 **실제 낸 소리** 를 원음과 비교한다. 단어마다 원음과 내 녹음의 스펙트럼 모양(MFCC) 을 DTW 로 맞춰 코사인 거리를 재고, 화자 · 마이크 차이를 상쇄하기 위해 같은 문장의 이웃 단어(엉뚱한 짝)와의 거리로 나눈 비율로 점수를 낸다 (1.0 = 아무 단어나 댄 것과 같음 → 0점, 0.55 이하 → 100점). 단어 아래 "소리" 표시와 "'word' 소리가 다름" 힌트는 그 단어가 엉뚱한 단어만큼 다르게 들렸다는 뜻 — 우클릭으로 원음과 이어 들어 보면 된다. 단어 정렬이 없으면(일본어) 문장 전체 DTW 거리로 낸다. 실제 녹음으로 맞춘 눈금이라 대략의 지표이며 억양 · 리듬 · 강세처럼 기록 탭에 남는다
- **억양 · 리듬 · 강세**: 정확도 옆에 세 점수를 더 보여 준다 (AI 없이 PC 안에서 계산). 억양은 원음 화자와 내 녹음의 음높이 곡선을 각자 자기 중앙값 기준 반음으로 바꿔(목소리가 높든 낮든 상관없음) DTW 로 시간을 맞춘 뒤 비교하고, 리듬은 whisper 단어 시각으로 단어별 길이 비율 · 쉼 · 전체 속도를, 강세는 단어별 상대 크기 차이를 본다. 파형 위에 두 음높이 곡선과 단어 눈금이 겹쳐 그려지고(내 파형에는 원음 곡선이 점선으로 함께), 단어 버튼 아래에 "길게 · 세게 · 높게" 처럼 그 단어에서 바꿀 점이 적힌다. 단어를 **우클릭**하면 원음의 그 단어와 내 녹음의 그 단어를 이어서 들려 준다. 단어 시각은 whisper 의 DTW 정렬 시각을 쓰고 소리에 맞춰 다듬으며, 자막 시각이 실제 말과 어긋나는 것을 감안해 원음은 앞뒤 300 ms 를 더 읽고 기준 문장과 맞는 단어만 쓴다
  - 한 문장을 처음 채점할 때는 원음 구간도 whisper 로 한 번 인식해 단어 시각을 저장하므로 두 배쯤 걸리고, 다음부터는 저장된 값을 쓴다. 배경 음악이 큰 영상은 신뢰도가 떨어지며, 측정할 수 없는 항목은 0 점으로 보이는 대신 숨긴다
- **문장 학습** ([학습] 탭)
  - 리스닝: 자막을 숨긴 채 문장을 듣고 받아쓰기. 대소문자 · 문장 부호는 무시하고 단어 단위로 채점
  - [문장] 탭 아래 패널에도 받아쓰기 칸이 있어 쉐도잉하면서 바로 쓸 수 있다: H 로 자막을 숨기고 듣고, D 로 칸에 가서 들리는 대로 친 뒤 Enter 하면 정답과 단어별 채점이 그 줄에만 나온다 (나머지는 숨긴 그대로). 그대로 S 를 눌러 쉐도잉으로 이어진다. 기록은 리스닝 연습으로 남는다
  - 영작: AI 해설의 한국어 번역만 보고 영어로 써 보기 (번역이 없으면 그 자리에서 생성)
  - 문제 진행 중에는 자막 · 문장 목록 · 단어 발음 · 해설에서 정답이 숨겨지고, 채점 결과는 연습 기록과 통계에 반영
- **AI 표현 해설** (Claude / ChatGPT / Gemini 중 선택, 본인 API 키 사용)
  - 문장마다 한국어 번역, 배울 만한 표현(뜻 · 뉘앙스 · 예문), 문법 포인트를 생성. 앞뒤 문장을 문맥으로 함께 보냄
  - 한 문장씩 또는 영상 전체를 한 번에 생성하고 DB 에 캐시
  - 마음에 드는 표현은 [저장] → 표현 노트에 모이고, 간격 반복으로 복습 세션에 카드로 나온다 (앞면 표현 → 뜻 보기 → 평가)
  - API 키는 Windows 는 DPAPI, macOS 는 Keychain 으로 이 PC 의 사용자 계정만 풀 수 있게 암호화해 저장
- **기록과 복습** (SQLite)
  - 홈: 영상별 진행률, 연습 횟수, 평균 점수, 마지막 연습, 최근 30일 그래프, 연속 학습일
  - 문장별 연습 이력과 예전 녹음 다시 듣기, 북마크
  - 간격 반복: 연습한 문장은 다음 날 복습 목록에 나타나고, 어려움 / 보통 / 쉬움 평가로 다음 복습일이 정해진다 (SM-2 단순화)
  - 복습 세션: [복습 시작] 한 번으로 복습할 문장을 순서대로 열어 준다
- **원문 자막 숨기기**: [원문 자막] 체크(단축키 H) 를 끄면 영상 자막 · 문장 목록 · 단어 줄 · 파형의 원문이 모두 숨겨져 소리만 듣고 따라 말하는 연습을 할 수 있다 (한국어 자막은 따로 켜고 끈다. 채점 뒤에도 정확도 · 억양 · 리듬 · 강세 점수만 보이고 단어별 결과 · 들린 문장은 숨긴다. 해설은 그대로)
- **자막 붙은 단어 떼기**: 자막 파일에 "beenafter", "you'reout" 처럼 띄어쓰기가 빠진 단어가 있으면 영상을 열 때 영어 오프라인 사전으로 검토해 "been after", "you're out" 으로 고친다 (사전에 없는 토큰을 두 조각이 모두 사전에 있을 때만 나누고, 이름 · 합성어가 갈라지지 않게 짧은 조각은 흔한 단어일 때만 허용). 학습 기록이 있는 문장은 보존하고 새 분할본에 교정을 적용합니다. `subtitle_test <segments.json>` 으로 어떤 문장이 바뀔지 미리 볼 수 있다
- **자막 시각 보정**: 자막 큐가 실제 말과 어긋난 문장(큐가 문장 중간에서 끝나거나 다음 문장이 앞 문장 꼬리부터 시작하는 경우)은 whisper 로 잡은 단어 시각으로 실제 구간을 쓴다. 문장을 고르면(그리고 다음 두 문장을 미리) 앞뒤 1.5초를 넓혀 인식해 기준 문장과 맞는 단어만 남기고, 첫 단어 100 ms 앞 ~ 마지막 단어 150 ms 뒤를 재생 · 쉐도잉 · 채점 구간으로 쓴다 (큐에서 1.5초 넘게는 벗어나지 않음). 결과는 DB(seg_words)에 저장돼 다음부터 바로 쓴다
- **파형 표시**: 원본 문장과 내 녹음의 파형을 나란히 표시. 원본 파형에는 단어 경계와 단어가 적힌다 (문장을 고르면 whisper 로 원음 단어 시각을 한 번 인식해 저장, 채점 때도 그대로 재사용). 파형을 클릭하면 그 지점부터 문장 끝까지 다시 들려 준다 (긴 문장을 중간부터 따라잡을 때. 반복 설정이 있으면 그 지점으로 되돌아간다)
- **음량**: 영상 음량과 내 녹음 재생 음량을 따로 조절 (설정 기억)
- **단어 발음과 뜻**: 현재 문장이 단어 버튼으로 펼쳐지고, 클릭하면 시스템 음성 합성(영어 음성)이 발음을 읽어 주면서 뜻 팝업이 뜬다. **오프라인 영어 사전**(약 6MB, 팝업의 [영어 사전 받기] 로 한 번)이 있으면 AI 없이 기본형 · 발음 기호 · 품사별 한국어 뜻 · 짧은 영어 정의가 바로 나온다. 변화형(`got` → get 의 과거형, `bucks` → buck 의 복수형)과 축약형(`didn't` → did not)도 원형으로 찾는다. 문맥에 맞는 설명이 필요하면 [AI 로 문맥 설명] 을 눌러 그때만 AI 를 한 번 호출하고, 결과는 저장해 다시 묻지 않는다. 사전이 없으면 온라인 Wiktionary 영어 정의를 보여 준다. 팝업에서 바로 [표현 노트에 저장]. 천천히 듣기 옵션, 표현 탭과 복습 카드에도 [듣기]. 발음은 오프라인, 별도 설치 없음
- **문장 복사**: 단어 버튼 위를 드래그하면 그 범위의 단어가 클립보드에 복사되고, [문장 복사]로 문장 전체도 복사할 수 있다

## 다운로드 (사용자용)

[Releases](https://github.com/JuZeroKR/YouShadow/releases) 에서 받습니다.

| 파일 | 설명 |
|---|---|
| `YouShadow-Setup-v*.exe` | Windows 10/11 64bit 설치 프로그램. 관리자 권한 없이 사용자 폴더에 설치되고 시작 메뉴에 등록됩니다 |
| `YouShadow-v*-win64.zip` | Windows 포터블. 압축을 풀고 `YouShadow.exe` 를 실행합니다 |
| `YouShadow-v*-macos-arm64.zip` | macOS 12+ (Apple Silicon). 압축을 풀고 `YouShadow.app` 을 응용 프로그램 폴더로 옮겨 실행합니다 |

- yt-dlp, ffmpeg, deno 가 동봉되어 있어 따로 설치할 것이 없습니다.
- 발음 채점과 자막 없는 영상의 대본 생성에 쓰는 whisper 모델(148MB)은 앱 상단의 [STT 모델 받기] 버튼으로 받습니다.
- 학습 데이터는 Windows 는 `%LOCALAPPDATA%\YouShadow`, macOS 는 `~/Library/Application Support/YouShadow` 에 저장되며, 프로그램을 제거해도 남습니다.
- 코드 서명이 없어서 처음 실행할 때 경고가 뜰 수 있습니다. Windows 는 SmartScreen 에서 [추가 정보] → [실행], macOS 는 우클릭 → [열기] 로 진행하세요 (막히면 `xattr -dr com.apple.quarantine /Applications/YouShadow.app`).

## 빌드 (개발자용)

### Windows

요구 사항: Windows 10/11, Visual Studio 2022 이상 (MSVC), CMake 3.20+, git

```powershell
# 1. 의존성 받기 (third_party/ 와 models/ 에 설치, 저장소에는 포함되지 않음)
powershell -ExecutionPolicy Bypass -File scripts\setup-deps.ps1

# 2. 빌드 (설치된 최신 Visual Studio 를 자동으로 사용)
cmake -S . -B build -A x64
cmake --build build --config Release

# 3. 실행에 필요한 외부 도구
winget install yt-dlp.yt-dlp     # yt-dlp + ffmpeg 가 PATH 에 들어간다
```

### macOS

요구 사항: macOS 12+, Xcode Command Line Tools, CMake 3.20+, git, [Homebrew](https://brew.sh)

```bash
# 1. 의존성 받기 (third_party/ 와 models/ 에 설치 + brew 로 glfw, mpv, yt-dlp, ffmpeg)
bash scripts/setup-deps.sh

# 2. 빌드
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# 3. 실행 (저장소 루트에서)
./build/youshadow-gui
```

플랫폼별 구현: HTTPS 는 WinHTTP ↔ 시스템 libcurl, API 키 암호화는 DPAPI ↔ Keychain(마스터 키) + AES-256, 단어 발음은 SAPI ↔ AVSpeechSynthesizer, 데이터 경로는 `%LOCALAPPDATA%\YouShadow` ↔ `~/Library/Application Support/YouShadow`. 첫 녹음 때 마이크 권한을 요청합니다.

### 공통 의존성

`scripts/setup-deps.ps1` (Windows) / `scripts/setup-deps.sh` (macOS) 가 받는 것:

| 라이브러리 | 용도 |
|---|---|
| [Dear ImGui](https://github.com/ocornut/imgui) + [GLFW](https://www.glfw.org/) | GUI |
| [libmpv](https://mpv.io/) ([zhongfly/mpv-winbuild](https://github.com/zhongfly/mpv-winbuild)) | 영상 재생 (OpenGL 텍스처로 렌더) |
| [whisper.cpp](https://github.com/ggml-org/whisper.cpp) + ggml-base.en 모델 | 음성 인식 (채점, 대본 생성) |
| [miniaudio](https://miniaud.io/) | 마이크 녹음, 녹음 재생 |
| [SQLite](https://www.sqlite.org/) | 학습 기록 |
| [nlohmann/json](https://github.com/nlohmann/json) | 자막 파싱 |

whisper.cpp 는 고정 커밋을 받은 뒤 `scripts/patches/*.patch` 를 적용한다 (현재: DTW 토큰 시각의 median filter 가 짧은 창에서 assert 로 프로그램을 죽이는 문제 — 상류 PR #4096 과 같은 수정). 이미 받아 둔 checkout 에도 스크립트를 다시 돌리면 적용된다.

### 배포 패키지 만들기

```powershell
powershell -ExecutionPolicy Bypass -File scripts\package.ps1   # Windows
```
```bash
brew install dylibbundler
bash scripts/package.sh                                        # macOS
```

`dist/` 에 만들어집니다 — Windows 는 포터블 zip 과 Inno Setup 설치 프로그램, macOS 는 `YouShadow.app` 과 zip (libmpv 등 의존 dylib 을 앱에 동봉하고 ad-hoc 서명). 둘 다 yt-dlp, ffmpeg, deno 를 내려받아 동봉합니다. `v*` 태그를 push 하면 GitHub Actions 가 두 플랫폼 모두 빌드해서 Release 에 올립니다.

## 실행

```
run-gui.cmd                                              # Windows
run-gui.cmd https://www.youtube.com/watch?v=VIDEO_ID

./build/youshadow-gui                                    # macOS
./build/youshadow-gui https://www.youtube.com/watch?v=VIDEO_ID
```

실행하면 홈 화면이 뜹니다. 상단 입력창에 URL 을 넣고 [불러오기]를 누르면 다운로드 후 학습 화면으로 넘어갑니다. 처음 한 번만 받고 그 뒤로는 캐시를 씁니다.

일본어를 공부하려면 홈 화면 상단의 "학습 언어" 에서 일본어를 고른 뒤 영상을 불러오세요. 영상마다 언어가 기억되므로 영어 영상과 일본어 영상을 섞어 둘 수 있습니다. 일본어 단어 발음은 Windows 설정 > 시간 및 언어 > 음성 > 음성 추가에서 일본어를 설치해야 나옵니다.

내 PC 의 영상은 [파일 열기] 로 고르거나 영상 파일(자막 파일과 함께여도 됨) 을 창에 끌어다 놓으면 됩니다. 입력창에 파일 경로를 붙여 넣어도 됩니다. 영상과 같은 이름의 .smi/.srt/.vtt 가 같은 폴더에 있으면 자동으로 읽습니다. 자막 파일만 끌어다 놓으면 열려 있는 영상의 자막을 바꿉니다 (학습 기록이 아직 없는 영상만).

저장소 루트에서 실행하면(개발 모드) `data/`, `models/` 를 쓰고, 그 외에는 Windows 는 `%LOCALAPPDATA%\YouShadow`, macOS 는 `~/Library/Application Support/YouShadow` 를 씁니다. 외부 도구 출력은 그 아래 `logs/tools.log` 에 남습니다.

### 단축키

| 키 | 동작 |
|---|---|
| Space | 재생 / 일시정지, 녹음 중이면 녹음 끝내기 |
| ← / → | 이전 / 다음 문장 |
| R | 현재 문장 다시 |
| Ctrl+F | 문장 검색, Enter로 첫 결과 재생 |
| F | 영어 발음 연습 시작·종료. 구절별로 듣고 따라 한 뒤 문장 전체를 원속도까지 연습 |
| G | 문장 구간과 영어 자막 교정, 문구를 편집하지 않을 때 Space로 미리 듣기 |
| D | 받아쓰기 입력, Enter로 채점 |
| S | 쉐도잉 |
| E | 따라말하기 |
| T | 녹음만 |
| B | 북마크 |
| H | 원문 자막 켜기/끄기 (끄면 영상 자막 · 문장 목록 · 단어 줄 · 파형의 원문을 숨겨 소리만 듣고 따라 말하기) |
| K | 한국어 자막 켜기/끄기 |
| P | 읽기 · 발음 켜기/끄기 (일본어) |

### AI 표현 해설 설정

상단 [AI 설정]에서 Claude(Anthropic) / ChatGPT(OpenAI) / Gemini(Google) 중 하나를 고르고 API 키를 넣습니다. [모델 목록]으로 사용 가능한 모델을 받아 고를 수 있고 [연결 테스트]로 확인합니다.

- 키 발급: console.anthropic.com / platform.openai.com / aistudio.google.com
- 비용은 각 서비스에 본인 계정으로 청구됩니다. 문장 하나에 입력·출력 합쳐 수백 토큰 수준입니다.
- 학습 화면 오른쪽 [표현] 탭에서 [이 문장 해설] 또는 [모든 문장 해설]. 결과는 캐시되어 다시 요청하지 않습니다. 표현 옆 [저장]을 누르면 [표현 노트]에 모이고 복습 세션에 카드로 나옵니다.

### 데이터 위치

```
data/
  youshadow.db               SQLite (영상, 문장, 연습 이력+점수, 복습 상태, 북마크)
  <VIDEO_ID>/
    video.mp4, audio.wav      원본 영상, 오디오 (mono 16kHz)
    video.en.json3            유튜브 자막
    segments.json             문장 분할 결과 (고정)
    rec/                      내 녹음 (wav)
models/ggml-base.en.bin      whisper 모델 (148MB)
```

`data/`, `models/`, `third_party/`, `build/`, `dist/` 는 저장소에 올라가지 않습니다.

## 구조

```
src/
  gui_main.cpp    ImGui 앱: 레이아웃, 연습 모드 상태 머신, 홈/복습 세션, 백그라운드 작업
  player.cpp      libmpv → OpenGL FBO 텍스처
  youtube.cpp     URL 파싱, yt-dlp / ffmpeg 호출
  lang.cpp        학습 언어(영어/일본어), 일본어 보조 (간이 토큰화, 가나 → 한국어 발음)
  jadict.cpp      일본어 오프라인 사전: IPADIC 격자 + 비터비 형태소 분할, 읽기/발음, JMdict 영어 뜻
  endict.cpp      영어 오프라인 사전: 표제어 · 변화형 표 · 규칙 변화로 원형 찾기, 품사별 한국어 뜻
  tools/ja_dict_build.cpp  mecab-ipadic + JMdict_e → ipadic.bin / jmdict.bin 팩 생성 (개발용)
  tools/en_dict_build.py   kaikki.org 위키낱말사전 추출 데이터 → en-dict.tsv 팩 생성 (개발용)
  transcript.cpp  단어 목록 → 문장 세그먼트, json3 자막 파싱
  subtitle.cpp    SMI / SRT / VTT 자막 파일 → 대사 단위 문장 (인코딩 감지, 언어 클래스 선택, 한국어 자막 맞추기)
  local.cpp       내 영상 파일 등록 (ID, 자막 찾기, 내장 자막 추출, 오디오 추출)
  stt.cpp         whisper.cpp 래퍼 (단어 타임스탬프 / 텍스트)
  drill.cpp       영어 발음 연습용 구절 분할, 단어 시각 추정, 연음 힌트와 단계별 속도
  scoring.cpp     원문 vs 인식 결과 편집 거리 정렬, 정확도
  prosody.cpp     억양 · 리듬 · 강세: 음높이(F0) 추출, 반음 정규화, DTW 정렬, 단어별 길이 · 크기 비교
  audio.cpp       miniaudio 녹음/재생, 파형 피크, 리샘플
  db.cpp          SQLite 저장소, 간격 반복, 통계, 설정, 해설 캐시, 표현 카드
  llm.cpp         Claude / OpenAI / Gemini REST 호출, 문장 해설 프롬프트
  http.cpp        HTTPS 클라이언트 (Windows: WinHTTP, macOS: libcurl)
  secret.cpp      API 키 암호화 (Windows: DPAPI, macOS: Keychain + AES)
  tts.cpp/.mm     단어 발음 (Windows: SAPI, macOS: AVSpeechSynthesizer)
  paths.cpp       데이터/모델 경로, 동봉 도구 PATH, 숨김 프로세스 실행
  main.cpp        CLI 버전 (초기 프로토타입)
  practice_test.cpp  문장 분할과 채점 회귀 테스트
  stt_test.cpp    STT + 채점 검증 도구
  prosody_test.cpp  억양 · 리듬 · 강세 분석 검증 도구
scripts/setup-deps.ps1 · .sh   의존성 설치 (Windows · macOS)
scripts/package.ps1 · .sh      배포 패키지 (Windows · macOS)
installer/youshadow.iss  Inno Setup 스크립트
.github/workflows/release.yml  태그 push 시 자동 빌드 · Release
```

빌드 후 `ctest --test-dir build -C Release --output-on-failure`로 문장 분할, 채점, 억양·리듬·강세 테스트를 실행합니다. 별도 사전이나 음성 모델이 필요 없습니다. `subtitle_test --split <video.en.json3> all`로 자막을 저장하지 않고 분할 결과를 확인할 수 있습니다.

테스트용으로 `youshadow-gui.exe --script cmds.txt` 를 주면 `load <id>` / `wait <초>` / `play <n>` / `split` (기존 기록을 유지한 채 새 분할본 열기) / `echo <n>` / `record` / `home` / `review` / `rate hard|good|easy` / `explain` / `explain_all` / `settings` / `tab <name>` / `rescore` (현재 문장의 마지막 녹음을 다시 채점) / `prosody_dump` (억양 · 리듬 · 강세 결과를 stderr 로) / `quit` 명령을 순서대로 실행합니다. 시연 GIF 도 이 방식으로 찍었습니다. `llm_test.exe <claude|openai|gemini> <API키>` 는 문장 해설 한 번을 콘솔에서 시험하고, `prosody_test.exe` 는 억양 · 리듬 · 강세 분석을 콘솔에서 시험합니다.

## 알아 둘 것

- 유튜브가 자막 요청을 일시적으로 막는 경우(HTTP 429)가 있습니다. 그때는 whisper 로 대본을 만들며, 몇 시간 뒤 다시 불러오면 자막을 받습니다.
- 채점은 CPU 에서 whisper base.en 모델로 돌립니다. 10초 녹음에 약 0.4초 걸립니다. 한 문장을 처음 채점할 때는 억양 · 리듬 비교를 위해 원음 구간도 한 번 인식하므로 두 배쯤 걸리고, 그 결과는 저장되어 다음부터는 빠릅니다.
- 개인 학습 용도로 만든 프로그램입니다. 영상 다운로드는 유튜브 약관을 확인하고 본인 책임으로 사용하세요.

## AI 사용 표기

이 프로젝트의 설계와 코드는 Anthropic 의 **Claude (Claude Code)** 와 대화하며 작성했습니다. 아키텍처 제안, 코드 작성, 디버깅, 문서 작성에 AI 를 사용했고, 기능 방향 결정과 실제 사용 테스트는 사람이 했습니다.

## 다음 단계 후보

- 문장 편집 (분할 / 병합)
- 더 큰 whisper 모델 선택 (small.en), GPU 가속
- 음소 단위 발음 피드백 (r/l, th 같은 소리 자체)

## 사전 데이터 출처

일본어 모드의 오프라인 사전 팩(GitHub 릴리스 `ja-dict-v1`) 은 다음 데이터를 변환한 것입니다. 팩 안에 라이선스 전문이 들어 있습니다.

- **mecab-ipadic 2.7.0** (나라첨단과학기술대학원대학 IPADIC 라이선스) — 형태소 분할과 읽기
- **JMdict** (Electronic Dictionary Research and Development Group, CC BY-SA 4.0) — 영어 뜻과 품사

영어 오프라인 사전 팩(GitHub 릴리스 `en-dict-v1`) 은 위키낱말사전(Wiktionary 영어판 · 한국어판, CC BY-SA 4.0) 을 [kaikki.org](https://kaikki.org) (Wiktextract, Tatu Ylonen) 의 추출 데이터에서 가공한 것입니다. `python tools/en_dict_build.py <ko-extract.jsonl.gz> <kaikki.org-dictionary-English.jsonl.gz> models/en-dict` 로 다시 만들 수 있습니다.

## 라이선스

[MIT](LICENSE). 시연에 쓰인 영상은 TED 의 "Why Social Health Is Key to Happiness and Longevity | Kasley Killam" 이며 저작권은 TED 에 있습니다.
