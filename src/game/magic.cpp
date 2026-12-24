// 마법 연출. 그림과 마스크는 mohg/mohk의 번호로 가리킨다: 0~1 터짐, 2~4 기 모으기, 5~6 마법 본체, 7 바닥 무늬
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "game.h"

static void put(i16 x, i16 y, int id, i16 flip = 0) { p_imag(x, y, v::mohg[id], v::mohk[id], flip); }

// 마법 한 번의 연출을 고른다. kind가 방식, all이 1이면 상대 전체가 대상이다
void airs(i8 who, i8 target, i8 kind, i8 all, i8 style, i8 p6, i8 p7, i8 p8, i8 ground, u8 speed, i8 tint, u8* save, i16 voice1, i16 voice2) {
    if (kind == 0) return;
    const int id = 5;
    const i16 ms = u8(speed / u16(v::sdaly));
    int side = target < 5 ? 1 : 0, front = 0;  // side: 0 적을 향해 왼쪽으로, 1 아군을 향해 오른쪽으로
    const Point from = v::fitxy[who], to = v::fitxy[target];
    const int fromW = rd16(v::ftr[who]) + 1, toW = rd16(v::ftr[target]) + 1, fromH = v::ftr[who][2] + 1, toH = v::ftr[target][2] + 1;
    const int w = rd16(v::mohg[id]), h = v::mohg[id][2];
    i16 x1 = i16(fromW / 2 + from.x), y1 = i16(fromH / 2 + from.y), x2 = i16(toW / 2 + to.x), y2 = i16(toH / 2 + to.y);
    i16 gx = 0, gy = 0;  // 바닥 무늬의 자리
    if (ground > 0) {
        vocpop(voice1);
        const int gw = rd16(v::mohg[7]) + 1, gh = v::mohg[7][2] + 1;
        if (ground == 1) {
            gx = i16(who < 5 ? from.x - gw / 2 : fromW + from.x + gw / 2);
            gy = i16((y1 & 0xFF) - gh / 2);
        } else if (ground == 5) ditsin(0, 20, 200, tint);
        else if (ground < 5) {
            if (all == 0) {
                gx = i16(x2 - gw / 2);
                if (ground == 2) gy = i16(y2 - gh / 2);
                else if (ground == 3) gy = i16(toH + to.y - gh / 2), front = 1;
                else gy = i16(to.y - toH - gh);
            } else {
                gx = i16((1 - side) * -160 + 320 + side * 180 - gw / 2);
                if (ground == 2) gy = 0;
                else if (ground == 3) gy = i16(135 - gh / 2);
                else gy = i16(250 - gh), front = 1;
            }
        }
        if (ground < 5) {
            if (gx < 0) gx = 0;
            five_star(gx, gy, v::mohg[7], v::mohk[7], target, i8(side), all, i8(front));
        }
    }
    x1 -= i16((1 - side) * w);
    if (who < 5 && target < 5) x1 = 320, y1 = y2;
    else if (who > 5 && target > 5) x1 = 480, y1 = y2;
    if (tint) colors_s(tint);
    const FP img = v::mohg[id], mask = v::mohk[id], img2 = v::mohg[id + 1], mask2 = v::mohk[id + 1];
    switch (kind) {
        case 1:  // 날아가기
            if (all == 1) x1 = i16(side * -80 + 320 + (1 - side) * 80), y1 = i16(125 - h / 2), x2 = i16((640 - w) * side), y2 = y1;
            vocpop(voice2);
            move_bbm(&x1, &y1, x2, y2, img, mask, save, ms, 0, 1);
            break;
        case 2:
            vocpop(voice2);
            sp_mov(x1, y1, x2, y2, ms, 0, img, mask, save, 0);  // 원본은 마지막 인자(음성)를 빠뜨렸다
            break;
        case 3:  // 여섯 개가 돌면서
            if (all == 0) {
                if (style == 1) x1 = x2 = i16(x2 - w / 2), y1 = y2 = i16(y2 - h / 2);
                else if (style == 2) x1 = x2, y1 = y2 = i16(y2 - toH / 2);
            } else {
                x2 = i16((1 - side) * -160 + 320 + side * 160), y2 = 125;
                if (style == 2) y2 = 30;
                if (style == 1 || style == 2) x1 = x2, y1 = y2;
            }
            moho_crc(x1, y1, x2, y2, img, mask, save, p7, p6, img2, mask2, voice2);
            break;
        case 4: {  // 여러 개가 나란히 지나가기
            const int rowH = (p7 + h) * p8 / 2, rowW = (p7 + w) * p8 / 2;
            if (all == 0) {
                if (style == 0) x1 = i16((1 - side) * 200 + x2 + side * -200), y1 = y2 = i16(125 - rowH);
                else if (style == 1) y1 = i16(to.y + toH - h), y2 = i16(to.y - 50), x1 = x2 = i16(x2 - rowW);
                else if (style == 2) y1 = 0, y2 = i16(to.y + toH), x1 = x2 = i16(x2 - rowW);
            } else if (style == 0) x1 = i16((1 - side) * 639), x2 = i16(side * 639), y1 = y2 = i16(125 - rowH);
            else if (style == 1) x1 = x2 = i16(side * 360 + 160 - rowW), y1 = 250, y2 = 0;
            else if (style == 2) x1 = x2 = i16(side * 360 + 160 - rowW), y1 = 0, y2 = 250;
            else if (style == 3 || style == 4) {
                x1 = i16((1 - side) * 120 + 360 + side * -100), x2 = i16(side * 639);
                y1 = style == 3 ? 0 : 260, y2 = style == 3 ? 260 : 0;
            }
            super_smov(x1, y1, x2, y2, id, p8, ms, save, 0, tint, p6, p7, voice2);
            break;
        }
        case 5: {
            int n;
            if (style == 0) {
                x1 = i16(side * -80 + 320 + (1 - side) * 80), y1 = i16(125 - (p7 + h) * p8 / 2);
                p6 = i8(1 - side), n = (400 - side * w) / 25;
            } else x1 = i16(side * 320 + 160 - (p7 + w) * p8 / 2), y1 = i16(250 - p6 * h + (1 - p6) * -250), n = 25;
            sojron(img, img2, mask, mask2, save, x1, y1, style, u8(n), p7, p8, 0, tint, ms, 0, 0, p6, voice2);
            break;
        }
        case 6:
            y1 = style == 0 ? 0 : i16((v::mohg[7][0] + 1) / 2 + gy);
            s_sada(y1, id, save, i8(side), tint, 1, target, all, voice2);
            break;
        case 7: two_page(id, p6, target, all, i8(side), save, ms, tint, voice2); break;
        case 8: {  // 제자리에서 세 장을 되풀이
            const u8* ref = v::mohk[p8];
            if (all == 0) x2 -= ref[0] * 4, y2 -= ref[1] / 2;
            else if (all == 1) x2 = i16(side * 320 + 160 - ref[0] * 4), y2 = i16(125 - ref[1] / 2);
            aniputo(id, id + 2, x2, y2, save, ms, voice2, style, p6, p8, p7, tint);
            break;
        }
        case 9:
            if (style == 0) x2 = i16(side ? 639 - (w + 1) : 0), y2 = i16(125 - (h + 1) / 2);
            else if (style == 1 || style == 2) x2 = i16(side * 320 + 160 - (w + 1) / 2), y2 = i16(style == 1 ? 0 : 250 - (h + 1));
            puto_di(x2, y2, id, i8(side), p6, style, ms, voice2);
            break;
        case 10: {  // 끝까지 늘어놓았다가 차례로 지우기
            const int beside = from.x - (w + 1) * (1 - side) + fromW * side;
            const int rowsH = (p7 + h + 1) * (p8 + 1) / 2, rowsW = (p7 + w + 1) * (p8 + 1) / 2;
            int dir = side;
            if (all == 0) {
                if (style == 0) x2 = i16(beside), y2 = i16(y2 - rowsH);
                else if (style == 1) x2 = i16(x2 - rowsW), y2 = 0, dir = 2;
                else if (style == 2) x2 = i16(x2 - (p7 + w) * (p8 + 1) / 2), dir = 3;
            } else if (all == 1) {
                if (style == 0) x2 = i16((p6 == 0 ? 639 - (w + 1) : beside) * (1 - side)), y2 = i16(125 - rowsH);
                else if (style == 1 || style == 2) x2 = i16(160 - rowsW + side * 320), y2 = style == 1 ? 0 : 250, dir = style + 1;
            }
            upto(x2, y2, id, i8(dir), p8, save, p7, ms, voice2);
            break;
        }
        case 11:
            vocpop(voice2);
            moho_up5(i16(x2 - (w + 1) / 2), i16(y2 - (h + 1) / 2 + toH / 2), id + 1, id, save);
            break;
        case 12: hearteyes(who, target, voice2); break;
    }
    if (ground > 0 && ground < 5) no_pimage(gx, gy, v::mohg[7]);
    if (tint) colorl(16, 100, 0);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

// 기를 모으거나(mode 0, 1, 3) 맞은 자리에서 터진다(mode 2)
void airs_1(i16 x, i16 y, u8* save, i16 mode, i16 flip) {
    // [되풀이][장]의 어긋난 거리
    Point off[4][2] = {{{0, 0}, {0, 0}}, {{10, -15}, {-10, -5}}, {{-10, -15}, {0, -5}}, {{-70, 35}, {-80, 20}}};
    int id = 2, reps = 2, big = 4;
    i16 ms = 60;
    if (mode == 1) reps = 0, off[0][1].y = -5, ms = 90;
    if (mode == 2) id = 0;
    else if (mode == 3) id = 5, big = 7;
    const i16 bigW = i16(rd16(v::mohg[big]));
    const int bigH = v::mohg[big][2];
    Point base[2] = {{i16(rd16(v::mohg[id])), v::mohg[id][2]}, {i16(rd16(v::mohg[id + 1])), i16(-v::mohg[id + 1][2])}};
    const Point size[2] = {{i16(abs(base[0].x)), base[0].y}, {i16(abs(base[1].x)), i16(-base[1].y)}};
    if (mode == 2) {
        const i16 h0 = size[0].y, h1 = size[1].y;
        off[0][0] = {-10, h0}, off[1][0] = {-20, h0}, off[2][0].y = i16(h0 / 2);
        off[0][1] = {15, h1}, off[1][1] = {20, h1}, off[2][1].y = i16(h1 / 2);
        base[0].y = base[1].y = 0;
    }
    u8* const bigSave = save + (reps + 1) * 4000;
    const i16 bx = x - bigW, by = i16(y - bigH / 2);
    for (int k = 0; k < 2; k++)
        for (int r = 0; r <= reps; r++) {
            const i16 px = x - (off[r][k].x + base[k].x), py = y - (off[r][k].y + base[k].y);
            getimage(px, py, px + size[k].x, py + size[k].y, save + r * 4000);
            put(px, py, id + k, flip);
            if (k == 1) getimage(bx, by, x, by + bigH, bigSave), put(bx, by, big, flip);
            delay(ms);
            if (k == 1) putimage(bx, by, bigSave, COPY_PUT);
            putimage(px, py, save + r * 4000, COPY_PUT);
        }
}

// 바닥 무늬를 인물 뒤에 깐다. front면 그 편 인물을 지웠다가 무늬 위에 다시 그린다.
// 끝나면 img에는 무늬가 아니라 지울 때 쓸 배경이 들어 있다
void five_star(i16 x, i16 y, u8* img, u8* mask, i8 target, i8, i8 all, i8 front) {
    msetactivepage(v::page);
    int from = 0, to = 5;
    if (target >= 5) from = 5, to = 11;
    else if (all == 0) from = target, to = target + 1;
    if (front > 0)
        for (int i = from; i < to && i < 5; i++)
            if (v::sexs(i, 0).max > 0) putimage(v::fitxy[i].x, v::fitxy[i].y - 7, v::bak[0] + i * 0x66E, COPY_PUT);
    p_imag(x, y, img, mask, 0);
    if (front > 0)
        for (int i = from; i < to; i++)
            if (i < 5 ? v::sexs(i, 0).max : v::sexs(i, 0).cur) fimg_1(v::fitxy[i].x, v::fitxy[i].y, 0, 0, i8(i), 0);
    msetactivepage(1 - v::page);
    cgetimage(x, y, rd16(img) + x, img[2] + y, img);
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    setvisualpage(1 - v::page);
}

// 빛기둥이 위에서 내려온다. hero의 첫 바이트가 0이 아니면 그 높이에 닿을 때 인물이 나타난다
void m_sada(i16 x, i16 y, u8* img, u8* mask, u8* img2, u8* mask2, u8* save, u8* hero, u8* heroMask, i16 hx, i16 hy, i8 tint, i16 voice) {
    if (tint) colors_s(tint), colorp(16, 70, 0, 8);
    vocpop(voice);
    i16 step, when = -1;
    if (hero[0] == 0) step = i16(rd16(img + 2) + 1) / 10;
    else step = i16(hero[2] + hy - y) / 10, when = i16(hy - y) / step;
    getimage(x, y, rd16(img) + x, rd16(img + 2) + y, save);
    for (int i = 0; i < 10; i++)
        for (int k = 0; k < 2; k++) {
            msetactivepage(v::page - k);
            i16 rows = i16(i * step + step);
            if (k == 0) newputo(x, y, img, mask, rows);
            else newputo(x, y, img2, mask2, rows);
            if (i == when && hero[0] && k == 1) {
                putmark(hx, hy, heroMask, 15);
                setvisualpage(v::page - 1);
                delay(u16(v::mdaly * 100));
                p_imag(hx, hy, hero, heroMask, 0);
            }
            setvisualpage(v::page - k);
            if (i % 5 == 0 && tint) colorp(16, i / 5 % 2 * 100 + 50, 1, 10);
        }
    if (tint) colorp(16, 100, 0, 8);
    no_pimage(x, y, save);
    if (hero[0]) {
        for (int k = 0; k < 2; k++) msetactivepage(v::page - k);
        p_imag(hx, hy, hero, heroMask, 0);
    }
}

// 여섯 개가 원을 그리며 돌다가 (x2, y2)로 옮겨 간다. mode 0은 원이 커지고, 1은 돌지 않고, 2 이상은 줄어들지 않는다
void moho_crc(i16 x1, i16 y1, i16 x2, i16 y2, u8* img, u8* mask, u8* save, i16 radius, i16 mode, u8* img2, u8* mask2, i16 voice) {
    constexpr int N = 6;
    constexpr double WIDE = 1.829, GROW = 1.2;  // 화면 비율에 맞춘 가로 늘임, 한 장마다 커지는 비율
    const bool spins = mode != 1 && mode != 3;
    int hold = 10;
    if (mode != 0) radius = i16(radius * 3), hold = 2;
    const int w = img[0], h = img[2];
    const i16 size = i16(((w + 9) / 2 + 1) * (h + 1));
    const int sx = x1 < x2 ? 10 : x1 > x2 ? -10 : 0, sy = y1 < y2 ? 5 : y1 > y2 ? -5 : 0;
    const int dist = std::max(abs(i16(x1 - x2) / 10), abs(i16(y1 - y2) / 5));
    Point p[N], old[N] = {};
    auto around = [&](int i, i16 angle) {  // 각도를 라디안으로 쓰므로 고르게 놓이지 않는다. 원본 그대로다
        const double t = angle;
        p[i] = {i16(i16(std::cos(t) * radius) * WIDE), i16(std::sin(t) * radius)};
    };
    for (int i = 0; i < N; i++) around(i, i16(i * 9)), p[i].x += x1, p[i].y += y1;
    vocpop(voice);
    const i16 shrink = i16(radius << 1) / 8;
    int t = 1, pg = 0;
    auto erase = [&] {
        for (int i = 0; i < N; i++) cputimage(old[i].x, old[i].y, save + u16(i * size), COPY_PUT);
    };
    for (; t < hold + dist + 13; t++) {
        if (t > 5 && t <= hold && (mode == 0 || mode == 3)) radius = i16(radius * GROW);
        else if (dist + hold + 5 < t && mode < 2) radius -= shrink;
        pg = t % 2 - (1 - v::page);
        msetactivepage(i8(pg));
        if (t > 1) erase();
        for (int i = 0; i < N; i++) old[i] = p[i], cgetimage(p[i].x, p[i].y, p[i].x + w, p[i].y + h, save + u16(i * size));
        for (int i = 0; i < N; i++) {
            around(i, i16(i * 45 + (spins ? t % 3 * 15 : 0)));
            Point& q = p[i];
            if (t < hold) q.x += x1, q.y += y1;
            else if (t <= dist + hold) {
                const i16 mx = i16(q.x + x1 + (t - hold) * sx), my = i16(q.y + y1 + (t - hold) * sy), ex = i16(q.x + x2), ey = i16(q.y + y2);
                q.x = (sx > 0 ? ex > mx : ex < mx) ? mx : ex;
                q.y = (sy > 0 ? ey > my : ey < my) ? my : ey;
            } else q.x += x2, q.y += y2;
        }
        const bool second = pg != 0 && img2[0] != 0;
        for (int i = 0; i < N; i++) p_imag(p[i].x, p[i].y, second ? img2 : img, second ? mask2 : mask, 0);
        setvisualpage(i16(pg));
        if (size < 800) delay(u16(v::mdaly * 30));
    }
    msetactivepage(i8(1 - pg));
    erase();
    setvisualpage(i16(1 - pg));
    pagecopy(0, 0, 0, i8(1 - pg));
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

// count개가 (x1, y1)에서 (x2, y2) 쪽으로 곧게 지나간다. 끝에 닿으면 처음 자리로 돌아간다
void super_smov(i16 x1, i16 y1, i16 x2, i16 y2, i16 id, i16 count, i16 ms, u8* save, i8 flip, i8 tint, i8 slow, i16 gap, i16 voice) {
    ms = i16(ms * v::mdaly);
    const i16 w = i16(rd16(v::mohg[id])), h = v::mohg[id][2];
    const i16 size = i16(((w + 1) / 8 + 1) * (h + 1) * 4 + 6);
    const int stepY = (h + 1) / (h / 50 + 2), stepX = (w + 1) / (w / 50 + 2);
    if (tint > 0) colorp(16, 100, 1, 20);
    const int sx = x1 <= x2 ? 1 : -1, sy = y1 <= y2 ? 1 : -1;
    const bool mx = x1 != x2, my = y1 != y2;
    const int ax = abs(i16(x1 - x2)), ay = abs(i16(y1 - y2));
    const int n = (mx ? ax / stepX : ay / stepY) * (slow + 1);
    Point p[10], old[10], start[10];
    vocpop(voice);
    for (int i = 0; i < count; i++) {
        if (!my) p[i] = {i16(ax / 3 * sx * mx * (i % 3) + x1), i16((h + gap) * i * sy + y1)};
        else p[i].y = i16(ay / 3 * sy * (i % 3) + y1);
        if (ax == 0 || my) p[i].x = i16((w + gap) * i * sx + x1);
        if (p[i].x + w >= 640) p[i].x = 639 - w;
        else if (p[i].x < 0) p[i].x = 0;
        if (p[i].y + h >= 350) p[i].y = 349 - h;
        else if (p[i].y < 0) p[i].y = 0;
        start[i] = p[i];
        if (!my) start[i].x = p[0].x;
        else start[i].y = p[0].y;
    }
    for (int t = 0; t < n + 2; t++) {
        msetactivepage(i8(v::page - t % 2));
        if (t > 0)
            for (int i = 0; i < count; i++) cputimage(old[i].x, old[i].y, save + u16(i * size), COPY_PUT);
        for (int i = 0; i < count; i++) old[i] = p[i], cgetimage(p[i].x, p[i].y, p[i].x + w, p[i].y + h, save + u16(i * size));
        if (t < n)
            for (int i = 0; i < count; i++) {
                Point& q = p[i];
                q.y += i16(sy * stepY * my), q.x += i16(sx * stepX * mx);
                if ((my && (sy > 0 ? q.y > y2 : q.y < y2)) || (mx && (sx > 0 ? q.x > x2 : q.x < x2)) || q.x + w > 639 || q.x < 0 || q.y < 0 ||
                    q.y + h > 349)
                    q = start[i];
                put(q.x, q.y, t % 2 + id, flip);
            }
        if (t * 2 < ms) delay(u16(ms - t * 2));
        setvisualpage(v::page - t % 2);
    }
    msetactivepage(0);
    setvisualpage(0);
}

// first~last번 그림을 ref번 그림의 가운데에 맞춰 차례로 보여 준다. mark가 1이면 마스크만 color로 칠한다
void aniputo(i8 first, i8 last, i16 x, i16 y, u8* save, i16 ms, i16 voice, i8 mark, i8 repeat, i8 ref, i8 color, i8 dim) {
    ms = i16(ms * v::mdaly);
    if (x < 0) x = 0;
    i8 pg = 1;
    const u8* m = v::mohk[ref];
    cgetimage(x, y, m[0] * 8 + x - 1, m[1] + y - 1, save);
    vocpop(voice);
    for (int r = 0; r <= repeat; r++)
        for (int k = first; k <= last; k++) {
            msetactivepage(pg);
            cputimage(x, y, save, COPY_PUT);
            const u8* mk = v::mohk[k];
            const i16 px = i16(m[0] * 4 + x - mk[0] * 4), py = i16(m[1] / 2 + y - mk[1] / 2);
            if (mark == 1) putmark(px, py, mk, color);
            else newputo(px, py, v::mohg[k], mk, 0);
            setvisualpage(pg);
            delay(ms);
            pg = i8(1 - pg);
        }
    no_pimage(x, y, save);
    if (dim) colorp(16, 130, 1, 12);
}

// 그림을 rows + 1줄로 화면 끝까지 늘어놓고, 처음부터 지워 나간다. dir 0 왼쪽 1 오른쪽 2 아래 3 위
void upto(i16 x, i16 y, i8 id, i8 dir, i8 rows, u8* save, i16 gap, i16, i16 voice) {
    const i16 w = i16(rd16(v::mohg[id])), h = v::mohg[id][2];
    const i16 size = i16(((w + 1) / 8 + 1) * (h + 1) * 4 + 6);
    const int hw = (w + 1) / 2 ? (w + 1) / 2 : 1, hh = (h + 1) / 2 ? (h + 1) / 2 : 1;
    int sx = 0, sy = 0, n = 0;
    vocpop(voice);
    if (dir == 0) sx = -1, n = x / hw + 2;
    else if (dir == 1) sx = 1, n = (639 - x) / hw + 1;
    else if (dir == 2) sy = 1, n = (250 - y) / hh + 1;
    else if (dir == 3) sy = -1, n = y / hh + 1;
    auto at = [&](int s, int i) {
        return Point{i16((sy ? hw * 2 + gap : 0) * i + hw * s * sx + x), i16((sx ? hh * 2 + gap : 0) * i + hh * s * sy + y)};
    };
    for (int s = 0; s < n; s++)
        for (int i = 0; i <= rows; i++) put(at(s, i).x, at(s, i).y, id);
    for (int s = 0; s < n; s++) {
        msetactivepage(v::page);
        for (int i = 0; i <= rows; i++) {
            const Point q = at(s, i);
            cgetimage(q.x, q.y, q.x + w, q.y + h, save + u16(i * size));
        }
        msetactivepage(1 - v::page);
        for (int i = 0; i <= rows; i++) cputimage(at(s, i).x, at(s, i).y, save + u16(i * size), COPY_PUT);
    }
}

// 여러 개가 나란히 steps번 나아간다. dir 0 가로로(세로로 늘어서서), 1 세로로. back이면 거꾸로
void sojron(u8* img, u8* img2, u8* mask, u8* mask2, u8* save, i16 x, i16 y, i16 dir, u8 steps, i16 gap, i8 count, i8 flip, i8 flash, i16 ms, i8 quick, i8 keep, i8 back,
            i16 voice) {
    ms = i16(ms * v::mdaly);
    vocpop(voice);
    const int w = rd16(img), h = img[2];
    const int size = ((w + 1) / 8 + (w % 8 ? 1 : 0)) * (h + 1) * 4 + 6;
    const bool big = size > 0x25E || (count > 3 && size != 0x25E);
    const int stepX = big ? 25 : 8, stepY = big ? 10 : 4;
    const int dx = dir ? w + gap : 0, dy = dir ? 0 : h + gap;
    i16 oldX = x, oldY = y;
    for (int t = 0; t < steps + 2; t++) {
        const i8 pg = i8(v::page - t % 2);
        msetactivepage(pg);
        if (t > 0)
            for (int i = 0; i < count; i++) cputimage(i16(dx * i + oldX), i16(dy * i + oldY), save + u16(size * i), COPY_PUT);
        oldX = x, oldY = y;
        for (int i = 0; i < count; i++) cgetimage(i16(dx * i + x), i16(dy * i + y), i16(dx * i + x + w), i16(dy * i + y + h), save + u16(size * i));
        if (t < steps && (back == 0 || back == 1)) {
            if (dir == 0) x += i16(back ? -stepX : stepX);
            else if (dir == 1) y += i16(back ? -stepY : stepY);
        }
        if (t < steps || keep)
            for (int i = 0; i < count; i++) p_imag(i16(dx * i + x), i16(dy * i + y), pg == 0 ? img : img2, pg == 0 ? mask : mask2, flip);
        if (flash && t == steps) colorl(16, 150, 1);
        if (!quick) delay(u16(ms));
        else if (ms - t * 10 > 0) delay(u16(ms - t * 10));
        setvisualpage(pg);
    }
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    if (flash) colorl(16, 100, 0);
}

// (x1, y1)에서 (x2, y2)까지 자국을 남기며 뻗었다가 처음부터 지워 간다
void sp_mov(i16 x1, i16 y1, i16 x2, i16 y2, i16 ms, i16 flip, u8* img, u8* mask, u8* save, i16 voice) {
    ms = i16(ms * v::mdaly);
    vocpop(voice);
    const int sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    if (sx > 0) x1 -= img[0] + 1;
    if (sy > 0) y1 -= img[2] + 1;
    int stepX = (rd16(img) + 1) / 2, stepY = (rd16(img + 2) + 1) / 2;
    const int distX = abs(i16(x1 - x2)), distY = abs(i16(y1 - y2));
    int n = distX / stepX + 1;
    if (const int ny = distY / stepY + 1; n < ny) n = ny, stepX = distX / n + 1;
    else stepY = distY / n + 1;
    auto at = [&](int i) {
        const i16 x = i16(i * stepX * sx + x1), y = i16(i * stepY * sy + y1);
        return Point{sx > 0 ? std::min(x, x2) : std::max(x, x2), sy > 0 ? std::min(y, y2) : std::max(y, y2)};
    };
    for (int i = 0; i != n; i++) {
        const Point p = at(i);
        p_imag(p.x, p.y, img, mask, flip);
        delay(u16(ms));
    }
    for (int i = 0; i != n; i++) {
        const Point p = at(i);
        msetactivepage(v::page);
        cgetimage(p.x, p.y, i16(img[0] + p.x), i16(img[2] + p.y), save);
        if (i * 2 < ms) delay(u16(v::mdaly * ms - i * 2));
        msetactivepage(1 - v::page);
        cputimage(p.x, p.y, save, COPY_PUT);
    }
}

// 대상 위에 두 장을 번갈아 보인다. all이 0이면 target만, 음수면 쓰러진 인물에게도
void two_page(i8 id, i8 times, i8 target, i8 all, i8 side, u8* save, i16 ms, i8 tint, i16 voice) {
    ms = i16(ms * v::mdaly);
    int first = side ? 0 : 5, last = side ? 5 : 11;
    if (!all) first = target, last = target + 1;
    const int w = rd16(v::mohg[id]), h = v::mohg[id][2];
    const int size = i16(((w + 1) / 8 + 1) * 4 * (h + 1) + 6);
    Point p[6] = {};
    vocpop(voice);
    auto each = [&](auto f) {
        for (int i = first; i < last; i++)
            if (v::sexs(i, 0).cur || all < 0) f(i, p[i - first], save + u16((i - first) * size));
    };
    each([&](int i, Point& q, u8* back) {
        q.x = i16((rd16(v::ftr[i]) + 1) / 2 + v::fitxy[i].x - (w + 1) / 2);
        q.y = i16(v::fitxy[i].y + v::ftr[i][2] / 2 - (h + 1) / 2);
        if (q.x < 0) q.x = 0;
        if (q.y < 0) q.y = 0;
        cgetimage(q.x, q.y, i16(q.x + w), i16(q.y + h), back);
    });
    for (int k = 0; k < 2; k++) {
        msetactivepage(i8(1 - k));
        each([&](int, Point& q, u8*) { newputo(q.x, q.y, v::mohg[id + k], v::mohk[id + k], 0); });
        setvisualpage(i16(1 - k));
    }
    for (int t = 0; t <= times; t++)
        for (int k = 0; k < 2; k++) {
            setvisualpage(i16(1 - k));
            if (tint) colorp(16, i16(100 - k * 20), 1, 12);
            delay(u16(ms));
        }
    msetactivepage(1);
    each([&](int, Point& q, u8* back) { cputimage(q.x, q.y, back, COPY_PUT); });
    setvisualpage(1);
    pagecopy(0, 0, 0, 1);
    msetactivepage(0);
    setvisualpage(0);
}

// 위에서 내려오는 기둥이 대상마다 떨어진다. inFront가 1이면 닿을 때 번쩍인다
void s_sada(i16 y, i8 id, u8* save, i8 side, i8 tint, i8 inFront, i8 target, i8 all, i16 voice) {
    const u8* img = v::mohg[id];
    const int w = img[0], h = rd16(img + 2), size = (h + 1) * ((w + 1) / 8) * 4 + 6, step = (h + 1) / 10, steps = 250 / step + 1;
    int first = side == 1 ? 0 : 5, last = side == 1 ? 5 : 11;
    if (!all) first = target, last = target + 1;
    i16 x[6], land[6];
    vocpop(voice);
    if (tint) colors_s(tint), colorp(16, 70, 0, 8);
    for (int i = first; i < last; i++) {
        if (!v::sexs(i, 0).cur) continue;
        const int k = i - first;
        x[k] = i16(i16(rd16(v::ftr[i])) / 2 * inFront + v::fitxy[i].x - (w + 1) / 2);
        land[k] = i16(u16(v::fitxy[i].y - y + 1) / step + 1);
        cgetimage(x[k], y, i16(x[k] + w), i16(y + h), save + u16(k * size));
    }
    for (int n = 0; n <= steps; n++)
        for (int page = 0; page < 2; page++) {
            msetactivepage(v::page - page);
            for (int i = first; i < last; i++) {
                if (!v::sexs(i, 0).cur) continue;
                const int k = i - first;
                const Point p = v::fitxy[i];
                if (n <= land[k] && n < steps) newputo(x[k], y, v::mohg[id + page], v::mohk[id + page], i16(n * step + step));
                if (n == land[k] && inFront == 1 && page == 1) putmark(p.x, p.y, v::mkfr[i], 15);
                if (n == steps) {
                    cputimage(x[k], y, save + u16(k * size), COPY_PUT);
                    if (inFront == 1) fimg_1(p.x, p.y, 0, 0, i8(i), 0);
                }
            }
            setvisualpage(v::page - page);
        }
    if (tint) colorp(16, 100, 0, 8);
}

// 발밑(base)에서 id가 위로 쌓여 올라간다
void moho_up5(i16 x, i16 y, u8 id, u8 base, u8* save) {
    const u8 *b = v::mohg[base], *p = v::mohg[id];
    const i16 px = i16(b[0] / 2 + x - p[0] / 2), top = i16(y - b[2] / 2);
    const int step = p[2] / 2, n = (top - 1) / step;
    cgetimage(x, y, i16(x + rd16(b)), i16(y + b[2]), save + 4000);
    put(x, y, base);
    for (int i = 0; i < n; i++) {
        put(px, i16(top - i * step), id);
        const int wait = i < 15 ? std::max(0, 200 - step * 15 - i) : n - i;
        if (wait > 0) delay(u16(v::mdaly * wait));
    }
    for (int i = 0; i < n; i++) {
        const i16 py = i16(top - i * step);
        msetactivepage(v::page);
        cgetimage(px, py, i16(px + rd16(p)), i16(py + p[2]), save);
        msetactivepage(1 - v::page);
        cputimage(px, py, save, COPY_PUT);
    }
    cputimage(x, y, save + 4000, COPY_PUT);
}

// 큰 그림을 한쪽부터 드러낸다. dir 0 옆으로, 1 아래로, 2 위로. mode 1이면 한 번에 보이고 인물을 위에 다시 그린다
void puto_di(i16 x, i16 y, i8 id, i8 side, i8 mode, i8 dir, i16 ms, i16 voice) {
    ms = i16(ms * v::mdaly);
    const int size = rd16(v::mohg[id] + (dir ? 2 : 0)) + 1, part = size / 5 + 1;
    if (dir == 0) side == 0 ? v::toxs = i16(size + x) : v::toxz = x;
    else if (dir == 1) v::toyz = y;
    else if (dir == 2) v::toys = i16(y + size);
    vocpop(voice);
    if (mode == 0) {
        for (int i = 0; i < 6; i++) {
            if (dir == 0) side == 0 ? v::toxs -= i16(part) : v::toxz += i16(part);
            else if (dir == 1) v::toyz += i16(part);
            else if (dir == 2) v::toys -= i16(part);
            put(x, y, id);
            delay(ms);
        }
    } else if (mode == 1) {
        v::toxs = 0, v::toys = 0, v::toxz = 639, v::toyz = 349;
        setvisualpage(v::page);
        put(x, y, id);
        for (i16 i = side ? 0 : 5; i < (side ? 5 : 11); i++) {
            if (!(i < 5 ? v::sexs(i, 0).max : v::sexs(i, 0).cur)) continue;
            if (i < 5) fp_fimg(i, 0, 0);
            else fimg_1(v::fitxy[i].x, v::fitxy[i].y, 0, 0, i8(i), 0);
        }
        setvisualpage(1 - v::page);
        delay(ms);
    }
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    setvisualpage(1 - v::page);
    v::toxs = 0, v::toxz = 639, v::toys = 0, v::toyz = 349;
}

// 상대의 능력을 들여다본다
void hearteyes(i16 who, i16 target, i16 voice) {
    vocpop(voice);
    setvisualpage(1);
    msetactivepage(0);
    setfillstyle(1, 0);
    bar(0, 0, 639, 349);
    printsex(320, 30, target);
    for (i16 i : {who, target}) fimg_1(v::fitxy[i].x, v::fitxy[i].y, 0, 0, i8(i), 0);
    setvisualpage(0);
    dlkey(20);
    pagecopy(0, 0, 0, 1);
}
