// 맵을 걷는다. 마을과 던전(mra1, walk_0), 세계 지도(mra_0, walk_1) (MFKWALK0, MFKWALK1)
#include "game.h"

// 맵의 칸들. 구석의 인물이 맵 밖을 살피면 원본처럼 세그먼트 안에서 돈다
struct Cells {
    FP at;
    u8& operator[](int i) const { return *(at + i).p(); }
    Cells operator+(int i) const { return {at + i}; }
};
static Cells tiles() { return {v::puter[0]}; }
static Cells walls() { return {v::puter[7]}; }  // 충돌: 7~9 한쪽만 막힘, 10~17 출구, 18 주인공, firds부터 인물
static Cells events() { return {v::puter[8]}; }
static u8* mat(int who) { return v::puter[2] + who * SPR * 8; }  // 걷는 그림 여덟 장
static u16 cellAt(i16 a, i16 b) { return u16(b * v::d + a + v::d * 5 + 7); }

// 이벤트가 있는 칸에 선 인물의 앞을 가린다
void mkluni(u16 ev, i16 tile, i16 x, i16 y) {
    if (ev == 1) putbbm(x, y, v::puter[1] + tile * 600, v::page);
    else if (ev > 1 && ev < 25) p_imag(x, y, v::puter[9] + (ev - 2) * SPR, v::puter[9] + ((ev - 2) * SPR + SPR_MASK), 0);
}

void xys() { v::xy = i16(cellAt(v::a, v::b)); }

void jumpup(i16 land) {
    vocpop(2);
    i16 *x = reinterpret_cast<i16*>(&v::x), *y = reinterpret_cast<i16*>(&v::y);
    u8* img = mat(v::daitay);
    if (land == 0) move_bbm(x, y, i16(v::x), 0, img, img + SPR_MASK, v::bak[0], 30, 2, 1);
    else if (land == 1) v::y = 0, move_bbm(x, y, i16(v::x), 180, img, img + SPR_MASK, v::bak[0], 20, 0, 0);
}

// 맵의 인물 하나를 반 칸 움직인다. img는 그 인물의 그림 여덟 장
void luni(i16 i, u8* img) {
    u16 &time = v::ltime[i], &at = v::xyluni[i];
    i8 &step = v::lunipd[i], &dir = v::luninum[i], &face = v::lunivd[i];
    const u8 mark = u8(i + v::firds);
    time = u16(time + v::time2);
    u16 cell = at, cx = u16(cell % v::d), cy = u16(cell / v::d);
    auto away = [&] { return cx > u16(v::a + 13) || cx < u16(v::a) || cy > u16(v::b + 9) || cy < u16(v::b); };
    auto free = [&] { return !walls()[cell] && !events()[cell]; };
    auto go = [&] { cell = u16(cell + (dir == 0 ? v::d : dir == 1 ? -v::d : dir == 2 ? -1 : dir == 3 ? 1 : 0)); };
    if (away()) {
        if (step >= 0) step = -1, walls()[v::lunibk[i]] = 0;
        if (u16(v::lunispd[i]) < time && !v::lunistop[i]) {
            time = 0;
            dir = i8(tcRand() % 4);
            go();
            if (free()) walls()[at] = 0, walls()[cell] = mark, at = cell;
        }
        return;
    }
    const i16 x = i16((cx - v::a) * 40 + 40), y = i16((cy - v::b) * 30 + 30);
    const u8 ev = events()[at], tile = tiles()[at];
    u8* save = v::bak0(i + 1);
    if (step < 0) {
        cgetimage(x, y, x + 39, y + 29, save);
        p_imag(x, y, img + face * SPR, img + face * SPR + SPR_MASK, 0);
        mkluni(ev, tile, x, y);
        walls()[at] = mark;
        v::lunibk[i] = at;
        v::lunix[i] = 0, v::luniy[i] = 0;
        step = 0;
        return;
    }
    const u16 wait = u16(v::lunispd[i] - v::lunispd[i] / 3 * step);
    const u16 left = u16(v::a + 1), right = u16(v::a + 12), top = u16(v::b + 1), bottom = u16(v::b + 8);
    // 화면 가장자리에서는 기다리지 않고 나머지 반 칸을 마저 간다
    const bool edge = step == 1 && ((cx >= right && dir == 3) || (cx <= left && dir == 2) || (cy >= bottom && dir == 0) || (cy <= top && dir == 1) ||
                                    (cx == right && dir == 2) || (cx == left && dir == 3) || (cy == bottom && dir == 1) || (cy == top && dir == 0));
    if (wait >= time && !edge) return;
    i16 nx = x, ny = y, ox = x, oy = y;
    if (step == 0) {
        dir = v::lunistop[i] == 1 || ev ? i8(4) : i8(i8(tcRand() % 100) % 7);
        go();
        if (dir == 0) face = 0, ny = y + 15;
        else if (dir == 1) face = 2, ny = y - 15;
        else if (dir == 2) face = 4, nx = x - 20;
        else if (dir == 3) face = 6, nx = x + 20;
        if (dir < 4) {
            if (free()) v::lunibk[i] = at, at = cell, walls()[at] = mark;
            else dir = 10, nx = x, ny = y;
        }
    } else if (step == 1) {
        if (dir == 0) oy = y - 15;
        else if (dir == 1) oy = y + 15;
        else if (dir == 2) ox = x + 20;
        else if (dir == 3) ox = x - 20;
        if (dir < 4) walls()[v::lunibk[i]] = 0;
    }
    cx = u16(at % v::d), cy = u16(at / v::d);
    const bool shown = oy > 0x1D && oy < 0x12D && ox > 0x27 && ox < 0x231;
    if (away()) {
        if (step == 0) {
            if (shown) cputimage(ox, oy, save, 0);
            walls()[v::lunibk[i]] = 0;
        }
        step = -1;
        return;
    }
    if (shown) cputimage(ox, oy, save, 0);
    cgetimage(nx, ny, nx + 39, ny + 29, save);
    u8* pic = img + (face + step) * SPR;
    p_imag(nx, ny, pic, pic + SPR_MASK, 0);
    mkluni(ev, tile, nx, ny);
    v::lunix[i] = nx - x, v::luniy[i] = ny - y;
    time = 0;
    step = 1 - step;
}

static u8* luniPic(int i) { return v::puter[3] + v::p_luni[i] * SPR * 8; }
static void moveAll() {
    if (v::wvo == 1)
        for (i16 i = 0; i < i8(v::lunisss); i++) luni(i, luniPic(i));
}

// 옆 칸에 lo 이상 hi 미만인 것이 있으면 그 반대쪽을 본다. 문이나 출구에서 막 들어온 방향이다
static void faceAway(int lo, int hi) {
    const Cells w = walls() + u16(v::xy);
    auto in = [&](int d) { return w[d] >= lo && w[d] < hi; };
    if (in(1)) v::vd = 4;
    else if (in(-1)) v::vd = 6;
    else if (in(v::d)) v::vd = 2;
    else if (in(-v::d)) v::vd = 0;
}
static void hero() { fimg(v::daitay * 8 + v::vd + 1, v::x, v::y, 2); }

// 마을이나 던전에 들어간다
void mra1(i16 map) {
    v::ptime = 0;
    v::xyluni[0] = u16((v::b + 3) * v::d + v::a + 5);
    openwalk(map);
    walksex();
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    xys();
    const u16 xy = u16(v::xy);
    if (i8(v::exitss) < 3) {
        FP open = v::puter[1] + 0x4B0, shut = v::puter[1] + 0x708;
        if (v::exitss == 1) {
            putbbm(v::x, v::y, open, 0), putbbm(v::x, v::y + 30, shut, 0);
            walls()[xy] = 0, walls()[xy + v::d] = 0;
        }
        if (v::exitss == 2) {
            putbbm(v::x, v::y - 30, open, 0), putbbm(v::x, v::y, shut, 0);
            walls()[xy] = 0;
        }
        if (v::ftcheck == 0) faceAway(10, 18);
        u8 ev = events()[xy], tile = tiles()[xy];
        getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
        hero();
        if (ev == 1) putbbm(v::x, v::y, v::puter[1] + tile * 600, 1 - v::page);
        else mkluni(ev, tile, v::x, v::y);
    }
    moveAll();
    insergkn();
    colorp(16, 100, 0, 0);
    if (v::exitss == 3) jumpup(1);
    soundput(i8(v::sobys), -1, v::gcho);
    get();
    v::pdna = walls()[xy];
    v::exitss = 0;
    v::ftcheck = 0;
}

static u16 seed() { return u16(tcTime()); }

// 주인공과 맞닿은 인물에게 말을 건다. 없으면 -1을 남긴다
static i16 talkNear(i16 result) {
    xys();
    const Cells w = walls() + u16(v::xy);
    static const int look[4] = {5, 7, 3, 1};
    const int at[4] = {1, -1, v::d, -v::d};
    for (int k = 0; k < 4; k++) {
        if (w[at[k]] < v::firds || w[at[k]] >= v::firdsEnd) continue;
        const i16 i = i16(w[at[k]] - v::firds);
        const u16 cell = v::xyluni[i];
        const i16 step = v::lunipd[i];
        const i16 x = i16((cell % v::d - v::a) * 40 + v::lunix[i] * (1 - step) + 40 - v::lunix[i] * step);
        const i16 y = i16((cell / v::d - v::b) * 30 + v::luniy[i] * (1 - step) + 30 - v::luniy[i] * step);
        putimage(x, y, v::bak0(i + 1), COPY_PUT);
        u8* pic = luniPic(i) + look[k] * SPR;
        p_imag(x, y, pic, pic + SPR_MASK, 0);
        pagecopy(0, 0, 0, 0);
        mkluni(events()[cell], tiles()[cell], x, y);
        return speak_line(x, y, i);
    }
    speak_w(v::x - 70, v::y + 50, v::x + 70, v::y + 70, 9, 3, 1);
    return result;
}

static void music(bool on) { on ? playsong(-1, v::bigptr3) : stopsong(); }

// 메뉴에서 고른 일이 맵을 떠나는 것이면 true. next는 다음 맵
static bool menu(i16 map, i16& next) {
    if (v::key != v::keyss && v::mok != 1) return false;
    if (win_s(104, 100) >= 0) return false;
    if (v::mok == 7) next = 0;
    else if (v::mok == 10) next = v::opwt;
    else v::aa = v::xy, next = map;
    return true;
}

// 출구로 나가면 설 칸. 원본 자료에는 벽 속에 떨어져 갇히는 출구가 셋 있어 옆의 멀쩡한 칸으로 바꾼다
static i16 landing(u16 map, int exit) {
    static const struct { u8 map, exit; i16 cell; } fixes[] = {
        {54, 2, 487},    // 구덩이 → 맵 48. 원본은 0
        {56, 7, 1240},   // 구덩이 → 맵 52. 원본은 0
        {121, 0, 1529},  // 계단 → 맵 120. 원본은 1599
    };
    for (const auto& f : fixes)
        if (f.map == map && f.exit == exit) return f.cell;
    return v::wlcome[exit];
}

// 맵을 걸어다닌다. 다음에 갈 맵 번호를 돌려준다. 0은 게임 끝, 255는 전멸
u16 walk_0(u16 map) {
    const WaitFor waiting({Waiting::Walk});
    i16 next = 0, result = 0;
    auto leave = [&] {
        v::walk_pd = 0;
        for (int i = 0; i < 12; i++) v::lunipd[i] = -1;
        colorp(16, 0, 0, 4);
        v::key = 0, v::mok = 0;
        return u16(next);
    };
    auto event = [] {  // 이 자리에서 일어나는 이야기
        callGame(ds<FP>(u16(0xCE + v::lovepd * 4)));
        v::progress++;
        return i8(v::walk_pd) < 0;
    };
    if (v::migi == 0x3F00) v::rate = 0;
    if (v::mouins) samuxy(320, 180);
    if (v::rate) {
        if (v::dice < v::OP(0)[4]) v::rate = v::rate / 2;
        if (v::rate > 24) v::rate -= 10;
    }
    get();
    while (v::mok != 7) {
        v::mlx = v::x, v::mly = v::y;
        xys();
        v::time0 = u16(biosTicks());
        gHost->walking();
        a_men();
        if (menu(i16(map), next)) return leave();
        if (v::mok == 8 || v::mok == 9) music(v::mok == 9);
        else if (v::mok == 5 || v::key == 0x2064) {  // D: 살펴본다
            if (v::key == 0x2064) pagecopy(0, 0, 0, 0);
            speak_w(120, 200, 0, 0, 0x27, 14, 1);
            const u8 ev = events()[u16(v::xy)];
            if (ev >= 25 && ev < 35) bagpop(ev - 25);
            else if (ev >= 35 && ev < 45) result = gknpop(i8(ev - 35));
            else speak_w(120, 200, 0, 0, 0x28, 14, 1);
        }
        if (v::key == 0x1474 || v::mok == 4) {  // T: 말을 건다
            if (v::mok != 5) setactivepage(1 - v::page), pagecopy(0, 0, 0, 1 - v::page);
            if (v::wvo == 1) result = i8(talkNear(result));
            else speak_w(v::x - 70, v::y + 50, v::x + 70, v::y + 70, 9, 3, 1);
        }
        if (result == 1) return next = v::lunix[0], leave();
        if (result == 2 && event()) return next = v::lunix[0], leave();
        v::mok = 0, v::key = 0;
        if (v::x == 320 && v::y == 180) moveAll();
        else {
            const i16 sx = i16(v::x - 320), sy = i16(v::y - 180);
            const u16 dx = u16(sx < 0 ? -sx : sx), dy = u16(sy < 0 ? -sy : sy);
            v::aa = v::a, v::bb = v::b;
            if (v::x > 320 && dx >= dy) {
                v::vd = 6;
                if (u16(v::a) < u16(v::d - 14)) v::a++;
            } else if (v::x < 320 && dy <= dx) {
                v::vd = 4;
                if (v::a) v::a--;
            } else if (v::y > 180 && dx < dy) {
                v::vd = 0;
                if (u16(v::b) < u16(v::s - 9)) v::b++;
            } else if (v::y < 180 && dx < dy) {
                v::vd = 2;
                if (v::b) v::b--;
            }
            v::x = 320, v::y = 180;
            xys();
            const u16 a = u16(v::a), b = u16(v::b), pa = u16(v::pd_a), pb = u16(v::pd_b);
            const u8 when = v::walk_pd;
            if ((when == 1 && a == pa && b == pb) || (when == 2 && a <= pa) || (when == 3 && a >= pa) || (when == 4 && b <= pb) || (when == 5 && b >= pb)) {
                walls()[cellAt(v::aa, v::bb)] = v::pdna;
                if (event()) return next = v::lunix[0], leave();
            }
            if (v::ftcheck == 1) {
                // 원본은 언제나 주인공이 지금 선 칸으로 돌아온다. 맵 28의 이야기(lato)를 윗방에서 시작하면
                // 그 칸이 벽 속이라 갇히므로, 그때만 장면이 정해 둔 자리(aa)를 쓴다
                const i16 at = i16(cellAt(v::a, v::b));
                if (walls()[at] < 18) v::aa = at;
                return next = i16(map), leave();
            }
            const u8 wall = walls()[u16(v::xy)];
            if (wall < 18 && ((wall != 7 && wall != 9) || v::vd != 0)) {
                if (wall > 9 && v::exits[wall - 10]) {
                    next = v::exits[wall - 10];
                    v::aa = landing(map, wall - 10);
                    v::exitss = v::exits_x[wall - 10];
                    return leave();
                }
            } else v::a = v::aa, v::b = v::bb;
            // 한쪽만 막힌 칸에서 나가는 것도 막는다
            if ((v::pdna == 7 && v::vd == 2) || (v::pdna == 8 && v::vd == 0) || v::pdna == 9) v::b = v::bb;
            if (v::a != v::aa || v::b != v::bb) {
                walls()[cellAt(v::aa, v::bb)] = v::pdna;
                v::pdna = walls()[u16(v::xy)];
                walls()[u16(v::xy)] = 18;
            }
            msetactivepage(v::page);
            movepage1(1);
            if (dokucheck() == -1) return next = 0xFF, leave();
            if (v::mouins) samuxy(320, 180);
            moveAll();
            if (v::rate) {
                tcSrand(seed());
                v::dice = u8(tcRand() % 100);
                if (encounter(i8(v::dice) <= v::rate, tcTime())) {
                    v::ftcheck = 1;
                    tcSrand(seed());
                    v::lunix[1] = i16(tcRand() % 10 + v::enemySet * 10);
                    return next = i16(map), v::aa = i16(cellAt(v::a, v::b)), leave();
                }
            }
        }
        v::time1 = u16(biosTicks());
        v::time2 = u16(v::time1 - v::time0);
    }
    return leave();
}

// ── 세계 지도 ──
// noFront는 배를 탄 상태: 0 배가 없는 곳, 1 배 위에 섬, 2 타고 있음. 배는 gofaxy 칸에 있다
static bool onBoat() { return cellAt(v::a, v::b) == u16(v::gofaxy); }

// 지도의 끝을 넘으면 반대쪽으로 간다
i16 jompworld() {
    i16 jumped = 1;
    if (v::a == 0) v::a = v::d - 15;
    else if (v::d - 14 == v::a) v::a = 1;
    else jumped = 0;
    if (v::b == 0) v::b = v::s - 11;
    else if (v::s - 10 == v::b) v::b = 1;
    else return jumped;
    return 1;
}

void ditoworld() {
    v::x = 320, v::y = 180;
    msetactivepage(1);
    dito1();
    get();
    getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
    hero();
    setvisualpage(1);
    pagecopy(0, 0, 0, 1);
    setvisualpage(0);
    msetactivepage(0);
    v::aa = v::a, v::bb = v::b;
}

void mra_0() {
    v::xyluni[0] = u16((v::b + 3) * v::d + v::a + 5);
    v::ptime = 0;
    v::dtbm[0] = 1, v::dtbm[1] = 1, v::dtbm[2] = 0, v::dtbm[3] = 6;
    v::wvo = 0;
    v::p_luni[0] = 0;
    openpt(1, 1, v::bigptr1);
    openpt(1, 0, v::bigptr0);
    openpt(1, 7, v::bigptr4);
    openpt(1, 8, v::bigptr4 + 32000);
    openpt(6, 9, v::bigptr3 + 0x84D0);
    openpt(0, 3, v::bigptr0 + 32000);
    v::a = i16(v::aa % v::d - 7);
    v::b = i16(v::aa / v::d - 5);
    v::aa = v::a;
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    if (v::ftcheck == 0) xys(), faceAway(5, 256);
    const u8 ev = events()[u16(v::xy)], tile = tiles()[u16(v::xy)];
    if (v::noFront < 2) fnaop(0);
    if (v::exitss != 3) getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]), hero();
    if (ev == 1) putbbm(v::x, v::y, v::puter[1] + tile * 600, 1 - v::page);
    else if (ev > 1) p_imag(v::x, v::y, v::puter[9] + (ev - 2) * SPR, v::puter[9] + ((ev - 2) * SPR + SPR_MASK), 0);
    if (v::mouins) samuxy(320, 180);
    v::ftcheck = 0;
    colorp(16, 100, 0, 2);
    if (v::exitss == 3) jumpup(1);
    v::exitss = 0;
}

// 세워 둔 배를 그린다
void fnaop(i16 mode) {
    if (mode < 0) return;
    const u16 cx = u16(u16(v::gofaxy) % v::d), cy = u16(u16(v::gofaxy) / v::d);
    if (cx > u16(v::a + 13) || cx < u16(v::a) || cy > u16(v::b + 9) || cy < u16(v::b)) v::p_luni[0] = 0;
    else if (v::p_luni[0] == 0) {
        v::p_luni[0] = 1;
        const i16 x = i16((cx - v::a) * 40 + 40), y = i16((cy - v::b) * 30 + 30);
        cgetimage(x, y, x + 39, y + 29, v::bak0(1));
        const FP img = v::puter[2] + (v::daitaybk + 64) * SPR;
        p_imag(x, y, img, img + SPR_MASK, 0);
    }
}

u16 walk_1(u16 map) {
    const WaitFor waiting({Waiting::World});
    i16 next = 0;
    auto leave = [&] {
        v::px = v::x, v::py = v::y;
        if (v::mok != 10) a_men2();
        colorp(16, 0, 0, 4);
        return u16(next);
    };
    soundput(1, -1, 80);
    get();
    while (v::mok != 7) {
        v::mlx = v::x, v::mly = v::y;
        v::time0 = u16(biosTicks());
        u8& boat = v::noFront;
        if (onBoat() && boat == 0) boat = 1;
        else if (boat == 2) {
            if (tiles()[cellAt(v::a, v::b)] != 0x29) {  // 뭍에 닿으면 내린다
                memcpy(v::bak0(1), v::bak[0], 0x25E);
                getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
                v::daitay = v::daitaybk;
                v::daitaybk = u8(v::vd);
                boat = 1;
                v::pdna = 0;
                v::gofaxy = v::xy;
            }
        } else if (boat == 1 && !onBoat()) boat = 0;
        gHost->walking();
        a_men();
        if (menu(i16(map), next)) return leave();
        if (v::mok == 8 || v::mok == 9) music(v::mok == 9);
        else if (v::mok == 5 || v::key == 0x2064) {
            if (v::key == 0x2064) pagecopy(0, 0, 0, 0);
            speak_w(120, 200, 0, 0, 0x28, 14, 1);
        } else if (v::key == 0x1474 || v::mok == 4) {
            if (v::mok != 5) msetactivepage(1 - v::page), pagecopy(0, 0, 0, 1 - v::page);
            speak_w(v::x - 70, v::y + 50, v::x + 70, v::y + 70, 9, 3, 1);
        }
        v::key = 0, v::mok = 0;
        if (v::x != 320 || v::y != 180) {
            v::aa = v::a, v::bb = v::b;
            if (v::x > 320) v::vd = 6, v::a++;
            else if (v::x < 320) v::vd = 4, v::a--;
            else if (v::y > 180) v::vd = 0, v::b++;
            else if (v::y < 180) v::vd = 2, v::b--;
            const i16 jumped = jompworld();
            v::x = 320, v::y = 180;
            xys();
            const u16 xy = u16(v::xy);
            if (boat == 1 && tiles()[xy] == 0x29) {  // 배를 타고 물로 나간다
                boat = 2;
                v::daitaybk = v::daitay;
                putimage(v::x, v::y, v::bak[0], COPY_PUT);
                memcpy(v::bak[0], v::bak0(1), 0x25E);
                v::daitay = 8;
            }
            if (boat != 2) {
                const u8 wall = walls()[xy];
                if (wall == 4) v::a = v::aa, v::b = v::bb;
                else if (wall > 4) {
                    const int gate = wall - 5;
                    if (gate != 16 || v::progress < 0x25) {
                        next = v::sheep[gate];
                        v::aa = v::sheepsy[gate];
                        if (gate != 7 && gate != 8 && gate != 17 && gate != 18) v::shxy[gate] = 1;
                        return leave();
                    }
                    walls()[xy] = 0;
                }
                if ((v::pdna == 1 && v::vd == 2) || (v::pdna == 2 && v::vd == 0) || v::pdna == 3) v::b = v::bb;
                if (v::a != v::aa || v::b != v::bb) v::pdna = walls()[xy];
            }
            if (jumped == 1) ditoworld();
            else msetactivepage(v::page), movepage1(1);
            if (!onBoat() && boat == 0) fnaop(1);
            if (v::mouins) samuxy(320, 180);
            if (dokucheck() == -1) return next = 0xFF, leave();
            xys();
            if (v::migi != 0x3F00) {
                const u8 land = v::puter[3][u16(v::xy)];  // 땅의 종류마다 적이 나올 확률이 다르다
                v::dice = u8(tcRand() % 100);
                if (encounter(i8(v::dice) <= ds<u8>(u16(0x164 + land)) - 1, u32(gSteps))) {
                    v::ftcheck = 1;
                    tcSrand(seed());
                    v::lunix[1] = i16(tcRand() % 10 + (land - 1) * 10 + 500);
                    return v::aa = v::xy, next = i16(map), leave();
                }
            }
        }
        v::time1 = u16(biosTicks());
        v::time2 = u16(v::time1 - v::time0);
    }
    return leave();
}

bool encounter(bool met, u32 dice) {
    static int turn = 0;
    static u32 skipped = 0;
    gSteps++;
    if (!met) return false;
    if (const int n = gCheat.fewer; n > 1) {  // n번에 한 번만 만난다. 맵의 주사위는 1초 동안 같은 값이라, 지나친 1초는 끝까지 지나친다
        if (turn && dice == skipped) return false;
        if ((turn = (turn + 1) % n)) return skipped = dice, false;
    }
    return ++gEncounters, true;
}

// 독에 걸린 인물은 걸을 때마다 체력이 2씩 준다. 모두 쓰러지면 -1
i16 dokucheck() {
    i16 r = 0, down = 0;
    for (i16 i = 0; i < 5; i++) {
        if (v::OP(i)[13] == 1 && v::sexs(i, 0).max > 0) r = 1, sexscc(i, 0, -2);
        if (v::sexs(i, 0).cur == 0) down++;
    }
    if (down == 5) return -1;
    if (r == 1) colors_s(2);
    return r;
}

// 맵의 인물과 이야기한다. 1을 돌려주면 lunix[0] 맵으로 떠난다
i16 speak_line(i16 x, u16 y, i16 who) {
    const i16 top = i16((y < v::y ? y : v::y) - 90);
    x -= 120;
    auto say = [&](i16 msg, i16 color = 11) { speak_w(x, top, 0, 0, msg, color, 1); };
    if (v::opwt == 0x4C && v::progress == 14 && who == 0) return v::progress = 15, v::lunix[0] = 0x4C, 1;
    if (v::opwt == 0x4A && v::progress == 12 && who == 0) {
        for (u16 m = 0x4E2; m < u16(v::luni_sk[0]); m++) say(i16(m));
        v::progress++;
    }
    if (v::opwt > 0x6F) opentxt(1, 2);
    u8 &told52 = ds<u8>(0x8BE), &told76 = ds<u8>(0x8BD);
    if (v::opwt == 0x52 && !told52 && who == 2) {
        for (i16 m = 0x4F8; m < 0x4FE; m++) say(m);
        told52 = 1;
    } else if (v::opwt == 0x76 && !told76 && v::progress > 26) {
        for (i16 m = 0x4D6; m < 0x4E9; m++) say(m, m == 0x4D9 ? 4 : 11), told76 = 1;
    } else say(v::luni_sk[who]);
    if (v::opwt > 0x6F) opentxt(1, 0);
    const i8 job = v::lunijob[who];
    if (job > 0 && job < 5) bibmig(job - 1);
    else if (job == 5) sleeplifeup(0);
    return 0;
}

// ── 일행이 함께 걷기 (MFKMAIN) ──
static const u16 PACE = 100;
static u8* walker(int who) { return mat(v::OP(who)[7]); }

bool gKeepHero = false;

// 주인공 뒤에서 일행이 나와 양옆에 선다. base는 lunix와 배경 저장 칸의 시작 번호.
// 원본은 주인공부터 지우고 일행이 다 나온 뒤에야 다시 그려 그동안 주인공이 보이지 않는다. gKeepHero면 처음부터 세워 둔다(movesss1처럼)
void movesss(i16 base, i16 out, i16 face) {
    i16 *hx = reinterpret_cast<i16*>(&v::x), *hy = reinterpret_cast<i16*>(&v::y);
    if (gKeepHero)
        for (i8 pg : {v::page, i8(1 - v::page)}) {
            msetactivepage(pg);
            putimage(*hx, *hy, v::bak[0], COPY_PUT);
            fimg(i16(v::OP(0)[7] * 8 + (face == 0 ? 3 : face == 1 ? 1 : face == 2 ? 5 : 7)), *hx, *hy, 2);
            setvisualpage(pg);
        }
    else no_pimage(v::x, v::y, v::bak[0]);
    for (int i = 4; i > 0; i--) {
        if (!v::sexs(i, 0).max) continue;
        i16 &x = v::lunix[base + i - 1], &y = v::luniy[base + i - 1];
        u8* save = v::bak0(i + base);
        x = *hx, y = *hy;
        getimage(x, y, x + 39, y + 29, save);
        walk_up(&x, &y, i16((i + 1) / 2 * 4 + 1), walker(i), save, i16(out * 2 + i % 2), PACE);
        walk_up(&x, &y, 0, walker(i), save, face, PACE);
        v::sxy[base + i] = {v::lunix[base - i - 1], v::luniy[base - i - 1]};  // 원본의 첨자 실수
    }
    walk_up(hx, hy, 0, walker(0), v::bak[0], face, PACE);
}

// 한 명이 (toX, toY)로 간다. 세로로 먼저
static void gather(i16& x, i16& y, int who, u8* save, i16 toX, i16 toY, u16 pace) {
    i16 dy = i16((toY - y) / 7);
    if (dy) walk_up(&x, &y, i16(abs(dy) + 1), walker(who), save, dy >= 0, pace);
    i16 dx = i16((toX - x) / 10);
    if (dx) walk_up(&x, &y, i16(abs(dx) + 1), walker(who), save, dx < 0 ? 2 : 3, pace);
}

// 일행이 다시 주인공에게 모인다
void movelll(i16 base, i16 face) {
    i16 *hx = reinterpret_cast<i16*>(&v::x), *hy = reinterpret_cast<i16*>(&v::y);
    const i16 dy = i16(180 - *hy), up = i16(abs(dy) / 7);
    if (up > 0) walk_up(hx, hy, up + 1, walker(0), v::bak[0], dy >= 0, PACE);
    const i16 dx = i16(u16(320 - v::x) / 10);
    if (dx) walk_up(hx, hy, dx + 1, walker(0), v::bak[0], 3, PACE);
    no_pimage(v::x, v::y, v::bak[0]);
    v::x = 320, v::y = 180;
    getimage(320, 180, 359, 209, v::bak[0]);
    walk_up(hx, hy, 0, walker(0), v::bak[0], face, PACE);
    for (int i = 1; i < 5; i++) {
        if (!v::sexs(i, 0).max) continue;
        i16 &x = v::lunix[base + i - 1], &y = v::luniy[base + i - 1];
        gather(x, y, i, v::bak0(i + base), 320, 180, 200);
        no_pimage(x, y, v::bak0(i + base));
    }
    walk_up(hx, hy, 0, mat(v::daitay), v::bak[0], face, PACE);
}

// movesss와 movelll의 컷신용. 위치를 sxy에 둔다
void movesss1(i16 out, i16 face) {
    for (int i = 4; i > 0; i--) {
        if (!v::sexs(i, 0).max) continue;
        Point& p = v::sxy[i];
        p = v::sxy[0];
        getimage(p.x, p.y, p.x + 39, p.y + 29, v::bak0(i));
        walk_up(&p.x, &p.y, i16((i + 1) / 2 * 4 + 1), walker(i), v::bak0(i), i16(out * 2 + i % 2), PACE);
        walk_up(&p.x, &p.y, 0, walker(i), v::bak0(i), face, PACE);
    }
    if (v::sexs(0, 0).max) walk_up(&v::sxy[0].x, &v::sxy[0].y, 0, walker(0), v::bak[0], face, 0);
}

void movelll1(i16 face) {
    for (int i = 4; i >= 0; i--) {
        if (!v::sexs(i, 0).max) continue;
        const Point to = i < 1 ? Point{320, 180} : v::sxy[0];
        gather(v::sxy[i].x, v::sxy[i].y, i, v::bak0(i), to.x, to.y, PACE);
        if (i > 0) no_pimage(v::sxy[i].x, v::sxy[i].y, v::bak0(i));
    }
    v::x = 320, v::y = 180;
    putimage(v::sxy[0].x, v::sxy[0].y, v::bak[0], COPY_PUT);
    msetactivepage(v::page);
    putimage(v::sxy[0].x, v::sxy[0].y, v::bak[0], COPY_PUT);
    getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
    msetactivepage(1 - v::page);
    walk_up(reinterpret_cast<i16*>(&v::x), reinterpret_cast<i16*>(&v::y), 0, mat(v::daitay), v::bak[0], face, PACE);
}

// 전멸. 저장이 있으면 불러오게 하고, 없으면 여기서 끝난다
void gameover(i16 final) {
    soundput(24, -1, 100);
    barcopy();
    const i16 a = bigcomi(0x4B, v::bigptr0);
    bigcomi(0x4C, v::bigptr0 + a);
    const i16 b = bigcomi(0x4D, v::bigptr1);
    bigcomi(0x4E, v::bigptr1 + b);
    putimage(40, 45, v::bigptr0, COPY_PUT);
    putimage(282, 120, v::bigptr0 + a, COPY_PUT);
    p_imag(107, 121, v::bigptr1, v::bigptr1 + b, 0);
    colorp(16, 100, 0, 2);
    const i16 have = saveload(0, 2);
    dlkey(100);
    if (final != 0 || have < 0) {
        const WaitFor waiting({Waiting::Key});
        for (;;) delay(100), gHost->over(false);  // 원본은 여기서 멈춘다
    }
    saveloadwin(1, 40, 50, 1);
    colorp(16, 0, 0, 2);
    pagecopy(0, 0, 0, 1);
}
