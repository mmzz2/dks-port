// 컷신. DLM.0에 장면마다 100줄짜리 스크립트가 있고, 한 줄은 (묶음, 명령, 인자 13개)로 된 16비트 15개다
#include <cstdlib>

#include "game.h"

static i16* row(int i) { return &ds<i16>(u16(0x24D4 + i * 30)); }

// 장면 하나를 읽어 끝까지 실행한다
void covdlm(i16 n) {
    static void (*const groups[])(i16, i16) = {tatacov, filecov, walkcov, colorcov, texcov, putocov, mohocov, tokbas};
    FP f = tcFopen("dlm.0", "rb");
    tcFseek(f, n * 3000, 0);
    tcFread(reinterpret_cast<u8*>(row(0)), 2, 1500, f);
    tcFclose(f);
    v::gcho = 0;
    for (i16 i = 0; i < 100 && row(i)[0]; i++) groups[row(i)[0] - 1](i, row(i)[1]);
}

static FP buffer(int n) {
    const FP all[] = {v::bak[0], v::bigptr0, v::bigptr1, v::bigptr2, v::bigptr3, v::bigptr4};
    return n >= 0 && n < 6 ? all[n] : FP();
}
static FP sprite(int set, int n) { return v::puter[set] + n * SPR; }

// 묶음 1: 위치와 변수
void tatacov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    switch (op) {
        case 0: v::a = p[0], v::b = p[1], v::aa = p[2]; break;
        case 1: for (int k = 0; k < 13; k++) v::sxy[k].x = p[k]; break;
        case 2: for (int k = 0; k < 13; k++) v::sxy[k].y = p[k]; break;
        case 3: for (int k = 0; k < 8; k++) v::sexs_p[k] = p[k]; break;
        case 4: for (int k = 0; k < 8; k++) v::sexs_p[k + 8] = p[k]; break;
        case 5: v::sxy[p[0]].x += p[1], v::sxy[p[0]].y += p[2]; break;
        case 6: msetactivepage(i8(p[0])); break;
        case 7: setvisualpage(p[0]); break;
        case 8: (&v::sxy[p[0]].x)[p[1]] = (&v::sxy[p[2]].x)[p[1]] + p[3]; break;  // p[1]: 0은 x, 1은 y
        case 9: v::sxy[p[0]] = {p[1], p[2]}; break;
        case 10: v::fitxy[p[0]] = v::sxy[p[1]]; break;
        case 11: v::walk_pd = u8(p[0]), v::ftcheck = u8(p[1]), v::lunix[0] = p[2], v::aa = p[3], v::lunix[1] = p[4]; break;
        case 12: sssp(i8(p[0]), i8(p[1]), i8(p[2])); break;
        case 13: v::mohg[p[0]] = sprite(p[1], p[2]), v::mohk[p[0]] = sprite(p[1], p[2]) + SPR_MASK; break;
        case 14: v::hold[p[0]] = v::sexs(p[0], 0), v::sexs(p[0], 0) = {0, 0}; break;
        case 15: v::sexs(p[0], 0) = v::hold[p[0]]; break;
        case 16: v::ftr[p[1]] = p[0] == 0 ? sprite(p[2], p[3]) : v::bigptr0 + p[2] + p[3]; break;
    }
}

// 묶음 2: 파일
void filecov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    switch (op) {
        case 1: unported("mra1", 0x092E, 0x079C, {p[0]}); break;
        case 2: openwalk(p[0]); break;
        case 3: v::lunix[0] = unported("walk_0", 0x092E, 0x104E, {p[0]}); break;
        case 4: openbd(0); break;
        case 5: openpt(0, 5, v::bigptr0 + p[0] + p[1]); break;
        case 6: v::gcho += opmohobbm(p[1], buffer(p[0]) + p[2] + p[3] + v::gcho, p[4]); break;
        case 7: openpt(u8(p[0]), 1, v::bigptr1), openpt(u8(p[1]), 0, v::bigptr4); break;
        case 8: dito1(); break;
        case 9: openpt(0, 2, v::bigptr2); break;
        case 10: bigcomi(p[1], buffer(p[0]) + p[2] + p[3]); break;
        case 11: open_t(i8(p[0]), p[1], p[2], p[3], p[4]); break;
        case 12: spmove(buffer(p[0]), p[1], p[2], p[3], u16(p[4]), i8(p[5])); break;
    }
}

// 묶음 3: 시간과 걷기, 말풍선
void walkcov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    switch (op) {
        case 0: delay(u16(p[0] * v::sdly)); break;
        case 1: pagemoves(p[0], p[1]); break;
        case 2: pagecopy(p[1], p[2], p[3], i8(p[0])); break;
        case 3: walk_up(&v::sxy[p[0]].x, &v::sxy[p[0]].y, p[1], sprite(p[2], p[3]), v::bak0(p[4]), p[5], u16(p[6])); break;
        case 4: talkpops(v::sxy[p[0]].x + p[5], v::sxy[p[0]].y - 30, i8(p[1]), i8(p[2]), v::bak0(p[3]), p[4]); break;
        case 5: talkpop(v::sxy[p[0]].x + p[4], v::sxy[p[0]].y - 30, p[1], p[2], v::bak0(p[3])); break;
        case 6: break;  // 원본은 인자를 잘못 넘겨 화면 밖에 그린다
        case 9: unported("movesss1", 0x0E84, 0x09A6, {p[0], p[1]}); break;
        case 10: unported("movelll1", 0x0E84, 0x0B65, {p[0]}); break;
        case 11: walk_ups(p[0], p[1], p[2], p[3], sprite(p[4], p[5]), sprite(p[4], p[6]), sprite(p[4], p[7]), p[8], u16(p[9])); break;
        case 12: dlkey(u16(p[0])); break;
    }
}

// 묶음 4: 팔레트와 소리
void colorcov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    auto set = [&](i8* c) {
        for (int k = 0; k < 13; k++) c[17 + k] = i8(p[k]);
    };
    switch (op) {
        case 1: colorp(16, p[0], p[1], p[2]); break;
        case 2: colors_s(i8(p[0])); break;
        case 3: soundput(p[0], p[1], p[2]); break;
        case 4: stopsong(); break;
        case 5: vocpop(p[0]); break;
        case 6: stopvoice(); break;
        case 7:
            for (int k = 0; k < 5; k++) v::vocs[k] = u8(p[k]);
            vocpop(-1);
            break;
        case 8: set(v::rc); break;
        case 9: set(v::gc); break;
        case 10: set(v::bc); break;
        case 11: v::rc[30] = i8(p[0]), v::gc[30] = i8(p[1]), v::bc[30] = i8(p[2]), v::rc[31] = v::gc[31] = v::bc[31] = 63; break;
    }
}

// 묶음 5: 글
void texcov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    switch (op) {
        case 1: speak_w(v::sxy[p[0]].x - p[1], v::sxy[p[0]].y - p[2], 0, 0, p[3], p[4], i8(p[5])); break;
        case 2: txtput(p[0], p[1], p[2], i8(p[3]), i8(p[4])); break;
        case 3:
            txtput(p[0], p[1], p[2], i8(p[3]), i8(p[4]));
            dlkey(60);
            bar(p[1] - 20, p[2], 639, p[2] + p[6]);
            setfillstyle(1, 0);
            break;
        case 4: opentxt(1, i8(p[0])); break;
    }
}

// 묶음 6: 그림. 앞 세 인자가 그림과 마스크를 고른다
void putocov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    FP img, mask;
    if (p[0] >= 0 && p[0] < 5) img = buffer(p[0] + 1) + p[1], mask = buffer(p[0] + 1) + p[2];
    else if (p[0] == 5) img = sprite(p[1], p[2]), mask = img + SPR_MASK;
    else if (p[0] == 6) img = mask = v::bak0(p[1]);
    // 위치는 대개 인물 번호와 그 자리에서 떨어진 거리다. 인물 번호가 13 이상이면 좌표를 바로 적은 것이다
    auto X = [&](int who, int d) { return i16(v::sxy[who].x + d); };
    auto Y = [&](int who, int d) { return i16(v::sxy[who].y + d); };
    switch (op) {
        case 1:
            if (p[3] < 13) p_imag(X(p[3], p[4]), Y(p[3], p[5]), img + p[7], mask + p[8], p[6]);
            else p_imag(p[3], p[4], img + p[7], mask + p[8], p[5]);
            break;
        case 2: putmark(X(p[3], p[4]), Y(p[3], p[5]), mask, p[6]); break;
        case 3:
            if (p[4] < 13) fimg(p[3], X(p[4], p[5]), Y(p[4], p[6]), i8(p[7]));
            else fimg(p[3], p[4], p[5], i8(p[6]));
            break;
        case 4: putimage(X(p[3], p[4]), Y(p[3], p[5]), img + p[7], p[6]); break;
        case 5: getimage(X(p[3], p[4]), Y(p[3], p[5]), X(p[3], p[6]), Y(p[3], p[7]), p[0] == 6 ? v::bak0(p[8]) : mask + p[8]); break;
        case 6: unported("sp_imag", 0x202F, 0x053A, {X(p[3], p[4]), Y(p[3], p[5]), img, mask, v::bak[p[6]], p[7], p[8]}); break;
        case 7: imag_b(X(p[3], p[4]), Y(p[3], p[5]), img, mask, p[6], i8(p[7])); break;
        case 8: setfillstyle(1, p[3]), bar(p[4], p[5], p[6], p[7]); break;
        case 9: markpop(X(p[3], p[4]), Y(p[3], p[5]), mask, v::bak[p[6]] + p[7] * 0x25E); break;
        case 10: no_pimage(X(p[3], 0), Y(p[3], 0), mask); break;
        case 11: inz(p[3], p[4], p[5], i8(p[6]), p[7]); break;
        case 12: unported("lanput", 0x202F, 0x08F3, {p[3], p[4], p[5]}); break;
        case 13: open_t(i8(p[3]), p[4], p[5], p[6], p[7]); break;
        case 14:
            if (p[3] < 13) putbbm(X(p[3], 0), Y(p[3], 0), v::puter[1] + p[4] * 600, i8(p[5]));
            else putbbm(p[3], p[4], v::puter[1] + p[5] * 600, i8(p[6]));
            break;
        case 15: newputo(X(p[3], p[4]), Y(p[3], p[5]), img, mask, p[6]); break;
    }
}

// 묶음 7: 마법과 연출
void mohocov(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    const FP base = buffer(p[0]);
    FP *g = v::mohg, *k = v::mohk;
    const Point* s = v::sxy;
    switch (op) {
        case 1: ditsin(p[1], p[2], p[3], p[4]); break;
        case 2:
            if (p[1] < 14) airs_1(s[p[1]].x + p[2], s[p[1]].y + p[3], base + p[4] + p[5], 2, p[6]);
            else airs_1(p[1], p[2], base + p[3] + p[5], 2, 0);
            break;
        case 3:
            m_sada(s[p[1]].x + p[2], 0, g[p[3]], k[p[3]], g[p[3] + 1], k[p[3] + 1], base + p[4], sprite(p[5], p[6]), sprite(p[5], p[6]) + p[7],
                   s[p[8]].x, s[p[8]].y, i8(p[9]), p[10]);
            break;
        case 4: moho_crc(p[1], p[2], p[3], p[4], g[p[5]], k[p[5]], base + p[6], p[7], p[8], g[p[9]], k[p[9]], p[10]); break;
        case 5:
            unported("sojron", 0x26AC, 0x08F4,
                     {g[p[1]], g[p[2]], k[p[1]], k[p[2]], base + p[3], p[4], p[5], p[6], p[7], p[8], p[9], 0, 0, p[10], 0, p[11], p[12]});
            break;
        case 6:
            super_smov(s[p[1]].x, s[p[1]].y, s[p[2]].x, s[p[2]].y, p[3], p[4], p[5], base + p[6], 0, 0, i8(p[7]), p[8], p[9]);
            break;
        case 7: unported("two_page", 0x26AC, 0x1CAF, {p[1], p[2], p[3], p[4], 0, base + p[5], p[6], p[7], p[8]}); break;
        case 8: aniputo(i8(p[1]), i8(p[2]), p[3], p[4], base + p[5], p[6], p[7], i8(p[8]), i8(p[9]), i8(p[10]), i8(p[11]), i8(p[12])); break;
        case 9:
            move_bbm(&v::sxy[p[1]].x, &v::sxy[p[1]].y, p[2], p[3], g[p[4]], k[p[5]], base + p[6], p[7], 0, i8(p[8]));
            break;
        case 10: unported("sp_mov", 0x26AC, 0x126A, {p[1], p[2], p[3], p[4], p[5], 0, g[p[6]], k[p[6]], base + p[7]}); break;
        case 11: five_star(p[1], p[2], g[p[3]], k[p[4]], i8(p[5]), i8(p[6]), i8(p[7]), i8(p[8])); break;
    }
}

// 묶음 8: 그 밖
void tokbas(i16 i, i16 op) {
    const i16* p = row(i) + 2;
    switch (op) {
        case 1: sojrrun(); break;
        case 2:
            unported("kaoss", 0x0F82, 0x0001,
                     {v::sxy[p[0]].x, v::sxy[p[0]].y, sprite(p[1], p[2]), sprite(p[1], p[3]), v::bak0(p[4]), p[5], p[6]});
            break;
        case 3: unported("fight", 0x2334, 0x0541, {p[0], p[1]}); break;
        case 4: break;  // 개발용 문구 출력
        case 5: unported("ffp", 0x1C3B, 0x04DD, {p[0]}); break;
        case 6: unported("sexsppp", 0x2FBD, 0x0F3A, {p[0]}); break;
        case 7: unported("gpin", 0x0C52, 0x22D9, {p[0], p[1]}); break;
        case 8: unported("sdchag", 0x05A9, 0x2F04); break;
    }
}

// 걷는 인물의 그림 번호: 아래 0·1, 위 2·3, 왼쪽 4·5, 오른쪽 6·7
static i16 stand(int dir) { return dir == 0 ? 3 : dir == 1 ? 1 : dir == 2 ? 5 : dir == 3 ? 7 : 0; }
static void paceDelay(u16 ms, int pic) { delay(u16(pic % 2 == 1 ? i16(ms) : i16(ms << 1) / 3)); }
static u16 pace(u16 speed) { return u16(u16(speed * v::mdaly) / u16(v::sdaly)); }

// 한 인물이 steps - 1걸음 걷는다. dir 0 위, 1 아래, 2 왼쪽, 3 오른쪽. 6~9는 뒷걸음이다. steps가 0이면 그 자리에서 돌아선다
void walk_up(i16* x, i16* y, i16 steps, u8* img, u8* save, i16 dir, u16 speed) {
    static const i8 dx[10] = {0, 0, -10, 10, 0, 0, 0, 0, -10, 10}, dy[10] = {-7, 7, 0, 0, 0, 0, -7, 7, 0, 0};
    static const i8 pics[10] = {2, 0, 4, 6, -1, -1, 0, 2, 6, 4};
    i16 oldX = 0, oldY = 0, pic = stand(dir), i;
    u16 ms = pace(speed);
    auto put = [&] { p_imag(*x, *y, img + pic * SPR, img + pic * SPR + SPR_MASK, 0); };
    if (steps == 0) {
        for (i8 pg : {v::page, i8(1 - v::page)}) {
            msetactivepage(pg);
            putimage(*x, *y, save, COPY_PUT);
            put();
            setvisualpage(pg);
        }
        return delay(ms);
    }
    for (i = 1; i < steps; i++) {
        i8 pg = i8(i % 2 - (1 - v::page));
        msetactivepage(pg);
        if (i == 1) putimage(*x, *y, save, COPY_PUT);
        else putimage(oldX, oldY, save, COPY_PUT);
        getimage(*x, *y, *x + 39, *y + 29, save);
        oldX = *x, oldY = *y;
        if (dir >= 0 && dir < 10) {
            *x += dx[dir], *y += dy[dir];
            if (pics[dir] >= 0) pic = pics[dir];
        }
        pic += i16(1 - i % 2);
        put();
        setvisualpage(pg);
        paceDelay(ms, pic);
    }
    msetactivepage(i8(i % 2 - (1 - v::page)));
    putimage(oldX, oldY, save, COPY_PUT);
    getimage(*x, *y, *x + 39, *y + 29, save);
    put();
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
}

// 세 인물까지 함께 걷는다. who2와 who3은 0이면 없다. dir 4는 세 방향으로 흩어진다
void walk_ups(i16 who1, i16 who2, i16 who3, i16 steps, u8* img1, u8* img2, u8* img3, i16 dir, u16 speed) {
    struct Walker {
        i16 who;
        u8* img;
        i16 oldX, oldY;
    } all[3] = {{who1, img1, 0, 0}, {who2, img2, 0, 0}, {who3, img3, 0, 0}};
    auto each = [&](auto f) {
        for (int k = 0; k < 3; k++)
            if (k == 0 || all[k].who) f(all[k], v::sxy[all[k].who], k);
    };
    i16 pic = dir < 4 ? stand(dir) : i16(0), second = 0, i;
    u16 ms = pace(speed);
    auto restore = [&](Walker& w, Point& s, int) { putimage(s.x, s.y, v::bak0(w.who), COPY_PUT); };
    auto restoreOld = [&](Walker& w, Point&, int) { putimage(w.oldX, w.oldY, v::bak0(w.who), COPY_PUT); };
    auto save = [&](Walker& w, Point& s, int) { getimage(s.x, s.y, s.x + 39, s.y + 29, v::bak0(w.who)); };
    auto put = [&](Walker& w, Point& s, int k) {
        int at = (pic + (k == 1 ? second : 0)) * SPR;
        p_imag(s.x, s.y, w.img + at, w.img + at + SPR_MASK, 0);
    };
    if (steps == 0) {
        for (int k = 0; k < 2; k++) {
            msetactivepage(i8(v::page - k));
            each(restore), each(put);
            setvisualpage(v::page - k);
        }
        return;
    }
    for (i = 1; i < steps; i++) {
        i8 pg = i8(i % 2 - (1 - v::page));
        msetactivepage(pg);
        if (i == 1) each(restore);
        else each(restoreOld);
        each(save);
        each([](Walker& w, Point& s, int) { w.oldX = s.x, w.oldY = s.y; });
        each([&](Walker&, Point& s, int k) {
            if (dir == 0) s.y -= 7;
            else if (dir == 1) s.y += 7;
            else if (dir == 2) s.x -= 10;
            else if (dir == 3) s.x += 10;
            else if (dir == 4) {
                if (k == 0) s.x += 10;
                else if (k == 1) s.x -= 10, second = -2;
                else s.y += 10, second = -6;
            }
        });
        if (dir >= 0 && dir < 5) pic = dir == 0 ? 2 : dir == 1 ? 0 : dir == 2 ? 4 : 6;
        pic += i16(1 - i % 2);
        each(put);
        setvisualpage(pg);
        paceDelay(ms, pic);
    }
    msetactivepage(i8(i % 2 - (1 - v::page)));
    each(restoreOld), each(save), each(put);
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
}

// 그림을 (toX, toY)까지 부드럽게 옮긴다. flip이 2면 배경을 미리 저장하지 않고, last가 1이면 끝에서 지운다
void move_bbm(i16* x, i16* y, i16 toX, i16 toY, u8* img, u8* mask, u8* save, i16 ms, i8 flip, i8 last) {
    i16 oldX = 0, oldY = 0, w = i16(rd16(img)), h = img[2];
    ms = i16(ms * v::mdaly);
    int sx = *x < toX ? 1 : *x > toX ? -1 : 0, sy = *y < toY ? 1 : *y > toY ? -1 : 0;
    int dx = i16((w + 1) / 4 * sx), dy = (h + 1) / 4 * sy;
    if (abs(dx) < 8) dx = sx * 8;
    if (abs(dy) < 4) dy = sy * 4;
    int nx = toX - *x ? (toX - *x) / dx : 0, ny = toY - *y ? (toY - *y) / dy : 0;
    int n = (abs(nx) + abs(ny)) / 2, stepY = (toY - *y) / n, stepX = (toX - *x) / n;
    auto clipSave = [&] { cgetimage(*x, *y, *x + w, h + *y, save); };
    if (flip != 2) clipSave();
    int i = 1;
    for (; i <= n; i++) {
        msetactivepage(i % 2);
        if (i == 1) cputimage(*x, *y, save, COPY_PUT);
        else cputimage(oldX, oldY, save, COPY_PUT);
        clipSave();
        oldX = *x, oldY = *y;
        i16 x1 = i16(*x + stepX), y1 = i16(*y + stepY);
        *x = (stepX < 1 ? x1 <= toX : x1 >= toX) ? toX : x1;
        *y = (stepY < 1 ? y1 <= toY : y1 >= toY) ? toY : y1;
        p_imag(*x, *y, img, mask, flip);
        setvisualpage(i % 2);
        if (i < ms) delay(u16(ms - i));
    }
    msetactivepage(i % 2);
    cputimage(oldX, oldY, save, COPY_PUT);
    clipSave();
    if (last != 1) p_imag(*x, *y, img, mask, flip);
    setvisualpage(i % 2);
    msetactivepage(1 - i % 2);
    cputimage(*x, *y, save, COPY_PUT);
    if (last != 1) getimage(*x, *y, *x + w, h + *y, save), p_imag(*x, *y, img, mask, flip);
    setvisualpage(1 - i % 2);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

// 화면을 한 픽셀 단위로 흔든다(지진). tint가 1이면 밝기도 떨린다
void ditsin(i16 vertical, i16 times, i16 ms, i16 tint) {
    if (vertical == 0) pagemove(-2404, -2405, 350, 0, 79);
    else if (vertical == 1) pagemove(-2400, -2800, 350, 0, 80);
    for (int i = 0; i < times; i++) {
        setvisualpage(v::page);
        if (ms - 15 > 100) ms -= 15;
        if (tint == 1) colorl(16, 95, 1);
        delay(u16(ms));
        setvisualpage(1 - v::page);
        if (tint == 1) colorl(16, 105, 1);
        delay(u16(ms));
    }
    pagecopy(0, 0, 0, i8(1 - v::page));
    if (tint == 1) colorl(16, 100, 0);
}

// 오프닝에서 병사 여섯이 대열을 바꿔 걷는다
void sojrrun() {
    enum { UP = 1, LEFT, RIGHT, STAY };
    struct Leg {
        int until, dir;  // 이 걸음 전까지 이 방향
    };
    static const Leg legs[6][5] = {{{3, UP}, {15, LEFT}, {16, UP}, {99, STAY}},
                                   {{7, STAY}, {15, UP}, {27, RIGHT}, {29, UP}, {99, STAY}},
                                   {{27, STAY}, {33, UP}, {45, LEFT}, {46, UP}, {99, STAY}},
                                   {{27, STAY}, {28, UP}, {40, RIGHT}, {46, UP}, {99, STAY}},
                                   {{40, STAY}, {42, UP}, {50, LEFT}, {51, UP}, {99, STAY}},
                                   {{39, STAY}, {47, RIGHT}, {50, UP}, {99, STAY}}};
    int facing[6] = {1, 1, 1, 1, 1, 1};
    Point* s = v::sxy + 3;
    const FP pics = v::puter[3] + 0x2F40;
    auto put = [&](int k, int pic) { p_imag(s[k].x, s[k].y, pics + pic * SPR, pics + (pic * SPR + SPR_MASK), 0); };
    for (int k = 1; k < 6; k++) {
        putbbm(s[k].x, s[k].y, v::puter[1] + 3000, v::page);
        getimage(s[k].x, s[k].y, s[k].x + 39, s[k].y + 29, v::bak[0] + (k * 0x25E + 0x71A));
        put(k, (k - 1) % 2 + 2);
        v::lunix[k] = s[k].x, v::luniy[k] = s[k].y;
    }
    msetactivepage(1 - v::page);
    v::lunix[0] = s[0].x, v::luniy[0] = s[0].y;
    int frame = 0;
    for (int step = 0; step != 52; step++) {
        frame = 1 - frame;
        msetactivepage(i8(frame));
        for (int k = 0; k < 6; k++) {
            FP save = v::bak[0] + (k * 0x25E + 0x71A);
            putimage(v::lunix[k], v::luniy[k], save, COPY_PUT);
            v::lunix[k] = s[k].x, v::luniy[k] = s[k].y;
            const Leg* g = legs[k];
            while (step >= g->until) g++;
            if (g->dir != STAY) {
                facing[k] = g->dir;
                if (g->dir == UP) s[k].y -= 8;
                else s[k].x += g->dir == LEFT ? -10 : 10;
            }
            getimage(v::lunix[k], v::luniy[k], v::lunix[k] + 39, v::luniy[k] + 29, save);
            put(k, facing[k] * 2 + frame);
        }
        setvisualpage(frame);
        delay(60);
    }
}

void flysm() {
    v::x = 300, v::y = 180;
    covdlm(0x4C);
    covdlm(0x4D);
}

// 오프닝: 왕궁, 전투 시연
void demo_pop() {
    v::tileExtra = 45;
    covdlm(0), covdlm(1);
    fight_s(1, 0);
    covdlm(2), covdlm(3);
    v::tileExtra = 0;
    stopsong();
}

void demo_ki() {
    v::tileExtra = 72;
    v::opwt = 0xFF;
    covdlm(0x4E), covdlm(0x4F), covdlm(0x50);
    fight_s(0, 1);
    covdlm(0x51), covdlm(0x52);
}
