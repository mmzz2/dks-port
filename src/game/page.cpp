#include "game.h"

// 화면을 한 칸 밀 때는 반 칸씩 두 번 움직인다. movepage0이 앞 반 칸, movepage가 뒤 반 칸이다.
// pagemove로 겹치는 부분을 옮기고 새로 드러난 줄만 타일로 채운다
struct Scroll {
    i16 l, g, n, pz;
    int heroX, heroY;  // 주인공의 화면 위치 변화
    i8 bbx, bby;       // 그릴 칸의 오른쪽 아래
    int left, top;     // 그릴 칸의 왼쪽 위
    u8 wig, wigs, hig, higs;
    i8 hgx, hgy;
};

static void drawEdge(const Scroll& s, i8 page) {
    v::pz = s.pz;
    v::bbx = s.bbx, v::bby = s.bby;
    v::mbx = v::a + s.left, v::mby = v::b + s.top;
    v::wig = s.wig, v::wigs = s.wigs, v::hig = s.hig, v::higs = s.higs;
    v::hgx = s.hgx, v::hgy = s.hgy;
    pagemove(s.l, s.g, s.n, page == 1 ? 0 : 1, s.pz);
    // 원본은 부호 없이 비교하므로 0에서 끝나지 않는다. 음수에서 멈추는 것만 다르다
    for (v::my = v::bby + v::b; v::my >= 0 && u16(v::my) >= u16(v::mby); v::my--)
        for (v::mx = v::bbx + v::a; v::mx >= 0 && u16(v::mx) >= u16(v::mbx); v::mx--) {
            v::dtw = v::puter[0][v::d * v::my + v::mx];
            putbbm1((v::mx - v::a) * 40 + v::hgx + 40, (v::my - v::b) * 30 + v::hgy + 30, v::puter[1] + v::dtw * 600, v::wig, v::hig, v::wigs, v::higs, page);
        }
}

static int direction() {  // 0 왼쪽 1 오른쪽 2 위 3 아래 4 그대로
    const u16 a = u16(v::a), aa = u16(v::aa), b = u16(v::b), bb = u16(v::bb);
    return a < aa ? 0 : a > aa ? 1 : b < bb ? 2 : b > bb ? 3 : 4;
}

void movepage0() {
    static const Scroll table[4] = {{0, 2, 299, 0x44, 16, 0, 0, 9, 0, 0, 30, 0, 2, 2, 0, 0},
                                    {2, 0, 299, 0x44, -16, 0, 13, 9, 13, 0, 30, 0, 2, 5, 24, 0},
                                    {0, 0x4B0, 0x11C, 0x46, 0, 15, 13, 0, 0, 0, 30, 15, 5, 5, 0, -15},
                                    {0x4B0, 0, 0x11C, 0x46, 0, -15, 13, 9, 0, 9, 15, 0, 5, 5, 0, 15}};
    static const i8 facing[4] = {4, 6, 2, 0};
    if (v::a == 0) v::a = 1;
    if (u16(v::d) <= u16(v::a + 13)) v::a = v::d - 13;
    if (u16(v::s) <= u16(v::b + 9)) v::b = v::s - 9;
    v::px = 320, v::py = 180;
    int dir = direction();
    if (dir == 4) {
        pagecopy(0, 0, 0, 0);
        v::mlx = v::x, v::mly = v::y;
        return;
    }
    const Scroll& s = table[dir];
    v::vd = facing[dir];
    v::l = s.l, v::g = s.g, v::n = s.n;
    v::mlx = v::x + s.heroX, v::mly = v::y + s.heroY;
    drawEdge(s, 1);
}

void movepage() {
    static const Scroll table[4] = {{0, 3, 299, 0x43, 24, 0, 0, 9, 0, 0, 30, 0, 3, 5, 0, 0},
                                    {3, 0, 299, 0x43, -24, 0, 13, 9, 13, 0, 30, 0, 3, 3, 16, 0},
                                    {0, 0x4B0, 0x11C, 0x46, 0, 15, 13, 0, 0, 0, 15, 0, 5, 5, 0, 0},
                                    {0x4B0, 0, 0x11C, 0x46, 0, -15, 13, 9, 0, 9, 30, 15, 5, 5, 0, 0}};
    int dir = direction();
    if (dir == 4) return;
    v::px = v::x + table[dir].heroX, v::py = v::y + table[dir].heroY;
    drawEdge(table[dir], 0);
}

void movepage1(i16 hero) {
    movepage0();
    a_men1(hero);
    delay(v::movdy);
    movepage();
    msetactivepage(1 - v::page);
    if (hero) a_men2();
    setvisualpage(1 - v::page);
    delay(v::movdy);
}

void pagemoves(i16 dir, i16 hero) {
    v::aa = v::a, v::bb = v::b;
    if (dir == 0) v::b--;
    else if (dir == 1) v::b++;
    else if (dir == 2) v::a--;
    else if (dir == 3) v::a++;
    msetactivepage(v::page);
    movepage1(hero);
    msetactivepage(1 - v::page);
    if (hero) return;
    if (dir == 0) v::sxy[0].y += 30;
    else if (dir == 1) v::sxy[0].y -= 30;
    else if (dir == 2) v::sxy[0].x += 40;
    else if (dir == 3) v::sxy[0].x -= 40;
}

// 주인공보다 앞에 있는 그림. 이벤트 1은 타일을 다시 덮고, 2~24는 전경 그림
static void front(int ev, int tile, i16 x, i16 y, i8 page) {
    if (ev == 1) putbbm(x, y, v::puter[1] + tile * 600, page);
    else if (ev > 1 && ev < 25) p_imag(x, y, v::puter[9] + (ev - 2) * SPR, v::puter[9] + ((ev - 2) * SPR + SPR_MASK), 0);
}
static u16 heroCell(i16 a, i16 b) { return u16(b * v::d + a + v::d * 5 + 7); }

void a_men1(i16 hero) {
    int ev = 0, evOld = 0, tile = 0, tileOld = 0;
    if (v::opwt != 0xFF) {
        u16 now = heroCell(v::a, v::b), old = heroCell(v::aa, v::bb);
        ev = v::puter[8][now], evOld = v::puter[8][old];
        tile = v::puter[0][now], tileOld = v::puter[0][old];
    }
    if (hero) {
        putimage(v::mlx, v::mly, v::bak[0], COPY_PUT);
        getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
        fimg(v::daitay * 8 + v::vd, v::x, v::y, 2);
        if (v::noFront != 2 && v::opwt != 0xFF) {
            front(evOld, tileOld, v::mlx, v::mly, v::page);
            front(ev, tile, (v::a - v::aa) * 40 + v::mlx, (v::b - v::bb) * 30 + v::mly, v::page);
        }
    }
    setvisualpage(v::page);
}

void a_men2() {
    int ev = 0, tile = 0;
    if (v::opwt != 0xFF) {
        u16 now = heroCell(v::a, v::b);
        ev = v::puter[8][now], tile = v::puter[0][now];
    }
    putimage(v::px, v::py, v::bak[0], COPY_PUT);
    getimage(v::x, v::y, v::x + 39, v::y + 29, v::bak[0]);
    fimg(v::daitay * 8 + v::vd + 1, v::x, v::y, 2);
    if (v::noFront != 2 && v::opwt != 0xFF) front(ev, tile, v::x, v::y, 1 - v::page);
}

// 맵 한 장을 준비한다: 맵 정보(LBR7), 동행 인물(LBR8), 함정(LBR9), 타일과 이벤트
void openwalk(i16 n) {
    static const u8 steps[5] = {10, 8, 1, 0, 0};
    memcpy(v::vocs, steps, 5);
    vocpop(-1);
    auto read = [](FP f, u16 at, u16 size, u16 count = 1) { tcFread(&ds<u8>(at), size, count, f); };
    FP f = tcFopen("lbr7", "rb");
    tcFseek(f, i16(n * 70), 0);
    read(f, 0x2488, 6), read(f, 0x248E, 6), read(f, 0x32DB, 8), read(f, 0x3118, 8), read(f, 0x712, 4);
    ds<u8>(0x324A) = u8(tcFgetc(f));
    v::gcho = tcFgetc(f);
    read(f, 0x31E8, 8), read(f, 0x32D4, 7), read(f, 0x31D6, 8, 2), read(f, 0x3152, 5);
    tcFclose(f);
    get();
    if (v::wvo == 1) {
        get();
        f = tcFopen("lbr8", "rb");
        tcFseek(f, u16(ds<i8>(0x3119) * 0xE0), 0);
        for (int i = 0; i < 8; i++) v::sexs_p[i] = tcFgetc(f);
        read(f, 0x31F0, 12), read(f, 0x32E3, 12), read(f, 0x2438, 12), read(f, 0x323E, 12), read(f, 0x32EF, 12);
        // 진행 단계별로 여섯 벌이 있고, 지금 단계에 맞는 것을 고른다
        u8 pick[6];
        tcFread(pick, 6, 1, f);
        auto choose = [&](i32 skip, int k) { tcFseek(f, skip, 1), read(f, 0x32B6, 12, 2), v::lunisss = pick[k]; };
        u8 until = u8(tcFgetc(f));
        if (until == 0 || v::progress < until) choose(5, 0);
        else {
            get();
            for (int i = 0; i < 5; i++) {
                until = u8(tcFgetc(f));
                if (until && v::progress < until) {
                    choose((i + 1) * 24 + 4 - i, i + 1);
                    break;
                }
                if (until == 0) {
                    choose(i * 24 + 4 - i, i);
                    break;
                }
            }
        }
        tcFclose(f);
        openbd(0);
    }
    if (ds<u8>(0x311A) == 1) {
        get();
        f = tcFopen("lbr9", "rb");
        tcFseek(f, ds<i8>(0x311B) * 0xB8, 0);
        read(f, 0x817, 40), read(f, 0x840, 40, 2), read(f, 0x3282, 20), read(f, 0x890, 20, 2), read(f, 0x324B, 4);
        tcFclose(f);
    }
    openpt(u8(v::dtbm[1]), 1, v::bigptr1);
    openpt(u8(v::dtbm[0]), 0, v::bigptr4);
    openpt(u8(v::dtbm[0]), 7, v::bigptr4 + 7000);
    openpt(u8(v::dtbm[0]), 8, v::bigptr4 + 14000);
    openpt(u8(v::dtbm[3]), 9, v::bigptr4 + 21000);
    v::a = i16(u16(v::aa) % v::d - 7);
    v::b = i16(u16(v::aa) / v::d - 5);
    v::aa = v::a;
}
