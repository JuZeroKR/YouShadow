# YouShadow

[한국어](README.md) | **English**

A desktop app for practicing English shadowing with YouTube videos (C++, Windows / macOS).

Paste a link and it downloads the video with English subtitles, splits them into sentences, and lets you practice each one — loop playback, shadowing, and repeat-after-me recording — then grades your pronunciation with whisper speech recognition. Practice history is stored in SQLite, and a spaced-repetition scheduler picks which sentences to review.

![Demo](docs/demo.gif)

## Screenshots

| Study screen | Home (library) |
|---|---|
| ![Study screen](docs/study.png) | ![Home](docs/home.png) |

![Scoring](docs/scoring.png)

![Word meaning](docs/word.png)

![Japanese mode](docs/japanese.png)

## English pronunciation guide

Select an English sentence to see an approximate Korean reading, connected speech, silent letters and stress below the word buttons. Short readings also appear below the English subtitles. **P** toggles the guide. **H** hides it along with the transcript. Hidden quiz answers stay hidden.

- Select [자세히] to compare individual words with their connected forms. For example, *could you* can sound like ‘쿠쥬’. The l in *could* is silent. Press **F**, select [could + you 듣기] to hear the original pair and press **R** to return to the current step.
- A stress value of 2 / 3 marks the second of three syllables. [원음 강세 추정] estimates emphasis from relative audio levels and word durations. [추천 강세] suggests a practice target when the audio evidence is insufficient.
- The app uses the bundled US English dictionary, pronunciation rules and available timing and pause information. Korean readings are approximations. They may miss individual sounds, different accents and some silent letters or links. An asterisk marks spelling-based guesses in the detail view.
- The guide runs locally without an API key or a separate dictionary download. It works with captions alone when recognition is unavailable.

## Practising fast English dialogue

1. Select an English line and press **F**. By default, you hear short phrases at **0.70×**. Repeat each phrase as the yellow bar counts down. Finish by repeating the full sentence at **0.85×** and **normal speed**.
2. Click a word to hear that part of the original audio. If an English system voice is installed, [또박또박 듣기] reads the selection slowly for comparison. Press **R** to play the current step again.
3. Try shorter phrases [더 짧게], extra speaking time [말할 시간 늘리기] or a starting speed as low as 0.55×. [이 단계 반복] repeats the listening and speaking turns together. **Space** pauses or restarts a step. **← →** move between steps.
4. Press **H** to hide the transcript and try again. **F** or **Esc** exits. This exercise leaves the microphone off and adds no attempts or scores to your history. Press **E** to switch to recording the whole sentence in repeat-after-me mode.

The app uses word timings from local speech recognition when available. With missing or unmatched words, it estimates boundaries from the caption and waveform, so you may hear neighbouring sounds. **G** adjusts the sentence boundaries. Korean translations cover the entire sentence. The Korean tips illustrate possible sound changes in connected speech. Actual pronunciation varies by speaker.

## Features

- **Load a video**: YouTube URL → yt-dlp downloads a 720p video and English subtitles (json3). If there are no subtitles, or YouTube blocks the subtitle request, a transcript is generated with whisper.cpp
- **Your own video files**: open mkv / mp4 / avi / mov / webm files from your PC with [파일 열기] or by dropping them onto the window. A subtitle with the same name in the same folder (.smi / .srt / .vtt, including variants like `name.en.srt`) is picked up automatically; otherwise an English subtitle track inside the video is extracted, and failing that whisper generates a transcript. SMI files are read in CP949, UTF-8, or UTF-16, and when several languages are present the English class is chosen; if several subtitles share the video's name (.smi and .srt, say), the one with the most English wins. The video itself is not copied — only its path is remembered
  - **Dialogue boundaries** split marked speaker changes such as `- Yes. - Thank you.` and join likely English continuations across cues no more than 400 ms apart. Korean translations follow the resulting intervals.
  - **Korean subtitles**: the Korean class inside an SMI, or a `name_k.srt` / `name.ko.srt` next to the video, is matched by time to the English lines and shown under the video subtitle and in the sentence list. Untick [한국어 자막] (shortcut K) to practise without the translation
- **Japanese mode**: pick English or Japanese as the study language on the home screen. Japanese videos download Japanese subtitles, each sentence is split into morphemes with the **Korean pronunciation** under every token and a whole-sentence pronunciation line under the subtitle (so you can shadow even when you cannot read the kanji). Click a token for its base form, reading (hiragana), Korean pronunciation, part of speech and English meaning
  - **Offline dictionary**: press [일본어 사전 받기] once to download a ~17MB pack and segmentation, readings, pronunciation and meanings all work without AI. Segmentation is an in-house Viterbi lattice over MeCab's IPADIC dictionary (`src/jadict.cpp`); meanings are JMdict English glosses. Pronunciation rules such as the particle は→와 and long vowels (とうきょう→토쿄) follow the dictionary's pronunciation field
  - The AI is never called automatically; [AI 로 한국어 설명] in the word popup makes one call and stores the result. [이 문장만 AI 로] exists as a fallback when the dictionary is not installed
  - Scoring uses the multilingual whisper small model (466MB), converting both the original and the recognised text to kana readings before comparing, so kanji/kana spelling differences do not count as errors
  - Spoken pronunciation uses a Japanese voice when present (Windows: Settings > Add voices > Japanese; macOS has Kyoko built in); otherwise the Korean voice reads the Korean transliteration
  - Untick [읽기·발음 표시] (shortcut P) to hide every reading/pronunciation hint — under the tokens, the reading lines, under the subtitle, and in the sentence list — so you can practise reading the kanji yourself; clicking a word still reveals it in the popup
- **Sentence splitting** considers punctuation, pauses and speaker changes. Long English passages are divided into groups of up to 40 words using clause boundaries, duration and the lengths on both sides. Words sharing a caption timestamp receive estimated times based on character count. Japanese uses 。！？ and character count.
  - Older videos with available subtitles and no study records update on reopening. If a video has history or bookmarks, use [새 분할로 열기] in the [문장] tab to create a separate library entry with its own progress. The original entry keeps its recordings and history. Both entries share the media.
  - Use Ctrl+F to search visible original or Korean captions. Enter plays the first match and [초기화] clears the search.
  - Press G to drag the waveform handles or use the 0.1 and 0.5 second buttons within three seconds of the original clip. Preview or use [저장 후 듣기] to save and listen without logging a practice session.
  - With English captions visible, edit typos and word spacing in the same window. Corrections apply to scoring, dictation and review. Source files and previous scores stay intact. [원래대로] resets both text and timing for this sentence.
  - [목록 접기] hides the sidebar. Ctrl+F brings it back and focuses search. [재생 설정] groups volume, auto-stop, silence detection and waveform alignment. In narrow windows it also contains the repeat count.
- **Playback**: video via libmpv. Click a sentence to play it, loop, 0.5x–1.5x speed (pitch preserved), current sentence highlighted during free playback
- **Practice modes**
  - Shadowing: speak along with the original (recording continues until you finish, even after the clip ends)
  - Repeat-after-me: listen → speak → hear the original and your recording back to back
  - Record only: record right away without hearing the original (for drilling the same sentence)
  - Auto-stop on silence (background noise is measured to auto-tune sensitivity), or press Space to stop manually
- **Scoring** aligns recognized speech or a typed answer with the reference and highlights missing, different and extra words. Accuracy equals matches divided by the reference count plus extras, using characters for Japanese. Common English contractions, numbers from 0 to 99 and hyphenated words can match their written-out forms. Fillers and sound tags are skipped.
  - Very short or near-silent recordings and empty recognition results receive no score. Use [최근 녹음 다시 채점] in [기록] to check the latest recording without changing the saved score.
  - English sound comparisons skip unrelated word pairs and are withheld when too few words match. A manually adjusted clip uses exactly the chosen range without extra audio at either end.
  - **Intonation · rhythm · stress**: three more scores next to the accuracy, computed offline on your PC with no AI. Intonation converts both the original speaker's and your pitch curves to semitones relative to each speaker's own median (so a high or low voice does not matter), aligns them in time with DTW and compares. Rhythm uses whisper word timings to compare per-word duration ratios, pauses and overall speed; stress compares per-word relative loudness. Both pitch curves and word ticks are drawn over the waveforms (your waveform also carries the original curve as a dashed ghost), and each word button shows what to change there ("길게 · 세게 · 높게" = longer · stronger · higher). **Right-click** a word to hear the original speaker's word followed by yours. Word timings come from whisper's DTW token alignment, trimmed to the audio; because subtitle cues drift from the actual speech, the original is read with 300 ms of margin on both sides and only the words matching the reference sentence are used
  - The first time a sentence is scored the original clip is also transcribed once with whisper to get word timings, so it takes about twice as long; the timings are cached after that. Sources with loud background music are less reliable, and anything that cannot be measured is hidden rather than shown as 0
- **Sentence drills** ([학습] tab)
  - Listening: hear a sentence with subtitles hidden and type what you heard. Scored word by word, ignoring case and punctuation
  - Composition: see only the Korean translation (from the AI explanation) and write the English sentence (the translation can be generated on the spot)
  - While a drill is in progress the answer is hidden everywhere — subtitles, sentence list, word buttons, explanations — and results feed into practice history and stats
- **AI expression explanations** (pick one of Claude / ChatGPT / Gemini, with your own API key)
  - For each sentence: Korean translation, expressions worth learning (meaning · nuance · example), and grammar points. Neighboring sentences are sent as context
  - Generate one sentence at a time or the whole video at once; results are cached in the DB
  - Save an expression you like → it goes to the expression notebook and comes back as a flashcard in review sessions (front: expression → reveal meaning → grade)
  - API keys are encrypted so only your account on this PC can read them (Windows: DPAPI, macOS: Keychain)
- **History and review** (SQLite)
  - Home: per-video progress, practice counts, average score, last practiced, a 30-day chart, and study streak
  - Per-sentence practice history with playback of old recordings, and bookmarks
  - Spaced repetition: practiced sentences appear in the review list the next day; grading them hard / good / easy schedules the next review (simplified SM-2)
  - Review sessions: one click on [복습 시작] walks you through everything that is due
- **Waveforms**: the original sentence and your recording side by side
- **Volume**: separate video and recording-playback volume (remembered)
- **Word pronunciation and meaning**: the current sentence expands into word buttons; click one and the system speech synthesizer (an English voice) pronounces it while a meaning popup opens. With the **offline English dictionary** (about 6MB, one-time [영어 사전 받기] button in the popup) you get the base form, IPA, Korean meanings per part of speech and a short English definition with no AI call. Inflections (`got` → past of get, `bucks` → plural of buck) and contractions (`didn't` → did not) resolve to the base form. For a context-specific explanation press [AI 로 문맥 설명], which calls the AI once and caches the result; without the dictionary, English definitions come from online Wiktionary. Save straight to the expression notes from the popup. Also a slow-playback option, plus [듣기] buttons in the expressions tab and review cards. Pronunciation is offline, nothing to install
- **Copy sentences**: drag across the word buttons to copy that range to the clipboard, or use [문장 복사] to copy the whole sentence

## Download (for users)

Get it from [Releases](https://github.com/JuZeroKR/YouShadow/releases).

| File | Description |
|---|---|
| `YouShadow-Setup-v*.exe` | Windows 10/11 64-bit installer. Installs into the user folder without admin rights and registers a Start Menu entry |
| `YouShadow-v*-win64.zip` | Windows portable. Unzip and run `YouShadow.exe` |
| `YouShadow-v*-macos-arm64.zip` | macOS 12+ (Apple Silicon). Unzip and move `YouShadow.app` to Applications |

- yt-dlp, ffmpeg, and deno are bundled — nothing else to install.
- The whisper model (148MB), used for pronunciation scoring and for transcribing videos without subtitles, is downloaded with the [STT 모델 받기] button at the top of the app.
- Study data is stored in `%LOCALAPPDATA%\YouShadow` on Windows and `~/Library/Application Support/YouShadow` on macOS, and survives uninstalling.
- The binaries are not code-signed, so you may see a warning on first launch. On Windows: SmartScreen → More info → Run anyway. On macOS: right-click → Open (if that fails: `xattr -dr com.apple.quarantine /Applications/YouShadow.app`).

## Build (for developers)

### Windows

Requirements: Windows 10/11, Visual Studio 2022 or later (MSVC), CMake 3.20+, git

```powershell
# 1. Fetch dependencies (into third_party/ and models/, not committed)
powershell -ExecutionPolicy Bypass -File scripts\setup-deps.ps1

# 2. Build (uses the newest installed Visual Studio)
cmake -S . -B build -A x64
cmake --build build --config Release

# 3. External tools needed at runtime
winget install yt-dlp.yt-dlp     # puts yt-dlp + ffmpeg on PATH
```

### macOS

Requirements: macOS 12+, Xcode Command Line Tools, CMake 3.20+, git, [Homebrew](https://brew.sh)

```bash
# 1. Fetch dependencies (into third_party/ and models/, plus brew: glfw, mpv, yt-dlp, ffmpeg)
bash scripts/setup-deps.sh

# 2. Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# 3. Run (from the repo root)
./build/youshadow-gui
```

Platform-specific pieces: HTTPS is WinHTTP ↔ system libcurl, API-key encryption is DPAPI ↔ Keychain (master key) + AES-256, word pronunciation is SAPI ↔ AVSpeechSynthesizer, data lives in `%LOCALAPPDATA%\YouShadow` ↔ `~/Library/Application Support/YouShadow`. The first recording asks for microphone permission.

### Shared dependencies

What `scripts/setup-deps.ps1` (Windows) / `scripts/setup-deps.sh` (macOS) fetches:

| Library | Purpose |
|---|---|
| [Dear ImGui](https://github.com/ocornut/imgui) + [GLFW](https://www.glfw.org/) | GUI |
| [libmpv](https://mpv.io/) ([zhongfly/mpv-winbuild](https://github.com/zhongfly/mpv-winbuild)) | video playback (rendered into an OpenGL texture) |
| [whisper.cpp](https://github.com/ggml-org/whisper.cpp) + ggml-base.en model | speech recognition (scoring, transcripts) |
| [miniaudio](https://miniaud.io/) | microphone recording, playback |
| [SQLite](https://www.sqlite.org/) | study history |
| [nlohmann/json](https://github.com/nlohmann/json) | subtitle parsing |

### Making release packages

```powershell
powershell -ExecutionPolicy Bypass -File scripts\package.ps1   # Windows
```
```bash
brew install dylibbundler
bash scripts/package.sh                                        # macOS
```

Output goes to `dist/` — on Windows a portable zip and an Inno Setup installer, on macOS `YouShadow.app` and a zip (libmpv and other dylib dependencies bundled into the app, ad-hoc signed). Both bundle yt-dlp, ffmpeg, and deno. Pushing a `v*` tag makes GitHub Actions build both platforms and upload to a Release.

## Running

```
run-gui.cmd                                              # Windows
run-gui.cmd https://www.youtube.com/watch?v=VIDEO_ID

./build/youshadow-gui                                    # macOS
./build/youshadow-gui https://www.youtube.com/watch?v=VIDEO_ID
```

You start on the home screen. Paste a URL into the box at the top and press [불러오기] (Load); after downloading you land on the study screen. Videos are downloaded once and cached.

To study Japanese, choose 일본어 under "학습 언어" (study language) at the top of the home screen before loading a video. Each video remembers its language, so English and Japanese videos can live side by side. Japanese word pronunciation on Windows requires the Japanese voice from Settings > Time & Language > Speech > Add voices.

For videos on your PC, use [파일 열기] (Open file) or drop the video file (optionally together with its subtitle file) onto the window; pasting a file path into the box also works. A .smi/.srt/.vtt with the same name in the same folder is read automatically. Dropping only a subtitle file replaces the subtitles of the open video (only while it has no practice history yet).

When run from the repo root (dev mode) it uses `data/` and `models/`; otherwise `%LOCALAPPDATA%\YouShadow` on Windows and `~/Library/Application Support/YouShadow` on macOS. External-tool output is logged to `logs/tools.log` under that folder.

### Shortcuts

| Key | Action |
|---|---|
| Space | play / pause; while recording, stop the recording |
| Ctrl+F | search visible captions and use Enter to play the first match |
| F | start or exit English pronunciation practice, from slow phrases to the full sentence at normal speed |
| P | toggle the English pronunciation guide or Japanese readings |
| G | adjust timing and correct English captions. Space previews when the text field is inactive |
| ← / → | previous / next sentence |
| R | replay current sentence |
| S | shadowing |
| E | repeat-after-me |
| T | record only |
| B | bookmark |

### Setting up AI explanations

Open [AI 설정] (AI Settings) at the top, pick Claude (Anthropic) / ChatGPT (OpenAI) / Gemini (Google), and paste your API key. [모델 목록] fetches the available models to choose from, and [연결 테스트] verifies the connection.

- Get keys at console.anthropic.com / platform.openai.com / aistudio.google.com
- Costs are billed to your own account with each service — a few hundred tokens per sentence, input and output combined.
- In the [표현] (Expressions) tab: [이 문장 해설] explains the current sentence, [모든 문장 해설] does the whole video. Results are cached and never re-requested. [저장] next to an expression collects it into [표현 노트] and it shows up as a flashcard in review sessions.

### Data locations

```
data/
  youshadow.db               SQLite (videos, sentences, practice history + scores, review state, bookmarks)
  <VIDEO_ID>/
    video.mp4, audio.wav      original video and audio (mono 16kHz)
    video.en.json3            YouTube subtitles
    segments.json             sentence-split result (fixed)
    rec/                      your recordings (wav)
models/ggml-base.en.bin      whisper model (148MB)
```

`data/`, `models/`, `third_party/`, `build/`, and `dist/` are not committed.

## Code layout

```
src/
  gui_main.cpp    ImGui app: layout, practice-mode state machine, home/review sessions, background jobs
  player.cpp      libmpv → OpenGL FBO texture
  youtube.cpp     URL parsing, yt-dlp / ffmpeg invocation
  lang.cpp        study language (English/Japanese), Japanese helpers (rough tokenizer, kana → Korean pronunciation)
  jadict.cpp      offline Japanese dictionary: IPADIC lattice + Viterbi segmentation, readings/pronunciation, JMdict glosses
  tools/ja_dict_build.cpp  mecab-ipadic + JMdict_e → ipadic.bin / jmdict.bin pack builder (dev tool)
  transcript.cpp  word list → sentence segments, json3 subtitle parsing
  subtitle.cpp    SMI / SRT / VTT subtitle files → word list (encoding detection, English class selection)
  local.cpp       local video registration (ID, subtitle lookup, embedded-track extraction, audio extraction)
  stt.cpp         whisper.cpp wrapper (word timestamps / text)
  drill.cpp       phrase boundaries, word timings, connected speech tips and speed progression for English drills
  pronunciation.cpp  English sounds, Korean readings, linking, silent letters and stress
  scoring.cpp     edit-distance alignment of original vs recognized text, accuracy
  prosody.cpp     intonation · rhythm · stress: F0 extraction, semitone normalization, DTW alignment, per-word duration/loudness comparison
  audio.cpp       miniaudio record/playback, waveform peaks, resampling
  db.cpp          SQLite storage, spaced repetition, stats, settings, explanation cache, expression cards
  llm.cpp         Claude / OpenAI / Gemini REST calls, explanation prompt
  http.cpp        HTTPS client (Windows: WinHTTP, macOS: libcurl)
  secret.cpp      API-key encryption (Windows: DPAPI, macOS: Keychain + AES)
  tts.cpp/.mm     word pronunciation (Windows: SAPI, macOS: AVSpeechSynthesizer)
  paths.cpp       data/model paths, bundled-tool PATH, hidden process execution
  main.cpp        CLI version (early prototype)
  practice_test.cpp  offline segmentation and scoring tests
  stt_test.cpp    STT + scoring test tool
  prosody_test.cpp  intonation · rhythm · stress analysis test tool
scripts/setup-deps.ps1 · .sh   dependency setup (Windows · macOS)
scripts/package.ps1 · .sh      release packaging (Windows · macOS)
installer/youshadow.iss  Inno Setup script
.github/workflows/release.yml  build & Release on tag push
```

For testing, `youshadow-gui --script cmds.txt` runs commands in order: `load <id>` / `wait <sec>` / `play <n>` / `echo <n>` / `record` / `home` / `review` / `rate hard|good|easy` / `explain` / `explain_all` / `settings` / `tab <name>` / `rescore` (re-score the current sentence's last recording) / `prosody_dump` (print intonation · rhythm · stress results to stderr) / `quit`. The demo GIF was captured this way. `llm_test <claude|openai|gemini> <API key>` tries one sentence explanation from the console, and `prosody_test` exercises the intonation · rhythm · stress analysis from the console.

## Good to know

- YouTube sometimes temporarily blocks subtitle requests (HTTP 429). In that case a whisper transcript is generated; reloading a few hours later usually gets the subtitles.
- Scoring runs the whisper base.en model on the CPU — about 0.4s for a 10-second recording. The first time a sentence is scored the original clip is transcribed once as well (for intonation · rhythm), so it takes about twice as long; the result is cached and later scorings are fast.
- This program was built for personal study. Downloading videos is your own responsibility; check the YouTube Terms of Service.

## AI usage disclosure

The design and code of this project were written in conversation with Anthropic's **Claude (Claude Code)**. AI was used for architecture suggestions, code, debugging, and documentation; feature decisions and real-world testing were done by a human.

## Possible next steps

- Sentence editing (split / merge)
- Larger whisper models (small.en), GPU acceleration
- Phoneme-level pronunciation feedback (the sounds themselves: r/l, th)

## Dictionary data sources

The pronunciation guide uses the US English entries and stress markings in [CMUdict](https://github.com/cmusphinx/cmudict/tree/74790861f652b15e4ac49015a90074ad62a27690). The original data and its [license](assets/cmudict.LICENSE) ship with the app.

The offline dictionary pack for Japanese mode (GitHub release `ja-dict-v1`) is converted from the following data. Full licence texts are included in the pack.

- **mecab-ipadic 2.7.0** (Nara Institute of Science and Technology, IPADIC licence) — segmentation and readings
- **JMdict** (Electronic Dictionary Research and Development Group, CC BY-SA 4.0) — English glosses and part-of-speech tags

## License

[MIT](LICENSE). The video used in the demo is TED's "Why Social Health Is Key to Happiness and Longevity | Kasley Killam"; copyright belongs to TED.
