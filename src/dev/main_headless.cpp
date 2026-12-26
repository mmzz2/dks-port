// 창 없이 가상 시간으로 돌리는 개발용 실행 파일. 입력 대본, 화면 저장, 원본과의 비교를 맡는다.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "../compat/dos.h"
#include "../game/game.h"
#include "../compat/audio.h"
#include "cpu.h"

void addLibraryHooks();
void addGameHooks();
extern std::map<u32, int> gCallCounts;
extern bool gCountCalls;

struct ScriptHost : Host {
    std::vector<std::pair<u64, u16>> keys;  // (마이크로초, BIOS 키 코드)
    u64 limit = 60000, every = 0, next = 0;
    std::string out;
    int shots = 0;
    // 보인 화면마다 {시각 ms, 길이 ms, 6비트 RGB의 CRC-32, 그림 여부}. 80ms 넘게 멈춘 화면은 색 16개와 색 번호를 덧붙인다
    FILE* frames = nullptr;
    bool framePixels = true;
    std::vector<u8> page, dac;
    u64 heldFrom = 0, seen = 0;
    bool glimpsed = false;
    FILE* wav = nullptr;
    std::unique_ptr<Audio> audio;
    u64 rendered = 0;

    void record() {  // 지난번부터 지금까지 보인 화면은 지금 M에 있는 화면이다
        const u8 *v = M.vram + (M.visiblePage & 1) * PAGE_PIXELS, *c = M.dac[0];
        if (page.empty() || memcmp(page.data(), v, page.size()) || memcmp(dac.data(), c, dac.size()))
            flushFrame(), page.assign(v, v + SCREEN_W * SCREEN_H), dac.assign(c, c + 48), heldFrom = seen;
        seen = M.us;
    }
    // 원본은 그리느라 시간이 걸려 잠깐이라도 보이는 화면. 가상 시간으로는 0초여도 남긴다
    void glimpse() {
        if (frames && !gMute) record(), glimpsed = true;
    }
    void pageShown() override { glimpse(); }
    void flushFrame() {
        if (page.empty() || (seen == heldFrom && !glimpsed)) return;
        glimpsed = false;
        static u32 table[3][256];  // [k]는 바이트 하나를 넣고 0을 k개 더 넣은 값. 픽셀 하나(세 바이트)를 한 번에 계산한다
        if (!table[0][1])
            for (int t = 0; t < 3; t++)
                for (u32 i = 0; i < 256; i++) {
                    u32 c = t ? table[t - 1][i] : i;
                    for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320 : 0);
                    table[t][i] = c;
                }
        u32 crc = ~0u;
        for (u8 p : page) {
            const u8* c = &dac[p * 3];
            crc ^= u32(c[0] | c[1] << 8 | c[2] << 16);
            crc = crc >> 24 ^ table[2][crc & 255] ^ table[1][crc >> 8 & 255] ^ table[0][crc >> 16 & 255];
        }
        const u32 head[4] = {u32(heldFrom / 1000), u32((seen - heldFrom) / 1000), ~crc, framePixels && seen - heldFrom >= 80000};
        fwrite(head, 4, 4, frames);
        if (head[3]) fwrite(dac.data(), 1, 48, frames), fwrite(page.data(), 1, page.size(), frames);
    }
    void renderSound() {
        i16 b[512];
        for (u64 want = M.us * Audio::RATE / 1000000; rendered < want;) {
            int n = int(std::min<u64>(512, want - rendered));
            audio->render(b, n), fwrite(b, 2, n, wav), rendered += n;
        }
    }
    void finish() {
        if (frames) flushFrame(), fclose(frames);
        if (!wav) return;
        u32 bytes = u32(rendered * 2), h[11] = {0x46464952, 36 + bytes, 0x45564157, 0x20746D66, 16, 0x10001, Audio::RATE, Audio::RATE * 2, 0x100002, 0x61746164, bytes};
        fseek(wav, 0, SEEK_SET), fwrite(h, 1, 44, wav), fclose(wav);
    }
    void song(const u8* p, int loops) override { if (audio) audio->song(p, loops); }
    void songStop() override { if (audio) audio->songStop(); }
    void songVolume(int v) override { if (audio) audio->songVolume(v); }
    void voice(const u8* p) override { glimpse(); if (audio) audio->voice(p); }
    void voiceStop() override { if (audio) audio->voiceStop(); }

    void tick() {
        if (!gMute && frames) record();
        if (!gMute && audio) renderSound();
        if (!gMute && every && M.us / 1000 >= next) next = M.us / 1000 + every, shot();
        if (M.us / 1000 >= limit) throw Quit();
    }
    void shot() {
        // 색을 입힌 24비트 BMP. 위에서 아래로 저장한다
        std::vector<u8> b(54 + SCREEN_W * SCREEN_H * 3);
        auto p32 = [&](int o, i32 v) { memcpy(&b[o], &v, 4); };
        b[0] = 'B', b[1] = 'M', p32(2, i32(b.size())), p32(10, 54), p32(14, 40), p32(18, SCREEN_W), p32(22, -SCREEN_H);
        b[26] = 1, b[28] = 24;
        const u8* v = M.vram + (M.visiblePage & 1) * PAGE_PIXELS;
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
            for (int c = 0; c < 3; c++) b[54 + i * 3 + c] = u8(M.dac[v[i]][2 - c] * 255 / 63);
        char name[64];
        snprintf(name, sizeof name, "/%07llu.bmp", (unsigned long long)M.us / 1000);
        if (FILE* f = fopen((out + name).c_str(), "wb")) fwrite(b.data(), 1, b.size(), f), fclose(f), shots++;
    }
    void wait(int) override { tick(); }
    void poll() override { M.us += 1000, tick(); }
    bool keyReady() override {
        if (bot && M.inputPos == keys.size() && M.us >= askAt && !gMute) ask();
        return M.inputPos < keys.size() && keys[M.inputPos].first <= M.us;
    }
    u16 keyGet() override { return keyReady() ? keys[M.inputPos++].second : 0; }

    // ── 자동 플레이 (tools/play.py) ──
    // 게임이 키를 기다릴 때마다 {시각, gWaiting, 데이터 세그먼트}를 표준 출력으로 보내고 표준 입력에서 할 일을 읽는다.
    // 'K' 키(u16)와 다음에 물어볼 때까지의 ms(u16), 'R' 읽을 주소(u32)와 길이(u32), 'Q' 끝
    bool bot = false;
    u64 askAt = 0;
    void ask() {
        auto get = [](void* p, size_t n) { if (fread(p, 1, n, stdin) != n) throw Quit(); };
        fwrite(&M.us, 8, 1, stdout), fwrite(&gWaiting, 18, 1, stdout), fwrite(&ds<u8>(0), 1, 0x3400, stdout), fflush(stdout);
        for (;;) {
            char op;
            get(&op, 1);
            if (op == 'Q') throw Quit();
            u32 w[2];
            if (op == 'R') {
                get(w, 8);
                fwrite(M.mem + w[0], 1, w[1], stdout), fflush(stdout);
                continue;
            }
            u16 k[2];
            get(k, 4);
            if (k[0]) keys.push_back({M.us, k[0]});
            askAt = M.us + k[1] * 1000;
            return;
        }
    }
    void keyFlush() override { while (keyReady()) M.inputPos++; }
    struct Move { u64 ms; i16 x, y, b; };
    std::vector<Move> moves;  // 비었으면 마우스가 없는 컴퓨터
    bool mouse(i16& x, i16& y, i16& b) override {
        for (; M.mousePos < moves.size() && moves[M.mousePos].ms * 1000 <= M.us; M.mousePos++) {
            const Move& m = moves[M.mousePos];
            M.mouseX = m.x, M.mouseY = m.y, M.mouseButtons = m.b;
        }
        x = M.mouseX, y = M.mouseY, b = M.mouseButtons;
        return !moves.empty();
    }
    std::vector<u8> resumeFrom, walked;  // 이어하기로 시작할 상태와, 마지막으로 걷던 상태
    bool resume(std::vector<u8>& s) override { return !resumeFrom.empty() && (s = resumeFrom, true); }
    void walking() override { if (keepWalked) walked = stateSave(); }
    bool keepWalked = false;
    int banks = 1, bankNow = 0;
    std::map<int, std::vector<u8>> bankData;
    int bank(int to, int& count) override {
        count = banks;
        if (to >= 0 && to != bankNow) bankData[bankNow] = gFiles["LBR3"], bankNow = to, gFiles["LBR3"] = bankData.count(to) ? bankData[to] : blankSaves(gFiles["LBR3"]);
        return bankNow;
    }
    void mouseMove(i16 x, i16 y) override { M.mouseX = x, M.mouseY = y; }
};

static u16 keyCode(const std::string& s) {
    static const std::pair<const char*, u16> names[] = {{"space", 0x3920}, {"esc", 0x011B}, {"up", 0x4800}, {"down", 0x5000},
                                                        {"left", 0x4B00}, {"right", 0x4D00}, {"enter", 0x1C0D}, {"t", 0x1474}, {"d", 0x2064}};
    for (auto& [n, c] : names)
        if (s == n) return c;
    fatal("모르는 키: %s", s.c_str());
}

// 원본 함수나 이식한 함수를 지금의 모드에 맞게 부른다
template <class R, class... A>
static R call(R (*fn)(A...), u16 seg, u16 off, A... a) {
    if (gMode == Mode::Native) return fn(a...);
    const u16 w[] = {u16(a)...};
    return R(runOriginal(seg, off, w, sizeof...(a)));
}

// 저장한 상태에서 전투 한 판만 돌린다. casts가 있으면 싸우지 않고 그 기술들을 차례로 쓴다
static void battle(i16 n, i16 mode, const std::vector<std::array<int, 3>>& casts) {
    if (casts.empty()) {
        printf("전투 %d: 결과 %d\n", n, call(fight, 0x2334, 0x0541, n, mode));
        return;
    }
    v::ftcheck = 1;
    call(load_fight, 0x2334, 0x02E4, n);
    for (auto [spell, who, target] : casts) {
        for (int i = 0; i < 11; i++)  // 앞의 기술에 쓰러지거나 마력이 마르지 않게
            for (int k = 0; k < 2; k++) v::sexs(i, k).cur = v::sexs(i, k).max;
        if (call(moho_pp, 0x1F5A, 0x061E, i16(spell), i16(who), i16(target)) == 1)
            call(hp_kill, 0x20CC, 0x0CF6, i16(who), i16(target), i16(i8(v::lunisex)), v::gcho, i16(i8(v::sobys)), i16(i8(v::killed)));
    }
}

static int run(int argc, char** argv) {
    ScriptHost host;
    std::string dir = "private/ELCID", keys, save, state, saveOut;
    u32 startTime = 0;
    bool release = false;
    int formation = -1, battleMode = 0;
    std::vector<std::array<int, 3>> casts;
    std::vector<std::pair<int, std::string>> pokes;
    std::string dump, record, resumeOut;
    std::vector<std::string> natives;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&] { if (i + 1 >= argc) fatal("값이 없음: %s", a.c_str()); return std::string(argv[++i]); };
        if (a == "--data") dir = next();
        else if (a == "--lbr3") save = next();          // 원본 폴더의 LBR3 대신 쓸 세이브
        else if (a == "--keys") keys = next();          // "7000:space 8000:down ..."
        else if (a == "--play") host.bot = true;        // 키를 표준 입출력으로 주고받는다
        else if (a == "--record") record = next();      // 누른 키를 "마이크로초 코드" 줄로 저장
        else if (a == "--replay") {                     // --record로 저장한 것을 그대로 누른다
            std::ifstream in(std::filesystem::u8path(next()));
            for (unsigned long long t, k; in >> t >> k;) host.keys.push_back({t, u16(k)});
        }
        else if (a == "--mouse") {                      // "7000:320,200,1 ..." 시각:x,y,단추(1 왼쪽, 2 오른쪽)
            const std::string t = next();
            unsigned long long ms;
            int x, y, b, n;
            for (const char* p = t.c_str(); sscanf(p, " %llu:%d,%d,%d%n", &ms, &x, &y, &b, &n) == 4; p += n) host.moves.push_back({ms, i16(x), i16(y), i16(b)});
        }
        else if (a == "--limit") host.limit = strtoull(next().c_str(), nullptr, 10);
        else if (a == "--shots") host.out = next(), std::filesystem::create_directories(std::filesystem::u8path(host.out));
        else if (a == "--every") host.every = strtoull(next().c_str(), nullptr, 10);
        else if (a == "--mode") { auto m = next(); gMode = m == "verify" ? Mode::Verify : m == "original" ? Mode::Original : Mode::Native; }
        else if (a == "--frames") { if (!(host.frames = fopen(next().c_str(), "wb"))) fatal("파일을 만들 수 없습니다"); }
        else if (a == "--no-pixels") host.framePixels = false;  // --frames에 그림은 빼고 CRC만
        else if (a == "--wav") { if (!(host.wav = fopen(next().c_str(), "wb"))) fatal("파일을 만들 수 없습니다"); fwrite("", 1, 1, host.wav), fseek(host.wav, 44, SEEK_SET); }
        else if (a == "--time") startTime = u32(strtoul(next().c_str(), nullptr, 10));  // 난수 시드가 되는 시작 시각
        else if (a == "--calls") gCountCalls = true;
        else if (a == "--shard") sscanf(next().c_str(), "%d/%d", &gShard, &gShards);
        else if (a == "--nofight") gSkipFight = true;  // 전투를 건너뛰고 이긴 것으로 한다 (원본 쪽도)
        else if (a == "--release") release = true;  // 배포판처럼, 옮기지 않은 함수가 불리면 멈춘다
        else if (a == "--keep-hero") gKeepHero = true;  // 앱처럼, 일행이 나오는 동안 주인공을 지우지 않는다
        else if (a == "--log") gLogChecks = true;
        else if (a == "--only") gOnly = next();
        else if (a == "--from") gVerifyFrom = strtoull(next().c_str(), nullptr, 10) * 1000;
        else if (a == "--state-out") gStateAt = strtoull(next().c_str(), nullptr, 10) * 1000, gStateOut = next();  // 시각과 파일
        else if (a == "--save-out") saveOut = next();  // 끝났을 때의 LBR3
        else if (a == "--resume") {     // 앱의 이어하기처럼 이 상태에서 시작할지 묻는다
            std::ifstream in(std::filesystem::u8path(next()), std::ios::binary);
            host.resumeFrom.assign(std::istreambuf_iterator<char>(in), {});
        }
        else if (a == "--cheat") {
            const std::string c = next();
            for (auto [n, p] : {std::pair{"unhurt", &gCheat.unhurt}, {"mana", &gCheat.freeMagic}, {"exp", &gCheat.exp10}, {"gold", &gCheat.gold10}, {"hit", &gCheat.hit10}})
                if (c == n) *p = true;
            if (c == "half" || c == "quarter") gCheat.fewer = c == "half" ? 2 : 4;
        }
        else if (a == "--banks") host.banks = atoi(next().c_str());
        else if (a == "--resume-out") resumeOut = next(), host.keepWalked = true;  // 끝났을 때 앱이 남길 상태
        else if (a == "--state") state = next();  // --state-out으로 저장한 데서 시작 (original과 verify만)
        else if (a == "--battle") sscanf(next().c_str(), "%d,%d", &formation, &battleMode);  // 상태를 불러와 이 전투만 돌린다
        else if (a == "--cast") {  // --battle의 편성에서 싸우는 대신 "기술,쓰는 사람,대상 ..."을 차례로 쓴다
            const std::string t = next();
            int s, w, g, n;
            for (const char* p = t.c_str(); sscanf(p, " %d,%d,%d%n", &s, &w, &g, &n) == 3; p += n) casts.push_back({s, w, g});
        }
        else if (a == "--poke") {  // "b4c=000102" 상태를 불러온 뒤 데이터 세그먼트를 고친다
            const std::string t = next();
            const size_t e = t.find('=');
            std::string b;
            for (size_t p = e + 1; p + 1 < t.size(); p += 2) b += char(std::stoi(t.substr(p, 2), nullptr, 16));
            pokes.push_back({std::stoi(t.substr(0, e), nullptr, 16), b});
        }
        else if (a == "--native") natives.push_back(next());
        else if (a == "--dump") dump = next();  // 끝났을 때의 메모리(스택 빼고), 화면, 시각
        else if (a == "--checks") gVerifyLimit = atoi(next().c_str());
        else fatal("모르는 인자: %s", a.c_str());
    }
    for (size_t p = 0; p < keys.size();) {
        size_t e = std::min(keys.find(' ', p), keys.size()), c = keys.find(':', p);
        if (e > p) host.keys.push_back({strtoull(&keys[p], nullptr, 10) * 1000, keyCode(keys.substr(c + 1, e - c - 1))});
        p = e + 1;
    }
#ifdef _WIN32
    if (host.bot) _setmode(0, _O_BINARY), _setmode(1, _O_BINARY);
#endif
    std::string error;
    if (!loadGame(dir, error)) fatal("%s", error.c_str());
    if (!save.empty()) {
        std::ifstream in(std::filesystem::u8path(save), std::ios::binary);
        gFiles["LBR3"].assign(std::istreambuf_iterator<char>(in), {});
        if (gFiles["LBR3"].size() < 7510) fatal("세이브를 읽을 수 없습니다: %s", save.c_str());
    }
    if (startTime) M.startTime = startTime;
    gHost = &host;
    if (host.wav) host.audio = std::make_unique<Audio>();
    const Mode mode = gMode;  // 비교 도중에 끝나면 gMode가 바뀐 채로 나온다
    gTraceOn = mode == Mode::Verify;
    addLibraryHooks(), addGameHooks();
    for (auto& n : natives) useNative(n);
    if (gSkipFight) addHook({0x2334, 0x0541, "fight", hook::Wrap<&fight>::call, false, hook::Wrap<&fight>::ret});
    if (!release) gRunOriginal = runUnported;
    try {
        if (formation >= 0) {
            loadState(state);
            M.inputPos = 0, M.mousePos = 0;  // 상태를 저장할 때와 입력 대본이 다르다
            for (auto& [at, b] : pokes) memcpy(&ds<u8>(u16(at)), b.data(), b.size());
            battle(i16(formation), i16(battleMode), casts);
        } else if (!state.empty() && gMode != Mode::Native) resumeOriginal(state);
        else if (gMode == Mode::Native) gameMain();
        else runOriginal(0x0E84, 0x0047, nullptr, 0);
    } catch (Quit&) {
    }
    host.finish();
    if (!record.empty()) {
        std::ofstream f(std::filesystem::u8path(record));
        for (auto& [t, k] : host.keys) f << t << ' ' << k << '\n';
    }
    if (!dump.empty()) {
        std::ofstream f(std::filesystem::u8path(dump), std::ios::binary);
        auto put = [&](const void* p, size_t n) { f.write(static_cast<const char*>(p), std::streamsize(n)); };
        put(M.mem, sizeof M.mem), put(M.vram, sizeof M.vram), put(M.dac, sizeof M.dac), put(&M.us, sizeof M.us);
    }
    if (!resumeOut.empty()) std::ofstream(std::filesystem::u8path(resumeOut), std::ios::binary).write(reinterpret_cast<const char*>(host.walked.data()), std::streamsize(host.walked.size()));
    if (!saveOut.empty()) {
        const auto& d = gFiles["LBR3"];
        std::ofstream(std::filesystem::u8path(saveOut), std::ios::binary).write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size()));
    }
    printf("끝 %llums, 그림 %d장\n", (unsigned long long)M.us / 1000, host.shots);
    if (release && formation < 0) printf("맵 %d, 단계 %d\n", v::opwt, v::progress);
    if (gCheat.fewer > 1 || getenv("DKS_COUNT")) printf("조우 %d/%d\n", gEncounters, gSteps);
    for (auto& [addr, n] : gCallCounts) printf("call %05x %d\n", addr, n);
    if (mode == Mode::Verify) reportCoverage();
    return gMismatches ? 1 : 0;
}

// 모든 곡을 연주하며 OPL에 쓰는 값을 16비트씩 적는다. 틱의 끝은 0xFFFF. tools/re/music.py가 원본과 비교한다
static int dumpMusic(const char* dir, const char* out, int ticks) {
    std::string error;
    if (!loadGame(dir, error)) fatal("%s", error.c_str());
    FILE* f = fopen(out, "wb");
    if (!f) fatal("파일을 만들 수 없습니다");
    const auto& all = gFiles["SOUND.0"];
    for (int i = 0; i < 25; i++) {
        const u8* e = &all[size_t(i) * 6];
        const u8* cmf = &all[rd16(e + 2) * 0xFFFFu + rd16(e)];
        u8* at = M.mem + 0x60000;
        memcpy(at, cmf, rd16(e + 4));
        std::vector<u16> log;
        Audio a;
        a.log = &log;
        a.song(at, -1), a.songVolume(70);
        for (int t = 0; t < ticks; t++) log.push_back(0xFFFF), a.tick();
        log.push_back(0xFFFF);
        a.songStop();
        const u32 n = u32(log.size());
        fwrite(&n, 4, 1, f), fwrite(log.data(), 2, n, f);
    }
    fclose(f);
    return 0;
}

int main(int argc, char** argv) {
    try {
        if (argc == 5 && !strcmp(argv[1], "music")) return dumpMusic(argv[2], argv[3], atoi(argv[4]));
        return run(argc, argv);
    } catch (Fatal& e) {
        fprintf(stderr, "%s\n", e.text.c_str());
        return 3;
    }
}
