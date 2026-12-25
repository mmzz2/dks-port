// 화면에 그리는 방향패드와 단추. 게임이 지금 기다리는 입력(Waiting)에 따라 보일 것을 바꾼다
#pragma once
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "../game/game.h"

class Touch {
public:
    enum Hit { NONE, PAD, CONFIRM, CANCEL, TALK, LOOK, SIDE, MENU };
    bool shown = false;
    bool system = false;  // 앱 메뉴 단추(≡)를 둘지

    // picture: w×h 화면에서 게임이 그려지는 자리, dp: 1dp의 픽셀 수. 카메라 구멍은 짧은 변의 가운데나 모서리에 있어 아래쪽 단추와 겹치지 않는다
    void layout(const SDL_FRect& picture, float w, float h, float dp) {
        const float margin = picture.x;
        // 여백에 들어가면 여백에, 모자라면 그림에 걸친다
        const float size = std::clamp(std::max(margin * .9f, 132 * dp), 0.f, std::min(176 * dp, h * .5f));
        narrow = margin < size * .7f;
        padR = size / 2;
        const float side = std::max(margin / 2, padR + 10 * dp), low = h - padR - 24 * dp;
        padX = side, padY = low;
        faceX = w - side, faceY = low;
        faceR = padR * .37f, faceD = padR - faceR * .8f;
        menuR = 18 * dp, menuX = margin > menuR * 3 ? margin / 2 : menuR + 10 * dp, menuY = menuR + 14 * dp;
    }
    // 그림에 걸치면서 직접 눌러 고르는 화면에서는 가리지 않게 취소만 남긴다
    void mode(Waiting::Kind k) { kind = k; }

    Hit hit(float x, float y) const {
        if (!shown) return NONE;
        if (system && near(x, y, menuX, menuY, menuR * 1.35f)) return MENU;
        if (!small() && near(x, y, padX, padY, padR * 1.2f)) return PAD;
        Hit best = NONE;
        float dist = faceR * 1.3f;
        for (Hit h : {CONFIRM, CANCEL, TALK, LOOK, SIDE}) {
            float bx, by;
            if (!place(h, bx, by)) continue;
            const float d = std::hypot(x - bx, y - by);
            if (d < dist) best = h, dist = d;
        }
        return best;
    }
    // 방향패드에서 손가락이 가리키는 쪽. 1 위, 2 아래, 4 왼쪽, 8 오른쪽
    int direction(float x, float y, int now) const {
        const float dx = x - padX, dy = y - padY, ax = std::fabs(dx), ay = std::fabs(dy);
        if (std::max(ax, ay) < padR * .2f) return 0;
        const bool wasX = now & 12, wasY = now & 3;  // 45도 근처에서 떨리지 않게
        const bool useX = ax * (wasX ? 1.2f : 1.f) > ay * (wasY ? 1.2f : 1.f);
        return useX ? (dx < 0 ? 4 : 8) : (dy < 0 ? 1 : 2);
    }

    // font: 원본 글꼴 파일(16×15, 글자당 30바이트)
    void load(SDL_Renderer* r, const std::vector<u8>& font) {
        free();
        const int n = 128;
        std::vector<u32> px(n * n);
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                const float d = std::hypot(x - n / 2 + .5f, y - n / 2 + .5f), edge = n / 2 - 1.f;
                const float in = std::clamp(edge - d, 0.f, 1.f), rim = std::clamp(d - edge + 5, 0.f, 1.f);
                px[y * n + x] = u32(255 * in * (.45f + .55f * rim)) << 24 | 0xFFFFFF;
            }
        disc = texture(r, px, n, n, SDL_SCALEMODE_LINEAR);
        static const struct { Label label; i16 a, b; } words[] = {{L_OK, 367, 56}, {L_NO, 368, 222}, {L_TALK, 111, 69}, {L_LOOK, 137, 134}, {L_MENU, 592, 666}, {L_FOE, 245, -1}, {L_ALLY, 54, 383}};
        for (auto& w : words) {
            std::vector<u32> t(32 * 15);
            int cols = w.b < 0 ? 16 : 32;
            for (int k = 0; k < cols / 16; k++) {
                const size_t at = size_t(k ? w.b : w.a) * 30;
                if (at + 30 > font.size()) continue;
                for (int y = 0; y < 15; y++)
                    for (int x = 0; x < 16; x++)
                        if (font[at + y * 2 + x / 8] >> (7 - x % 8) & 1) t[y * cols + k * 16 + x] = 0xFFFFFFFF;
            }
            text[w.label] = texture(r, t, cols, 15, SDL_SCALEMODE_PIXELART);
        }
    }
    void free() {
        if (disc) SDL_DestroyTexture(disc), disc = nullptr;
        for (auto& t : text)
            if (t) SDL_DestroyTexture(t), t = nullptr;
    }
    // foe: 전투에서 고르고 있는 쪽이 적인가. dir, down: 지금 누르고 있는 방향과 단추
    void draw(SDL_Renderer* r, bool foe, int dir, u32 down) {
        if (!shown || !disc) return;
        if (system) {
            circle(r, menuX, menuY, menuR, down >> MENU & 1);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 200);
            for (int i = -1; i < 2; i++) {
                const SDL_FRect bar = {menuX - menuR * .45f, menuY + i * menuR * .32f - menuR * .06f, menuR * .9f, menuR * .12f};
                SDL_RenderFillRect(r, &bar);
            }
        }
        if (!small()) {
            circle(r, padX, padY, padR, false);
            for (int k = 0; k < 4; k++) {
                static const int ux[4] = {0, 0, -1, 1}, uy[4] = {-1, 1, 0, 0};
                const float cx = padX + ux[k] * padR * .8f, cy = padY + uy[k] * padR * .8f, s = padR * .22f;
                const SDL_FColor c = {1, 1, 1, dir >> k & 1 ? 1.f : .55f};
                const SDL_Vertex v[3] = {{{cx, cy}, c, {}}, {{cx - ux[k] * s * 1.2f - uy[k] * s, cy - uy[k] * s * 1.2f - ux[k] * s}, c, {}},
                                         {{cx - ux[k] * s * 1.2f + uy[k] * s, cy - uy[k] * s * 1.2f + ux[k] * s}, c, {}}};
                SDL_RenderGeometry(r, nullptr, v, 3, nullptr, 0);
            }
        }
        for (Hit h : {CONFIRM, CANCEL, TALK, LOOK, SIDE}) {
            float x, y;
            if (!place(h, x, y)) continue;
            circle(r, x, y, faceR, down >> h & 1);
            const Label l = h == CONFIRM ? (walking() ? L_MENU : L_OK) : h == CANCEL ? L_NO : h == TALK ? L_TALK : h == LOOK ? L_LOOK : foe ? L_ALLY : L_FOE;
            float w, t;
            if (!text[l] || !SDL_GetTextureSize(text[l], &w, &t)) continue;
            const float k = faceR * 1.25f / 32;
            const SDL_FRect to = {x - w * k / 2, y - t * k / 2, w * k, t * k};
            SDL_SetTextureAlphaMod(text[l], 230);
            SDL_RenderTexture(r, text[l], nullptr, &to);
        }
    }

private:
    enum Label { L_OK, L_NO, L_TALK, L_LOOK, L_MENU, L_FOE, L_ALLY, LABELS };
    static bool near(float x, float y, float cx, float cy, float r) { return std::hypot(x - cx, y - cy) < r; }
    bool walking() const { return kind == Waiting::Walk || kind == Waiting::World; }
    bool small() const { return narrow && !walking() && kind != Waiting::Target; }
    // 게임패드와 같은 자리: 아래 확인, 오른쪽 취소, 왼쪽 말 걸기, 위 살펴보기
    bool place(Hit h, float& x, float& y) const {
        x = faceX, y = faceY;
        if (small()) {
            const bool list = kind == Waiting::List || kind == Waiting::Bag || kind == Waiting::Spells || kind == Waiting::Command || kind == Waiting::Order;
            return x += faceD, y += faceD, h == CANCEL && list;
        }
        switch (h) {
            case CONFIRM: y += faceD; return true;
            case CANCEL: x += faceD; return !walking();
            case TALK: x -= faceD; return walking();
            case LOOK: y -= faceD; return walking();
            case SIDE: x -= faceD; return kind == Waiting::Target;
            default: return false;
        }
    }
    static SDL_Texture* texture(SDL_Renderer* r, const std::vector<u32>& px, int w, int h, SDL_ScaleMode mode) {
        SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
        if (!t) return nullptr;
        SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(t, mode);
        return t;
    }
    void circle(SDL_Renderer* r, float x, float y, float rad, bool on) {
        const SDL_FRect to = {x - rad, y - rad, rad * 2, rad * 2};
        SDL_SetTextureColorMod(disc, on ? 130 : 70, on ? 150 : 80, on ? 200 : 110);
        SDL_SetTextureAlphaMod(disc, narrow ? 150 : 210);
        SDL_RenderTexture(r, disc, nullptr, &to);
    }

    Waiting::Kind kind = Waiting::None;
    bool narrow = false;
    float padX = 0, padY = 0, padR = 1, faceX = 0, faceY = 0, faceR = 1, faceD = 1, menuX = 0, menuY = 0, menuR = 1;
    SDL_Texture *disc = nullptr, *text[LABELS] = {};
};
