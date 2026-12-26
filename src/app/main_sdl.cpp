// PC판과 안드로이드판의 공통 앱. 게임은 원본처럼 멈춰 기다리는 구조라 별도 스레드에서 돌리고, 주 스레드가 화면과 입력을 맡는다.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>

#include "../compat/audio.h"
#include "../compat/dos.h"
#include "../game/game.h"
#include "font.h"
#include "gamepad.h"
#include "glyphs.h"
#include "settings.h"
#include "touch.h"

namespace fs = std::filesystem;

namespace {
constexpr u64 MS = 1000000;
constexpr u64 REFRESH = 14286000;  // 원본 화면의 주사 주기 (70Hz)
constexpr int BANKS = 4;            // 저장 다섯 칸의 묶음
constexpr int VIEW_H = 480;        // 640×350을 4:3으로 보인다

// SDL 스캔코드 → BIOS 코드. shift는 보지 않는다
u16 biosCode(SDL_Scancode s) {
    static const char* rows[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'", "zxcvbnm,./"};
    static const u8 first[] = {0x02, 0x10, 0x1E, 0x2C};
    switch (s) {
        case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_AC_BACK: return 0x011B;
        case SDL_SCANCODE_BACKSPACE: return 0x0E08;
        case SDL_SCANCODE_TAB: return 0x0F09;
        case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x1C0D;
        case SDL_SCANCODE_SPACE: return 0x3920;
        case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return 0x4800;
        case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return 0x5000;
        case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return 0x4B00;
        case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return 0x4D00;
        case SDL_SCANCODE_HOME: return 0x4700;
        case SDL_SCANCODE_END: return 0x4F00;
        case SDL_SCANCODE_PAGEUP: return 0x4900;
        case SDL_SCANCODE_PAGEDOWN: return 0x5100;
        case SDL_SCANCODE_INSERT: return 0x5200;
        case SDL_SCANCODE_DELETE: return 0x5300;
        default: break;
    }
    if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F10) return u16((0x3B + s - SDL_SCANCODE_F1) << 8);
    const SDL_Keycode c = SDL_GetKeyFromScancode(s, SDL_KMOD_NONE, false);
    if (c < 33 || c > 126) return 0;
    for (int r = 0; r < 4; r++)
        if (const char* p = strchr(rows[r], char(c))) return u16((first[r] + (p - rows[r])) << 8 | c);
    return 0;
}

// 글꼴 번호 → 유니코드 (tools/assets/glyphs.txt)
const char* const GLYPHS =
#include "glyphs.inc"
    ;

struct Restart {};  // 처음부터 다시 시작한다

struct App : Host {
    std::atomic<bool> quit{false}, paused{false}, restart{false};
    std::mutex pauseLock;
    std::condition_variable pauseEnd;
    SDL_AudioStream* stream = nullptr;
    std::unique_ptr<Audio> audio;
    fs::path saveDir;

    // 화면. 게임 스레드가 보이는 페이지를 색까지 입혀 복사해 둔다
    std::mutex frameLock;
    std::vector<u32> frame = std::vector<u32>(SCREEN_W * SCREEN_H);
    bool fresh = false, covered = false;
    std::vector<u32> front;                 // 글자를 덮은 픽셀
    std::vector<GlyphWatch::Mark> marks;    // 고해상도로 그릴 글자
    GlyphWatch glyphs;

    Settings settings;
    Panel panel;
    std::vector<u8> firstSaves;  // 원본 폴더에 있던 LBR3

    std::mutex inputLock;
    std::deque<u16> keys;
    Gamepad pad;
    int mx = 320, my = 175, held = 0, clicked = 0;  // clicked: 게임이 읽기 전에 뗀 단추도 한 번은 전한다
    u64 clickedAt = 0;
    Waiting now{};  // 게임이 지금 기다리는 입력
    Touch touch;
    SDL_FRect picture = {0, 0, 1, 1};  // 창에서 게임 화면의 자리(픽셀)
    float density = 1;
    SDL_FingerID padFinger = 0, buttonFinger = 0;
    u32 down = 0;  // 누르고 있는 화면 단추
    bool tapped = false;
    int tapX = 0, tapY = 0;

    // 앱이 꺼질 때를 위해 걸을 때마다 떠 두는 진행
    std::mutex stateLock;
    std::vector<u8> state;
    bool unsaved = false;
    u64 taken = 0, wrote = 0;
    int place = -1;

    // 게임 스레드만 쓴다
    u64 due = SDL_GetTicksNS(), due4 = 0, lastUs = 0, copied = 0, flipped = 0;  // due: 가상 시계 lastUs에 해당하는 실제 시각

    // 게임 스레드가 자주 지나는 곳. 앱이 뒤로 가 있으면 여기서 멈춘다
    void checkpoint() {
        if (paused || panel.open) {
            std::unique_lock<std::mutex> g(pauseLock);
            pauseEnd.wait(g, [&] { return (!paused && !panel.open) || quit; });
        }
        if (quit) throw Quit();
        if (restart.exchange(false)) throw Restart();
        if (memcmp(&now, &gWaiting, sizeof now)) {
            std::lock_guard<std::mutex> g(inputLock);
            now = gWaiting, tapped = false;
        }
    }
    void setPaused(bool on) {
        {
            std::lock_guard<std::mutex> g(pauseLock);
            paused = on;
        }
        pauseEnd.notify_all();
        pauseSound();
        if (on) writeState();
        std::lock_guard<std::mutex> g(inputLock);
        dropInput();
    }
    void pauseSound() {
        if (stream) paused || panel.open ? SDL_PauseAudioStreamDevice(stream) : SDL_ResumeAudioStreamDevice(stream);
    }
    void dropInput() {
        keys.clear(), held = clicked = 0, pad.release();
        padFinger = buttonFinger = 0, down = 0, tapped = false;
    }
    // 주 스레드에서 inputLock을 잡고 부른다
    void showPanel(bool on) {
        {
            std::lock_guard<std::mutex> g(pauseLock);
            panel.open = on;
        }
        pauseEnd.notify_all();
        pauseSound(), dropInput();
    }
    void panelKey(u16 k) {
        if (panel.key(k, settings)) settings.save(settingsFile());
        if (!panel.open) showPanel(false);
    }
    void panelTap(float x, float y) {
        if (panel.tap(x, y, settings)) settings.save(settingsFile());
        if (!panel.open) showPanel(false);
    }
    fs::path settingsFile() const { return saveDir / "settings.txt"; }
    void stop() {
        {
            std::lock_guard<std::mutex> g(pauseLock);
            quit = true;
        }
        pauseEnd.notify_all();
    }
    // 뒤로 가는 알림은 이벤트 큐로 받으면 늦으므로 운영체제가 알리는 자리에서 바로 처리한다
    static bool SDLCALL watch(void* user, SDL_Event* e) {
        App* a = static_cast<App*>(user);
        if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND) a->setPaused(true);
        else if (e->type == SDL_EVENT_DID_ENTER_FOREGROUND) a->setPaused(false);
        else if (e->type == SDL_EVENT_TERMINATING) a->stop();
        return true;
    }

    void copyFrame() {
        copied = SDL_GetTicksNS();
        u32 colors[256];
        for (int i = 0; i < 256; i++) {
            auto up = [&](int c) { return u32(M.dac[i][c] << 2 | M.dac[i][c] >> 4); };
            colors[i] = 0xFF000000 | up(0) << 16 | up(1) << 8 | up(2);
        }
        const u8* v = M.vram + (M.visiblePage & 1) * PAGE_PIXELS;
        std::lock_guard<std::mutex> g(frameLock);
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) frame[i] = colors[v[i]];
        if (settings.sharpFont()) glyphs.find(v, colors, frame.data(), front, marks, covered);
        else marks.clear(), covered = false;
        fresh = true;
    }
    // 게임을 몇 배로 돌릴지. ×2한 정수
    int speed() const {
        if (v::ftcheck == 1) return settings.battleSpeed();
        return gWaiting.kind == Waiting::Walk || gWaiting.kind == Waiting::World ? settings.walkSpeed() : settings.storySpeed();
    }
    // 가상 시계 M.us가 실제 시계를 앞서지 않게 기다린다. 많이 밀렸으면 따라잡으려 하지 않는다
    void sync() {
        checkpoint();
        const int fast = speed();
        due4 += (M.us - lastUs) * 2000, lastUs = M.us;
        due += due4 / u64(fast), due4 %= u64(fast);
        u64 now = SDL_GetTicksNS();
        if (now - copied >= 8 * MS || (due > now && due - now >= 4 * MS)) copyFrame(), now = SDL_GetTicksNS();
        if (now > due + 50 * MS) due = now;
        if (fast > 2 && due < now + MS) return;  // 1ms보다 짧게는 정확히 쉴 수 없으니 모아서 쉰다
        while (due > now) {
            SDL_DelayNS(std::min<u64>(due - now, 50 * MS));
            checkpoint();
            now = SDL_GetTicksNS();
        }
    }
    void wait(int) override { sync(); }
    void poll() override { M.us += 1000, sync(); }
    // 원본은 그리는 데 시간이 걸려 화면 전환이 주사보다 빠를 수 없었다. 지금은 순식간이라 한 주기를 보장한다
    void pageShown() override {
        const u64 now = SDL_GetTicksNS(), next = flipped + REFRESH * 2 / u64(speed());
        if (now < next) {
            SDL_DelayPrecise(next - now);
            due += next - now;
        }
        flipped = SDL_GetTicksNS();
        copyFrame();
        checkpoint();
    }

    bool keyReady() override { std::lock_guard<std::mutex> g(inputLock); return !keys.empty(); }
    u16 keyGet() override {
        std::lock_guard<std::mutex> g(inputLock);
        if (keys.empty()) return 0;
        u16 k = keys.front();
        return keys.pop_front(), k;
    }
    void keyFlush() override { std::lock_guard<std::mutex> g(inputLock); keys.clear(), clicked = 0; }
    bool mouse(i16& x, i16& y, i16& b) override {
        std::lock_guard<std::mutex> g(inputLock);
        if (SDL_GetTicks() - clickedAt > 1500) clicked = 0;  // 장면이 도는 동안 누른 것이 한참 뒤의 메뉴를 고르지 않게. 제목 화면은 1.2초마다 읽는다
        x = i16(mx), y = i16(my), b = i16(held | clicked), clicked = 0;
        return true;
    }
    bool tap(i16& x, i16& y) override {
        std::lock_guard<std::mutex> g(inputLock);
        if (!tapped) return false;
        return x = i16(tapX), y = i16(tapY), tapped = false, true;
    }
    // 게임이 커서를 옮길 때 실제 마우스는 건드리지 않는다. 다음에 마우스를 움직이면 그 자리로 온다
    void mouseMove(i16 x, i16 y) override { std::lock_guard<std::mutex> g(inputLock); mx = x, my = y; }

    void glyph(int id, int x, int y, const u16* rows, bool done) override { glyphs.drawn(id, x, y, rows, done); }

    void song(const u8* p, int loops) override { audio->song(p, loops); }
    void songStop() override { audio->songStop(); }
    void songVolume(int v) override { audio->songVolume(v); }
    void voice(const u8* p) override { audio->voice(p); }
    void voiceStop() override { audio->voiceStop(); }

    // 원본 폴더는 건드리지 않고 저장 폴더에 쓴다
    void fileWritten(const std::string& name) override {
        const auto& d = gFiles[name];
        const std::string as = name == "LBR3" ? bankFile(settings.bank) : name;
        const fs::path to = saveDir / as, tmp = saveDir / (as + ".tmp");
        std::ofstream out(tmp, std::ios::binary);
        out.write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size()));
        out.close();
        std::error_code ec;
        if (out) fs::rename(tmp, to, ec);
        if (!out || ec) fatal("저장하지 못했습니다: %s", to.u8string().c_str());
    }
    // 첫 묶음은 원본과 같은 이름이다
    static std::string bankFile(int bank) { return bank ? "LBR3-" + std::to_string(bank + 1) : "LBR3"; }
    std::vector<u8> bankData(int bank) const {
        std::ifstream in(saveDir / bankFile(bank), std::ios::binary);
        std::vector<u8> d{std::istreambuf_iterator<char>(in), {}};
        if (d.size() >= firstSaves.size()) return d;
        return bank ? blankSaves(firstSaves) : firstSaves;
    }
    int bank(int to, int& count) override {
        count = BANKS;
        if (to >= 0 && to < BANKS && to != settings.bank) gFiles["LBR3"] = bankData(to), settings.bank = to, settings.save(settingsFile());
        return settings.bank;
    }
    // loadGame이 원본 폴더를 읽은 뒤에 부른다
    void loadSaves() {
        std::error_code ec;
        firstSaves = gFiles["LBR3"];
        for (auto& e : fs::directory_iterator(saveDir, ec)) {
            auto it = gFiles.find(e.path().filename().u8string());
            if (it == gFiles.end() || !e.is_regular_file()) continue;
            std::ifstream in(e.path(), std::ios::binary);
            std::vector<u8> d{std::istreambuf_iterator<char>(in), {}};
            if (d.size() >= it->second.size()) it->second = std::move(d);
        }
        // 마지막에 쓴 묶음. 비어 있으면 저장이 있는 묶음
        auto used = [&](int b) {
            const std::vector<u8> d = bankData(b);
            for (size_t i = 1; i < 10 && i < d.size(); i += 2)
                if (d[i]) return true;
            return false;
        };
        int now = std::min<int>(settings.bank, BANKS - 1);
        for (int b = 0; b < BANKS && !used(now); b++)
            if (used(b)) now = b;
        settings.bank = now, gFiles["LBR3"] = bankData(now);
    }

    // ── 진행 보존 ──
    fs::path stateFile() const { return saveDir / "resume.dat"; }
    void walking() override {
        const u64 t = SDL_GetTicks();
        if (t - taken < 100) return;
        taken = t;
        std::vector<u8> s = stateSave();
        {
            std::lock_guard<std::mutex> g(stateLock);
            if (s != state) state = std::move(s), unsaved = true;
        }
        // 앱이 뒤로 갈 때 쓰지만, 갑자기 죽는 때를 위해 맵이 바뀔 때와 1분마다도 쓴다
        const int here = v::opwt << 8 | v::progress;
        if (here != place || t - wrote > 60000) place = here, wrote = t, writeState();
    }
    void writeState() {
        std::lock_guard<std::mutex> g(stateLock);
        if (!unsaved) return;
        const fs::path tmp = saveDir / "resume.tmp";
        std::ofstream out(tmp, std::ios::binary);
        out.write(reinterpret_cast<const char*>(state.data()), std::streamsize(state.size()));
        out.close();
        std::error_code ec;
        if (out) fs::rename(tmp, stateFile(), ec), unsaved = bool(ec);
    }
    bool resume(std::vector<u8>& s) override {
        std::ifstream in(stateFile(), std::ios::binary);
        if (!in) return false;
        s.assign(std::istreambuf_iterator<char>(in), {});
        return true;
    }
    // 원본은 결말과 게임오버 화면에서 영원히 멈춘다. 여기서는 키를 누르면 제목으로 돌아간다
    void over(bool won) override {
        if (won) {
            std::lock_guard<std::mutex> g(stateLock);
            std::error_code ec;
            state.clear(), unsaved = false;
            fs::remove(stateFile(), ec);
        } else if (!keyReady()) return;
        keyFlush();
        throw Restart();
    }

    // ── 터치 ──
    u16 confirmKey() const { return v::keyss ? v::keyss : 0x3920; }
    u16 cancelKey() const { return v::nokey ? v::nokey : 0x011B; }
    // 고를 줄에서 조금 벗어나게 눌러도 그 줄로 친다. 줄이 아닌 곳이면 false
    bool snap(int& x, int& y) const {
        auto column = [&](int left, int top, int rows, int w) {
            if (rows <= 0 || w <= 0 || x < left - 20 || x >= left + w + 20 || y < top - 10 || y >= top + rows * 20 + 10) return false;
            return x = std::clamp(x, left, left + w - 1), y = std::clamp(y, top, top + rows * 20 - 1), true;
        };
        switch (now.kind) {
            case Waiting::List: case Waiting::Order: return column(now.x, now.y, now.rows, now.w) || (now.x2 > 0 && column(now.x2, now.y2, now.rows2, now.w2));
            case Waiting::Spells: return column(now.x, now.y, now.rows, now.w * 2);
            case Waiting::Bag:
                for (int c = 0; c < 3; c++)
                    if (column(now.x + c * 120, now.y, now.rows, now.w)) return true;
                return now.x2 > 0 && column(now.x2, now.y2, now.rows2, now.w2);
            case Waiting::Command: return x >= 190 && x < 490 && y >= 280 && y < 335;  // 아래 판의 명령 다섯
            default: return true;
        }
    }
    void tapPicture(float px, float py) {
        int x = std::clamp(int((px - picture.x) * SCREEN_W / picture.w), 0, SCREEN_W - 1), y = std::clamp(int((py - picture.y) * SCREEN_H / picture.h), 0, SCREEN_H - 1);
        if (now.kind == Waiting::Key) return press(confirmKey(), false);
        if (now.kind == Waiting::Target || (now.kind == Waiting::List && now.w == 0)) return void((tapped = true, tapX = x, tapY = y));
        if (!snap(x, y)) return;
        // 걸을 때 커서가 가운데를 벗어나면 그쪽으로 걸으므로 자리는 두고 단추만 누른다
        if (now.kind != Waiting::Walk && now.kind != Waiting::World) mx = x, my = y;
        clicked |= 1, clickedAt = SDL_GetTicks();
    }
    void finger(const SDL_TouchFingerEvent& f, float w, float h) {
        const float x = f.x * w, y = f.y * h;
        auto push = [&](u16 k, bool again) { press(k, again); };
        if (f.type == SDL_EVENT_FINGER_MOTION) {
            if (f.fingerID == padFinger) pad.touch(touch.direction(x, y, pad.direction()), push);
        } else if (f.type == SDL_EVENT_FINGER_DOWN) {
            const Touch::Hit on = touch.hit(x, y);
            touch.shown = true;
            if (on == Touch::NONE) return tapPicture(x, y);
            if (on == Touch::PAD) return padFinger = f.fingerID, pad.touch(touch.direction(x, y, 0), push);
            buttonFinger = f.fingerID, down = 1u << on;
            switch (on) {
                case Touch::CONFIRM: press(confirmKey(), false); break;
                case Touch::CANCEL: press(cancelKey(), false); break;
                case Touch::TALK: press(0x1474, false); break;
                case Touch::LOOK: press(0x2064, false); break;
                case Touch::SIDE: press(0x1C0D, false); break;
                case Touch::MENU: openMenu(); break;
                default: break;
            }
        } else {
            if (f.fingerID == padFinger) padFinger = 0, pad.touch(0, push);
            if (f.fingerID == buttonFinger) buttonFinger = 0, down = 0;
        }
    }
    void openMenu() {
#ifdef SDL_PLATFORM_ANDROID
        SDL_SendAndroidMessage(0x8000, 0);  // GameActivity.onUnhandledMessage
#else
        showPanel(true);
#endif
    }

    // 누르고 있어 되풀이되는 키는 게임이 앞의 것을 읽은 뒤에만 넣는다. 그러지 않으면 손을 떼도 계속 걷는다
    void press(u16 k, bool repeat) {
        if (k && (repeat ? keys.empty() : keys.size() < 15)) keys.push_back(k);  // 15: BIOS 버퍼 크기
    }
    void tick() {
        std::lock_guard<std::mutex> g(inputLock);
        const int fast = panel.open || (now.kind != Waiting::Walk && now.kind != Waiting::World) ? 2 : settings.walkSpeed();
        pad.tick([&](u16 k, bool again) { panel.open ? panelKey(k) : press(k, again); }, fast);
        // 키보드의 되풀이는 운영체제가 정해, 빨리 걸을 때는 따라오지 못한다
        if (fast > 2 && !panel.open && SDL_GetTicks() - arrowAt > 220) {
            const bool* on = SDL_GetKeyboardState(nullptr);
            for (SDL_Scancode s : {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT})
                if (on[s]) {
                    press(biosCode(s), true);
                    break;
                }
        }
    }
    u64 arrowAt = 0;
    void event(const SDL_Event& e, SDL_Window* window) {
        std::lock_guard<std::mutex> g(inputLock);
        const bool shut = !panel.open;
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && (e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK || e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK)) return showPanel(shut);
        pad.event(e, shut ? confirmKey() : u16(0x3920), shut ? cancelKey() : u16(0x011B), [&](u16 k, bool again) {
            shut ? press(k, again) : panelKey(k);
            touch.shown = false;
        });
        if (!shut) {
            if (e.type == SDL_EVENT_FINGER_DOWN) {
                int w = 1, h = 1;
                SDL_GetWindowSizeInPixels(window, &w, &h);
                panelTap(e.tfinger.x * w, e.tfinger.y * h);
            } else if (e.type == SDL_EVENT_KEY_DOWN) panelKey(biosCode(e.key.scancode));
            else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && !SDL_GetHintBoolean(SDL_HINT_MOUSE_TOUCH_EVENTS, false)) panelTap(e.button.x * density, e.button.y * density);
            else if (e.type == SDL_EVENT_QUIT) stop();
            return;
        }
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_F1) return showPanel(true);
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) arrowAt = SDL_GetTicks();
        switch (e.type) {
            case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION: case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: {
                int w = 1, h = 1;
                SDL_GetWindowSizeInPixels(window, &w, &h);
                finger(e.tfinger, float(w), float(h));
                break;
            }
            case SDL_EVENT_QUIT: stop(); break;
            case SDL_EVENT_KEY_DOWN:
                press(biosCode(e.key.scancode), e.key.repeat);
                if (e.key.scancode != SDL_SCANCODE_AC_BACK) touch.shown = false;
                break;
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                if (SDL_GetHintBoolean(SDL_HINT_MOUSE_TOUCH_EVENTS, false)) break;  // --touch
                const bool motion = e.type == SDL_EVENT_MOUSE_MOTION;
                const float x = (motion ? e.motion.x : e.button.x) * density, y = (motion ? e.motion.y : e.button.y) * density;
                mx = std::clamp(int((x - picture.x) * SCREEN_W / picture.w), 0, SCREEN_W - 1);
                my = std::clamp(int((y - picture.y) * SCREEN_H / picture.h), 0, SCREEN_H - 1);
                if (motion) break;
                const int bit = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    held |= bit, clicked |= bit, clickedAt = SDL_GetTicks();
                    if (now.kind == Waiting::Key) press(confirmKey(), false);
                }
                else held &= ~bit;
            }
        }
    }
};

std::atomic<App*> gApp{nullptr};
std::atomic<bool> gMuted{false};  // 다른 앱이 소리를 쓰는 중

void SDLCALL feed(void* user, SDL_AudioStream* stream, int need, int) {
    i16 b[1024];
    for (; need > 0; need -= int(sizeof b)) static_cast<Audio*>(user)->render(b, 1024), SDL_PutAudioStreamData(stream, b, sizeof b);
}

// 주사선. 원본의 한 줄마다 아래쪽을 어둡게 한다
void drawLines(SDL_Renderer* r, SDL_Texture*& t, const SDL_FRect& at) {
    float w = 0, h = 0;
    const int need = std::max(1, int(at.h));
    if (t) SDL_GetTextureSize(t, &w, &h);
    if (int(h) != need) {
        if (t) SDL_DestroyTexture(t);
        t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, need);
        if (!t) return;
        std::vector<u32> px(size_t(need), 0);
        // 화면의 픽셀이 한 줄에 둘이 안 되면 무늬가 어긋나 보이므로 두 줄을 하나로 친다
        const float rows = need >= SCREEN_H * 2 ? SCREEN_H : SCREEN_H / 2;
        for (int y = 0; y < need; y++) px[size_t(y)] = u32(110 * (.5f + .5f * std::cos((y + .5f) * rows / need * 2 * SDL_PI_F))) << 24;
        SDL_UpdateTexture(t, nullptr, px.data(), 4);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
    SDL_RenderTexture(r, t, nullptr, &at);
}

int run(int argc, char** argv) {
    std::string data, save;
    int stopAfter = 0, width = 1280, height = 960;
    std::string script, shots, pixelFont;
    bool touchTest = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (i + 1 < argc && a == "--data") data = argv[++i];
        else if (i + 1 < argc && a == "--save") save = argv[++i];
        else if (i + 1 < argc && a == "--stop-after") stopAfter = SDL_atoi(argv[++i]);  // 점검용(ms)
        else if (i + 1 < argc && a == "--script") script = argv[++i];  // 점검용: "ms:키" 를 공백으로 이은 것. shot은 --shots 폴더에 화면을 남긴다
        else if (i + 1 < argc && a == "--shots") shots = argv[++i];
        else if (i + 1 < argc && a == "--size") sscanf(argv[++i], "%dx%d", &width, &height);  // 점검용
        else if (i + 1 < argc && a == "--glyphs") pixelFont = argv[++i];  // 개인판에 넣는 저해상도 글꼴 (tools/pixelfont.py)
        else if (a == "--touch") touchTest = true;  // 점검용: 마우스를 손가락으로 친다
        else fatal("사용법: dks [--data 원본 폴더] [--save 저장 폴더]");
    }
    if (data.empty()) {
        const char* here = SDL_GetBasePath();
        for (std::string d : {std::string(here ? here : "") + "ELCID", std::string("ELCID"), std::string("private/ELCID")})
            if (data.empty() && fs::exists(fs::u8path(d) / "DKS.EXE")) data = d;
        if (data.empty()) fatal("원본 게임 폴더를 찾지 못했습니다.\n실행 파일 옆에 ELCID 폴더로 두거나 --data로 지정하세요.");
    }
    std::string error;
    if (!loadGame(data, error)) fatal("%s", error.c_str());
    M.startTime = u32(time(nullptr));

#ifdef SDL_PLATFORM_ANDROID
    pixelFont = "GLYPHS.BIN";  // 개인판 APK에만 있다
#endif
    if (!pixelFont.empty()) {
        size_t n = 0;
        if (void* p = SDL_LoadFile(pixelFont.c_str(), &n)) gGlyphs.assign(static_cast<u8*>(p), static_cast<u8*>(p) + n), SDL_free(p);
    }

    App app;
    if (save.empty()) {
        char* p = SDL_GetPrefPath(nullptr, "dks-port");
        if (!p) fatal("저장 폴더를 만들지 못했습니다: %s", SDL_GetError());
        save = p, SDL_free(p);
    }
    app.saveDir = fs::u8path(save);
    std::error_code ec;
    fs::create_directories(app.saveDir, ec);
    app.settings.load(app.settingsFile());
    app.loadSaves();
    app.audio = std::make_unique<Audio>();
    gHost = &app;
    gKeepHero = true;

    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    if (touchTest) SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // 뒤로 단추는 취소(Esc)

    if (!SDL_Init(SDL_INIT_VIDEO)) fatal("SDL: %s", SDL_GetError());
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);  // 없어도 게임은 한다
    SDL_Window* window;
    SDL_Renderer* renderer;
#ifdef SDL_PLATFORM_ANDROID
    const SDL_WindowFlags flags = SDL_WINDOW_FULLSCREEN | SDL_WINDOW_RESIZABLE;
#else
    const SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
#endif
    if (!SDL_CreateWindowAndRenderer("엘시드", width, height, flags, &window, &renderer)) fatal("창: %s", SDL_GetError());
    SDL_SetRenderVSync(renderer, 1);
    // 그림의 자리와 화면 단추의 자리를 창에 맞춘다
    auto layout = [&] {
        int w = 1, h = 1;
        SDL_GetRenderOutputSize(renderer, &w, &h);
        const float k = std::min(float(w) / SCREEN_W, float(h) / VIEW_H), d = SDL_GetWindowPixelDensity(window), dp = SDL_GetWindowDisplayScale(window);
        std::lock_guard<std::mutex> g(app.inputLock);
        app.density = d > 0 ? d : 1;
        app.picture = {(w - SCREEN_W * k) / 2, (h - VIEW_H * k) / 2, SCREEN_W * k, VIEW_H * k};
        app.touch.layout(app.picture, float(w), float(h), dp > 0 ? dp : 1);
    };
#ifdef SDL_PLATFORM_ANDROID
    app.touch.system = true, app.touch.shown = !SDL_HasGamepad();
#else
    app.touch.shown = touchTest;
#endif
    SDL_Texture *texture = nullptr, *front = nullptr, *lines = nullptr;
    Font letters;
    if (!letters.load(renderer)) fatal("글꼴 파일(NanumMyeongjo-ExtraBold.ttf)을 읽지 못했습니다");
    const std::vector<u32> codes = decodeUtf8(GLYPHS);
    std::vector<GlyphWatch::Mark> marks;
    bool covered = false;
    const std::vector<u8> font = gFiles["RPGTXT.FNT"];
    auto makeTexture = [&] {
        if (texture) SDL_DestroyTexture(texture);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
        if (front) SDL_DestroyTexture(front);
        front = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
        if (front) SDL_SetTextureBlendMode(front, SDL_BLENDMODE_BLEND);
        if (lines) SDL_DestroyTexture(lines), lines = nullptr;
        letters.free();
        app.touch.load(renderer, font);
        std::lock_guard<std::mutex> g(app.frameLock);
        app.fresh = true;
    };
    makeTexture();
    if (!texture) fatal("화면: %s", SDL_GetError());
    SDL_AudioStream*& stream = app.stream;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {  // 소리 장치가 없어도 게임은 한다
        const SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, Audio::RATE};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, app.audio.get());
        if (stream) SDL_SetAudioStreamGain(stream, gMuted ? 0.f : 1.f), SDL_ResumeAudioStreamDevice(stream);
    }

    SDL_AddEventWatch(App::watch, &app);
    gApp = &app;
    std::string failure;
    std::atomic<bool> done{false};
    std::thread game([&] {
        for (bool again = true; again;) {
            again = false;
            try {
                gameMain();
            } catch (Quit&) {
            } catch (Fatal& e) {
                failure = e.text;
            } catch (Restart&) {
                again = true;
                app.audio->songStop(), app.audio->voiceStop();
                if (!loadGame(data, failure)) break;
                app.loadSaves();
                M.startTime = u32(time(nullptr));
                app.due = SDL_GetTicksNS(), app.lastUs = M.us, app.due4 = 0, app.glyphs.clear();
            }
        }
        done = true;
    });
    while (!done) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.scancode == SDL_SCANCODE_F11) {
                SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
                continue;
            }
            if (e.type == SDL_EVENT_RENDER_DEVICE_RESET || e.type == SDL_EVENT_RENDER_TARGETS_RESET) makeTexture();
            app.event(e, window);
        }
        app.tick();
        if (stopAfter && SDL_GetTicks() > u64(stopAfter)) app.stop();
        {
            std::lock_guard<std::mutex> g(app.frameLock);
            if (app.fresh && texture) {
                SDL_UpdateTexture(texture, nullptr, app.frame.data(), SCREEN_W * 4), app.fresh = false;
                marks = app.marks, covered = app.covered;
                if (covered && front) SDL_UpdateTexture(front, nullptr, app.front.data(), SCREEN_W * 4);
            }
        }
        layout();
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        const SDL_FRect& at = app.picture;
        const int filter = app.settings[Settings::FILTER];
        for (SDL_Texture* t : {texture, front})
            if (t) SDL_SetTextureScaleMode(t, filter == 1 ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_PIXELART);
        if (texture) SDL_RenderTexture(renderer, texture, nullptr, &at);
        const float kx = at.w / SCREEN_W, ky = at.h / SCREEN_H;
        for (const auto& m : marks) {
            if (m.id < 0 || size_t(m.id) >= codes.size()) continue;
            auto put = [&](u32 c, int dx) { letters.cell(codes[size_t(m.id)], at.x + (m.x + dx) * kx, at.y + m.y * ky, m.center, m.top, m.bottom, kx, ky, {u8(c >> 16), u8(c >> 8), u8(c), 255}); };
            if (m.shadow) put(m.shadow, 1);
            put(m.color, 0);
        }
        if (covered && front) SDL_RenderTexture(renderer, front, nullptr, &at);
        if (filter == 2) drawLines(renderer, lines, at);
        {
            std::lock_guard<std::mutex> g(app.inputLock);
            app.touch.mode(app.now.kind);
            if (app.panel.open) {
                int w = 1, h = 1;
                SDL_GetRenderOutputSize(renderer, &w, &h);
                app.panel.draw(renderer, letters, app.settings, float(w), float(h));
            } else app.touch.draw(renderer, app.now.x >= 5, app.pad.direction(), app.down);
        }
        // 점검용 대본
        while (!script.empty()) {
            unsigned long long ms;
            char what[32];
            int used = 0;
            if (sscanf(script.c_str(), " %llu:%31s%n", &ms, what, &used) != 2) {
                script.clear();
                break;
            }
            if (SDL_GetTicks() < ms) break;
            script.erase(0, size_t(used));
            if (!strcmp(what, "shot")) {
                if (SDL_Surface* s = SDL_RenderReadPixels(renderer, nullptr)) SDL_SaveBMP(s, (shots + "/" + std::to_string(ms) + ".bmp").c_str()), SDL_DestroySurface(s);
                continue;
            }
            SDL_Event k{};
            k.type = SDL_EVENT_KEY_DOWN, k.key.scancode = SDL_GetScancodeFromName(what);
            SDL_PushEvent(&k);
        }
        if (!SDL_RenderPresent(renderer) || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) SDL_Delay(10);
    }
    game.join();
    gApp = nullptr;
    app.writeState();
    SDL_RemoveEventWatch(App::watch, &app);
    if (stream) SDL_DestroyAudioStream(stream), stream = nullptr;  // app.audio보다 먼저
    if (!failure.empty()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "엘시드", failure.c_str(), window);
    app.touch.free(), letters.free();
    SDL_DestroyTexture(lines), SDL_DestroyTexture(front), SDL_DestroyTexture(texture), SDL_DestroyRenderer(renderer), SDL_DestroyWindow(window);
    printf("%.1f초 동안 실행\n", double(M.us) / 1e6);
    return failure.empty() ? 0 : 3;
}
}  // namespace

#ifdef SDL_PLATFORM_ANDROID
#include <jni.h>
// GameActivity가 부른다
extern "C" JNIEXPORT void JNICALL Java_dev_dksport_elcid_GameActivity_nativeMute(JNIEnv*, jclass, jboolean on) {
    gMuted = on;
    if (App* a = gApp)
        if (a->stream) SDL_SetAudioStreamGain(a->stream, on ? 0.f : 1.f);
}
extern "C" JNIEXPORT void JNICALL Java_dev_dksport_elcid_GameActivity_nativeRestart(JNIEnv*, jclass) {
    if (App* a = gApp) a->restart = true;
}
extern "C" JNIEXPORT void JNICALL Java_dev_dksport_elcid_GameActivity_nativeSettings(JNIEnv*, jclass) {
    if (App* a = gApp) {
        std::lock_guard<std::mutex> g(a->inputLock);
        a->showPanel(true);
    }
}
#endif

int main(int argc, char** argv) {
    int code = 3;
    try {
        code = run(argc, argv);
    } catch (Fatal& e) {
        fprintf(stderr, "%s\n", e.text.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "엘시드", e.text.c_str(), nullptr);
    }
    SDL_Quit();
    return code;
}
