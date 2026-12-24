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
#include "gamepad.h"

namespace fs = std::filesystem;

namespace {
constexpr u64 MS = 1000000;
constexpr u64 REFRESH = 14286000;  // 원본 화면의 주사 주기 (70Hz)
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

struct App : Host {
    std::atomic<bool> quit{false}, paused{false};
    std::mutex pauseLock;
    std::condition_variable pauseEnd;
    SDL_AudioStream* stream = nullptr;
    std::unique_ptr<Audio> audio;
    fs::path saveDir;

    // 화면. 게임 스레드가 보이는 페이지를 색까지 입혀 복사해 둔다
    std::mutex frameLock;
    std::vector<u32> frame = std::vector<u32>(SCREEN_W * SCREEN_H);
    bool fresh = false;

    std::mutex inputLock;
    std::deque<u16> keys;
    Gamepad pad;
    int mx = 320, my = 175, held = 0, clicked = 0;  // clicked: 게임이 읽기 전에 뗀 단추도 한 번은 전한다

    // 게임 스레드만 쓴다
    u64 base = SDL_GetTicksNS(), copied = 0, flipped = 0;

    // 게임 스레드가 자주 지나는 곳. 앱이 뒤로 가 있으면 여기서 멈춘다
    void checkpoint() {
        if (paused) {
            std::unique_lock<std::mutex> g(pauseLock);
            pauseEnd.wait(g, [&] { return !paused || quit; });
        }
        if (quit) throw Quit();
    }
    void setPaused(bool on) {
        {
            std::lock_guard<std::mutex> g(pauseLock);
            paused = on;
        }
        pauseEnd.notify_all();
        if (stream) on ? SDL_PauseAudioStreamDevice(stream) : SDL_ResumeAudioStreamDevice(stream);
        std::lock_guard<std::mutex> g(inputLock);
        keys.clear(), held = clicked = 0, pad.release();
    }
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
        fresh = true;
    }
    // 가상 시계 M.us가 실제 시계를 앞서지 않게 기다린다. 많이 밀렸으면 따라잡으려 하지 않는다
    void sync() {
        checkpoint();
        u64 now = SDL_GetTicksNS(), due = base + M.us * 1000;
        if (now - copied >= 8 * MS || (due > now && due - now >= 4 * MS)) copyFrame(), now = SDL_GetTicksNS();
        if (now > due + 50 * MS) base += now - due;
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
        const u64 now = SDL_GetTicksNS(), next = flipped + REFRESH;
        if (now < next) {
            SDL_DelayPrecise(next - now);
            base += next - now;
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
    void keyFlush() override { std::lock_guard<std::mutex> g(inputLock); keys.clear(); }
    bool mouse(i16& x, i16& y, i16& b) override {
        std::lock_guard<std::mutex> g(inputLock);
        x = i16(mx), y = i16(my), b = i16(held | clicked), clicked = 0;
        return true;
    }
    // 게임이 커서를 옮길 때 실제 마우스는 건드리지 않는다. 다음에 마우스를 움직이면 그 자리로 온다
    void mouseMove(i16 x, i16 y) override { std::lock_guard<std::mutex> g(inputLock); mx = x, my = y; }

    void song(const u8* p, int loops) override { audio->song(p, loops); }
    void songStop() override { audio->songStop(); }
    void songVolume(int v) override { audio->songVolume(v); }
    void voice(const u8* p) override { audio->voice(p); }
    void voiceStop() override { audio->voiceStop(); }

    // 원본 폴더는 건드리지 않고 저장 폴더에 쓴다
    void fileWritten(const std::string& name) override {
        const auto& d = gFiles[name];
        const fs::path to = saveDir / name, tmp = saveDir / (name + ".tmp");
        std::ofstream out(tmp, std::ios::binary);
        out.write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size()));
        out.close();
        std::error_code ec;
        if (out) fs::rename(tmp, to, ec);
        if (!out || ec) fatal("저장하지 못했습니다: %s", to.u8string().c_str());
    }
    void loadSaves() {
        std::error_code ec;
        for (auto& e : fs::directory_iterator(saveDir, ec)) {
            auto it = gFiles.find(e.path().filename().u8string());
            if (it == gFiles.end() || !e.is_regular_file()) continue;
            std::ifstream in(e.path(), std::ios::binary);
            std::vector<u8> d{std::istreambuf_iterator<char>(in), {}};
            if (d.size() >= it->second.size()) it->second = std::move(d);
        }
    }

    // 누르고 있어 되풀이되는 키는 게임이 앞의 것을 읽은 뒤에만 넣는다. 그러지 않으면 손을 떼도 계속 걷는다
    void press(u16 k, bool repeat) {
        if (k && (repeat ? keys.empty() : keys.size() < 15)) keys.push_back(k);  // 15: BIOS 버퍼 크기
    }
    void tick() {
        std::lock_guard<std::mutex> g(inputLock);
        pad.tick([&](u16 k, bool again) { press(k, again); });
    }
    void event(const SDL_Event& e, SDL_Renderer* r) {
        std::lock_guard<std::mutex> g(inputLock);
        pad.event(e, v::keyss ? v::keyss : 0x3920, v::nokey ? v::nokey : 0x011B, [&](u16 k, bool again) { press(k, again); });
        switch (e.type) {
            case SDL_EVENT_QUIT: stop(); break;
            case SDL_EVENT_KEY_DOWN:
                press(biosCode(e.key.scancode), e.key.repeat);
                break;
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                SDL_Event c = e;
                SDL_ConvertEventToRenderCoordinates(r, &c);
                const bool motion = e.type == SDL_EVENT_MOUSE_MOTION;
                const float x = motion ? c.motion.x : c.button.x, y = motion ? c.motion.y : c.button.y;
                mx = std::clamp(int(x), 0, SCREEN_W - 1), my = std::clamp(int(y * SCREEN_H / VIEW_H), 0, SCREEN_H - 1);
                if (motion) break;
                const int bit = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 0;
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) held |= bit, clicked |= bit;
                else held &= ~bit;
            }
        }
    }
};

void SDLCALL feed(void* user, SDL_AudioStream* stream, int need, int) {
    i16 b[1024];
    for (; need > 0; need -= int(sizeof b)) static_cast<Audio*>(user)->render(b, 1024), SDL_PutAudioStreamData(stream, b, sizeof b);
}

int run(int argc, char** argv) {
    std::string data, save;
    int stopAfter = 0;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (i + 1 < argc && a == "--data") data = argv[++i];
        else if (i + 1 < argc && a == "--save") save = argv[++i];
        else if (i + 1 < argc && a == "--stop-after") stopAfter = SDL_atoi(argv[++i]);  // 점검용(ms)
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

    App app;
    if (save.empty()) {
        char* p = SDL_GetPrefPath(nullptr, "dks-port");
        if (!p) fatal("저장 폴더를 만들지 못했습니다: %s", SDL_GetError());
        save = p, SDL_free(p);
    }
    app.saveDir = fs::u8path(save);
    std::error_code ec;
    fs::create_directories(app.saveDir, ec);
    app.loadSaves();
    app.audio = std::make_unique<Audio>();
    gHost = &app;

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
    if (!SDL_CreateWindowAndRenderer("엘시드", 1280, 960, flags, &window, &renderer)) fatal("창: %s", SDL_GetError());
    SDL_SetRenderVSync(renderer, 1);
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, VIEW_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_Texture* texture = nullptr;
    auto makeTexture = [&] {
        if (texture) SDL_DestroyTexture(texture);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
        if (texture) SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
        std::lock_guard<std::mutex> g(app.frameLock);
        app.fresh = true;
    };
    makeTexture();
    if (!texture) fatal("화면: %s", SDL_GetError());
    SDL_AudioStream*& stream = app.stream;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {  // 소리 장치가 없어도 게임은 한다
        const SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, Audio::RATE};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, app.audio.get());
        if (stream) SDL_ResumeAudioStreamDevice(stream);
    }

    SDL_AddEventWatch(App::watch, &app);
    std::string failure;
    std::atomic<bool> done{false};
    std::thread game([&] {
        try {
            gameMain();
        } catch (Quit&) {
        } catch (Fatal& e) {
            failure = e.text;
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
            app.event(e, renderer);
        }
        app.tick();
        if (stopAfter && SDL_GetTicks() > u64(stopAfter)) app.stop();
        {
            std::lock_guard<std::mutex> g(app.frameLock);
            if (app.fresh && texture) SDL_UpdateTexture(texture, nullptr, app.frame.data(), SCREEN_W * 4), app.fresh = false;
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        if (texture) SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        if (!SDL_RenderPresent(renderer) || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) SDL_Delay(10);
    }
    game.join();
    SDL_RemoveEventWatch(App::watch, &app);
    if (stream) SDL_DestroyAudioStream(stream), stream = nullptr;  // app.audio보다 먼저
    if (!failure.empty()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "엘시드", failure.c_str(), window);
    SDL_DestroyTexture(texture), SDL_DestroyRenderer(renderer), SDL_DestroyWindow(window);
    printf("%.1f초 동안 실행\n", double(M.us) / 1e6);
    return failure.empty() ? 0 : 3;
}
}  // namespace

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
