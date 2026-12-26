// 편의 기능과 치트의 값, 그것을 고치는 화면. 값은 저장 폴더의 settings.txt에 남긴다
#pragma once
#include <SDL3/SDL.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "../game/game.h"
#include "font.h"

struct Settings {
    enum Item { FONT, FILTER, WALK, BATTLE, STORY, UNHURT, MANA, EXP, GOLD, HIT, FEWER, ITEMS };
    struct Info {
        const char *key, *label;
        std::vector<const char*> choices;
        int first;
    };
    static const std::vector<Info>& info() {
        static const std::vector<const char*> onOff = {"끔", "켬"};
        static const std::vector<Info> list = {
            {"font", "고해상도 글꼴", onOff, 1},
            {"filter", "화면", {"선명하게", "부드럽게", "주사선"}, 0},
            {"walk", "걷는 속도", {"1배", "2배", "3배"}, 0},
            {"battle", "전투 속도", {"1배", "2배", "4배"}, 0},
            {"story", "이야기 속도", {"1배", "1.5배", "2배"}, 0},
            {"unhurt", "무적", onOff, 0},
            {"mana", "마력 소모 없음", onOff, 0},
            {"exp", "경험치 10배", onOff, 0},
            {"gold", "돈 10배", onOff, 0},
            {"hit", "주는 피해 10배", onOff, 0},
            {"fewer", "적 만나는 빈도", {"그대로", "1/2", "1/4"}, 0},
        };
        return list;
    }
    // 저해상도 글꼴이 들어 있는 판(개인판)에서는 글꼴 항목이 고해상도 대신 그것을 켜고 끈다
    static const char* label(int i) { return i == FONT && !gGlyphs.empty() ? "둥근모 글꼴" : info()[size_t(i)].label; }
    bool sharpFont() const { return value[FONT] == 1 && gGlyphs.empty(); }

    std::atomic<int> value[ITEMS];
    std::atomic<int> bank{0};  // 마지막에 쓴 저장 묶음

    Settings() {
        for (int i = 0; i < ITEMS; i++) value[i] = info()[i].first;
    }
    int operator[](Item i) const { return value[i]; }
    // 게임 시계를 몇 배로 돌릴지. ×2한 정수
    int walkSpeed() const { return (value[WALK] + 1) * 2; }
    int battleSpeed() const { return 2 << value[BATTLE]; }
    int storySpeed() const { return value[STORY] + 2; }

    void apply() const {
        gNewGlyphs = value[FONT] == 1;
        gCheat.unhurt = value[UNHURT] == 1, gCheat.freeMagic = value[MANA] == 1, gCheat.exp10 = value[EXP] == 1;
        gCheat.gold10 = value[GOLD] == 1, gCheat.hit10 = value[HIT] == 1, gCheat.fewer = 1 << value[FEWER];
    }
    void load(const std::filesystem::path& file) {
        std::ifstream in(file);
        std::string key;
        for (int n; in >> key >> n;) {
            if (key == "bank" && n >= 0) bank = n;
            for (int i = 0; i < ITEMS; i++)
                if (key == info()[i].key && n >= 0 && n < int(info()[i].choices.size())) value[i] = n;
        }
        apply();
    }
    void save(const std::filesystem::path& file) const {
        std::ofstream out(file);
        for (int i = 0; i < ITEMS; i++) out << info()[i].key << ' ' << value[i] << '\n';
        out << "bank " << bank << '\n';
    }
};

// 설정 화면. 왼쪽에 편의 기능, 오른쪽에 치트. 열려 있는 동안 게임은 멈춘다
class Panel {
public:
    std::atomic<bool> open{false};

    // 고친 것이 있으면 true
    bool key(u16 k, Settings& s) {
        if (k == 0x4800) move(-1);
        else if (k == 0x5000) move(1);
        else if (k == 0x4B00 || k == 0x4D00) {
            const int d = k == 0x4D00 ? 1 : -1;
            if (now < Settings::ITEMS && wide(now) == 2) return turn(s, now, 1);  // 켬과 끔은 어느 쪽이든 바꾼다
            if (now < Settings::ITEMS) return turn(s, now, d);
        } else if (k == 0x3920 || k == 0x1C0D) {
            if (now == Settings::ITEMS) open = false;
            else return turn(s, now, 1);
        } else if (k == 0x011B || k == 0x3B00) open = false;
        else if (k == 0x0F09) now = now < Settings::UNHURT ? int(Settings::UNHURT) : now < Settings::ITEMS ? int(Settings::ITEMS) : 0;
        return false;
    }
    bool tap(float x, float y, Settings& s) {
        for (int i = 0; i <= Settings::ITEMS; i++) {
            const SDL_FPoint p = {x, y};
            if (!SDL_PointInRectFloat(&p, &rows[i])) continue;
            now = i;
            if (i == Settings::ITEMS) open = false;
            else return turn(s, i, 1);
        }
        return false;
    }
    void draw(SDL_Renderer* r, Font& font, const Settings& s, float w, float h) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        fill(r, {0, 0, w, h}, {0, 0, 0, 190});
        const float line = std::min(h / 9.2f, w / 14.f), pad = line * .35f, colW = line * 6.1f, width = colW * 2 + pad * 3, height = line * 8.4f;
        const float left = (w - width) / 2, top = (h - height) / 2;
        fill(r, {left, top, width, height}, {24, 26, 40, 250});
        const SDL_Color title = {255, 214, 120, 255}, dim = {150, 156, 180, 255}, white = {240, 240, 245, 255};
        font.text("편의 기능", left + pad * 2, top + line * .75f, line * .46f, title);
        font.text("치트", left + pad * 3 + colW, top + line * .75f, line * .46f, title);
        for (int i = 0; i < Settings::ITEMS; i++) {
            const bool cheat = i >= Settings::UNHURT;
            const int row = cheat ? i - Settings::UNHURT : i, v = s.value[i];
            SDL_FRect& at = rows[i] = {left + pad + (cheat ? colW + pad : 0), top + line * (1.25f + row), colW, line * .92f};
            fill(r, at, i == now ? SDL_Color{66, 74, 118, 255} : SDL_Color{38, 41, 62, 255});
            const float mid = at.y + at.h / 2;
            font.text(Settings::label(i), at.x + pad, mid, line * .4f, white);
            const bool on = v != 0 || (wide(i) > 2 && i != Settings::FILTER);
            font.text(Settings::info()[i].choices[size_t(v)], at.x + at.w - pad, mid, line * .4f, on && v ? title : dim, 1);
        }
        SDL_FRect& at = rows[Settings::ITEMS] = {left + width / 2 - line * 1.6f, top + line * 7.38f, line * 3.2f, line * .86f};
        fill(r, at, now == Settings::ITEMS ? SDL_Color{66, 74, 118, 255} : SDL_Color{38, 41, 62, 255});
        font.text("닫기", at.x + at.w / 2, at.y + at.h / 2, line * .42f, white, 0);
    }

private:
    static int wide(int i) { return int(Settings::info()[i].choices.size()); }
    void move(int d) { now = (now + d + Settings::ITEMS + 1) % (Settings::ITEMS + 1); }
    static bool turn(Settings& s, int i, int d) {
        s.value[i] = (s.value[i] + d + wide(i)) % wide(i);
        s.apply();
        return true;
    }
    static void fill(SDL_Renderer* r, const SDL_FRect& at, SDL_Color c) {
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_RenderFillRect(r, &at);
    }
    int now = 0;
    SDL_FRect rows[Settings::ITEMS + 1] = {};
};
