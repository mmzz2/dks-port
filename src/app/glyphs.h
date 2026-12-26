// 게임이 화면에 찍은 글자를 기억해, 지금 화면에 그대로 남아 있는 것을 고해상도 글꼴로 바꿔 그릴 수 있게 한다.
// 게임은 글자가 놓인 화면을 통째로 복사하고 덮고 되돌리므로 글자의 행방을 따라가지 않는다.
// 대신 찍은 자리의 픽셀이 찍은 직후와 같은지 그때그때 본다. 밀려 움직이는 글자는 찾지 못해 원본 모양으로 남는다
#pragma once
#include <algorithm>
#include <map>
#include <vector>

#include "../compat/machine.h"

class GlyphWatch {
public:
    struct Mark {
        int id, x, y;
        float center;        // 칸 안에서 글자의 가운데
        int top, bottom;     // 숫자의 위아래 끝. 숫자는 크기가 두 가지라 원본에 맞춘다. 다른 글자는 0
        u32 color, shadow;   // ARGB. shadow가 0이면 그림자가 없다
    };

    void clear() { cells.clear(); }

    void drawn(int id, int x, int y, const u16* rows, bool done) {
        if (x < 0 || y < 0 || x + W > SCREEN_W || y + H > SCREEN_H) return;
        const u8* v = M.vram + (M.activePage & 1) * PAGE_PIXELS;
        std::vector<Cell>& here = cells[y * SCREEN_W + x];
        if (!done) {
            grab(v, x, y, before);
            for (const Cell& c : here)  // 글자 위에 다시 찍는다. 바탕은 앞의 글자를 찍기 전의 것이다
                if (missing(c, v, 0) == 0) {
                    for (int i = 0; i < W * H; i++)
                        if (c.part[i]) before[i] = c.under[i];
                    break;
                }
            return;
        }
        Cell c;
        c.id = id, c.x = x, c.y = y, c.stamp = ++count;
        memcpy(c.under, before, sizeof before);
        grab(v, x, y, c.after);
        int left = 16, right = -1, top = H, bottom = 0, shade = -1, plain = 0;
        for (int i = 0; i < W * H; i++) {
            const int col = i % W, row = i / W;
            c.part[i] = col < 16 && rows[row] >> (15 - col) & 1 ? 1 : 0;
            if (c.part[i]) left = std::min(left, col), right = std::max(right, col), top = std::min(top, row), bottom = std::max(bottom, row + 1), c.ink++, c.color = c.after[i];
        }
        if (!c.ink) return;
        c.center = id < 33 ? (left + right + 1) / 2.f : 7.5f;  // 숫자와 기호는 칸의 왼쪽에 몰려 있다
        if (id >= 14 && id < 24) c.top = top, c.bottom = bottom;
        // 그림자는 한 픽셀 오른쪽에 찍힌다
        for (int i = 1; i < W * H; i++)
            if (i % W && c.part[i - 1] == 1 && !c.part[i]) {
                if (shade < 0) shade = c.after[i];
                plain += c.after[i] == before[i];
                if (c.after[i] != shade) shade = 256;
            }
        if (shade >= 0 && shade < 256) {
            int edge = 0;
            for (int i = 1; i < W * H; i++) edge += i % W && c.part[i - 1] == 1 && !c.part[i];
            if (plain < edge) {
                c.shadow = shade;
                for (int i = W * H - 1; i > 0; i--)
                    if (i % W && c.part[i - 1] == 1 && !c.part[i]) c.part[i] = 2;
            }
        }
        here.erase(std::remove_if(here.begin(), here.end(), [&](const Cell& o) { return o.id == c.id && o.color == c.color; }), here.end());
        if (here.size() >= 4) here.erase(here.begin());
        here.push_back(c);
        if (count % 1024 == 0) prune();
    }

    // page에 남아 있는 글자를 찾는다. frame에서는 글자를 지워 바탕만 남기고, 글자를 덮은 것(커서 따위)은 front에 따로 담는다
    void find(const u8* page, const u32* colors, u32* frame, std::vector<u32>& front, std::vector<Mark>& marks, bool& covered) {
        marks.clear(), shown.clear(), covered = false;
        for (auto& [at, here] : cells) {
            const Cell* best = nullptr;
            int least = 0;
            for (const Cell& c : here) {
                const int n = missing(c, page, c.ink / 4);
                if (n * 4 > c.ink) continue;
                if (blurred(c, page)) continue;
                if (!best || n <= least) best = &c, least = n;
            }
            if (best) shown.push_back({best, least});
        }
        std::sort(shown.begin(), shown.end(), [](auto& a, auto& b) { return a.first->stamp < b.first->stamp; });
        claimed.assign(SCREEN_W * SCREEN_H, 0);
        for (const auto& s : shown) {
            const Cell* c = s.first;
            each(*c, [&](int i, int at) { if (c->part[i] && page[at] == c->after[i]) claimed[at] = 1, frame[at] = colors[c->under[i]]; });
        }
        for (const auto& s : shown) {
            const Cell* c = s.first;
            marks.push_back({c->id, c->x, c->y, c->center, c->top, c->bottom, colors[c->color], c->shadow < 0 ? 0 : colors[c->shadow]});
            if (!s.second) continue;
            if (!covered) front.assign(SCREEN_W * SCREEN_H, 0), covered = true;
            each(*c, [&](int i, int at) { if (page[at] != c->after[i] && !claimed[at]) front[at] = colors[page[at]]; });
        }
    }

private:
    static constexpr int W = 17, H = 15;
    struct Cell {
        int id = 0, x = 0, y = 0, ink = 0, color = 0, shadow = -1, top = 0, bottom = 0;
        float center = 0;
        u64 stamp = 0;
        u8 part[W * H] = {}, under[W * H] = {}, after[W * H] = {};  // part: 1 글자, 2 그림자
    };
    static void grab(const u8* v, int x, int y, u8* to) {
        for (int r = 0; r < H; r++) memcpy(to + r * W, v + (y + r) * SCREEN_W + x, W);
    }
    template <class F>
    static void each(const Cell& c, F f) {
        for (int i = 0; i < W * H; i++) f(i, (c.y + i / W) * SCREEN_W + c.x + i % W);
    }
    // 글자의 픽셀 가운데 색이 달라진 수. most를 넘으면 그만 센다
    static int missing(const Cell& c, const u8* page, int most) {
        int n = 0;
        for (int i = 0; i < W * H && n <= most; i++) n += c.part[i] == 1 && page[(c.y + i / W) * SCREEN_W + c.x + i % W] != c.color;
        return n;
    }
    // 획 둘레가 글자색으로 바뀌었는지. 글자가 지워지고 그 자리에 글자색과 같은 바닥(사막 따위)이 드러나면 획의 픽셀만으로는 구별되지 않는다
    static bool blurred(const Cell& c, const u8* page) {
        int rim = 0, same = 0;
        for (int i = 0; i < W * H; i++) {
            if (c.part[i] == 1 || c.after[i] == c.color) continue;
            const int col = i % W, row = i / W;
            if (!((col && c.part[i - 1] == 1) || (col < W - 1 && c.part[i + 1] == 1) || (row && c.part[i - W] == 1) || (row < H - 1 && c.part[i + W] == 1))) continue;
            rim++, same += page[(c.y + row) * SCREEN_W + c.x + col] == c.color;
        }
        return same * 4 > rim;
    }
    // 두 페이지 어디에도 없는 오래된 것을 버린다
    void prune() {
        for (auto it = cells.begin(); it != cells.end();) {
            auto& here = it->second;
            here.erase(std::remove_if(here.begin(), here.end(), [&](const Cell& c) {
                return c.stamp + 1024 < count && missing(c, M.vram, 0) && missing(c, M.vram + PAGE_PIXELS, 0);
            }), here.end());
            it = here.empty() ? cells.erase(it) : std::next(it);
        }
    }

    std::map<int, std::vector<Cell>> cells;
    std::vector<std::pair<const Cell*, int>> shown;
    std::vector<u8> claimed;
    u8 before[W * H] = {};
    u64 count = 0;
};
