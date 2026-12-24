// 오프닝 마지막 장면: 수녀원에 떨어진 주인공 (MFKDEMO)
#include "game.h"

namespace {
enum Dir { DOWN, UP, LEFT, RIGHT, STAY };

struct Nuns {  // 수녀 다섯. 배경은 bak0(1)~bak0(5)에 저장한다
    Point now[5], old[5];
    int facing[5] = {};

    void put(int i, int set, int pic) const {
        const FP p = v::puter[3] + (set * 0x17A0 + pic * SPR);
        p_imag(now[i].x, now[i].y, p, p + SPR_MASK, 0);
    }
    // 한 걸음씩 옮겨 그린다. special번만 다른 그림 묶음을 쓴다
    template <class F>
    void step(int frame, int special, int dy, F dirOf) {
        for (int i = 0; i < 5; i++) {
            putimage(old[i].x, old[i].y, v::bak0(i + 1), COPY_PUT);
            old[i] = now[i];
            if (int dir = dirOf(i); dir != STAY) {
                facing[i] = dir;
                if (dir == DOWN) now[i].y += i16(dy);
                else if (dir == UP) now[i].y -= i16(dy);
                else now[i].x += dir == LEFT ? -10 : 10;
            }
            getimage(old[i].x, old[i].y, old[i].x + 39, old[i].y + 29, v::bak0(i + 1));
            put(i, i == special, facing[i] * 2 + frame);
        }
    }
};
}  // namespace

void soudoa() {
    static const i16 magic[6] = {48, 19, 87, 49, 48, 87};
    v::vocs[0] = 1, v::vocs[1] = 7, v::vocs[2] = 3;
    vocpop(-1);
    memcpy(v::motsize, magic, sizeof magic);
    v::a = 16, v::b = 23;
    v::x = 320, v::y = 180;
    v::sexs_p[0] = 4, v::sexs_p[1] = 6, v::sexs_p[2] = 0;
    for (int i = 8; i < 15; i++) v::sexs_p[i] = i16(i);
    v::sexs_p[15] = 0;
    ds<i16>(0x3160) = 0;
    v::tileExtra = 0;
    openmds(v::bigptr0 + 40000);
    openpt(3, 1, v::bigptr1);
    openpt(3, 0, v::bigptr4);
    openbd(0);
    openpt(0, 5, v::bigptr0 + 30000);
    const FP body = v::puter[5], bg = v::bak[0], buf = v::bigptr4 + 20000;
    const i16 x = i16(v::x), y = i16(v::y);
    Nuns nuns;
    const Point places[5] = {{x, y}, {i16(x - 160), i16(y + 30)}, {i16(x - 80), i16(y + 60)}, {i16(x + 200), i16(y + 30)}, {i16(x - 40), i16(y + 90)}};
    Point hero = {500, 30};
    auto heroPut = [&](int pic) { p_imag(hero.x, hero.y, body + pic * SPR, body + (pic * SPR + SPR_MASK), 0); };
    auto heroSave = [&] { getimage(hero.x, hero.y, hero.x + 39, hero.y + 29, bg); };

    dito1();
    msetactivepage(v::page);
    for (int i = 0; i < 5; i++) {
        nuns.now[i] = nuns.old[i] = places[i];
        getimage(places[i].x, places[i].y, places[i].x + 39, places[i].y + 29, v::bak0(i + 1));
        nuns.put(i, i == 0, i);
    }
    setvisualpage(0);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    soundput(4, -1, 70);
    colorp(16, 100, 0, 4);
    i8 frame = 0;
    for (int t = 0; t < 10; t++) {
        frame = i8(1 - frame);
        msetactivepage(frame);
        nuns.step(frame, 0, 5, [&](int i) {
            static const struct { int t, who, dir; } moves[] = {{2, 0, RIGHT}, {4, 1, UP}, {4, 2, UP}, {5, 2, LEFT}, {5, 0, DOWN}, {6, 3, RIGHT}, {6, 1, LEFT}, {7, 4, UP}};
            for (auto& m : moves)
                if (m.t == t && m.who == i) return m.dir;
            return int(STAY);
        });
        setvisualpage(frame);
        delay(500);
    }

    // 주인공이 하늘에서 떨어진다
    heroSave();
    heroPut(0);
    vocpop(3);
    Point back = {0, 0};
    for (int t = 0; t < 18; t++) {
        frame = i8(1 - frame);
        msetactivepage(frame);
        putimage(hero.x + back.x, hero.y + back.y, bg, COPY_PUT);
        heroSave();
        hero.x -= 5, hero.y += 10;
        back = {5, -10};
        heroPut(0);
        setvisualpage(frame);
        delay(10);
    }
    pagecopy(0, 0, 0, 1 - v::page);
    vocpop(1);
    ditsin(1, 5, 100, 2);
    airs_1(hero.x + 40, hero.y - 20, buf, 3, 0);
    setvisualpage(1);
    msetactivepage(0);
    for (int i = 0; i < 5; i++) {
        const FP p = body + (i == 0 ? 2 : 3) * SPR;
        const Point& q = nuns.now[i];
        putimage(q.x, q.y, v::bak0(i + 1), COPY_PUT);
        p_imag(q.x, q.y - 5, p, p + SPR_MASK, 0);
    }
    setvisualpage(0);
    Point* n = nuns.now;
    speak_w(n[0].x - 30, n[0].y - 50, n[0].x + 30, n[0].y - 30, 0x209, 3, 0);
    walk_up(&hero.x, &hero.y, 0, body + SPR, bg, 5, 100);
    walk_up(&n[0].x, &n[0].y, 0, v::puter[3] + 0x17A0, v::bak0(1), 1, 50);
    talkpop(n[0].x, n[0].y - 30, 4, 0, bg + 0x154E);
    walk_up(&n[1].x, &n[1].y, 0, v::puter[3], v::bak0(2), 3, 50);
    walk_up(&n[2].x, &n[2].y, 0, v::puter[3], v::bak0(3), 0, 50);
    walk_up(&n[3].x, &n[3].y, 0, v::puter[3], v::bak0(4), 2, 50);
    walk_up(&n[4].x, &n[4].y, 0, v::puter[3], v::bak0(5), 0, 50);
    delay(800);
    talkpop(n[0].x, n[0].y - 30, 0, 3, bg + 0x154E);

    // 정신을 차리고 일어난다
    msetactivepage(1);
    putmark(hero.x, hero.y, body + (SPR + SPR_MASK), 11);
    frame = 0;
    for (int i = 0; i < 4; i++) frame = i8(1 - frame), setvisualpage(frame), delay(500);
    msetactivepage(1);
    heroPut(1);
    msetactivepage(0);
    setvisualpage(0);
    auto wonder = [&] {
        talkpop(hero.x + 20, hero.y - 30, 5, 2, bg + 0x1092);
        delay(1500);
        talkpop(hero.x + 20, hero.y - 30, 0, 3, bg + 0x1092);
    };
    wonder();
    walk_up(&hero.x, &hero.y, 3, v::puter[2], bg, 1, 550);

    // 기를 뿜는다. 그림 네 벌을 앞으로 밀어내며 겹쳐 지운다
    int at = 0;
    for (i16 i = 0; i < 8; i++) {
        const FP dst = v::bigptr4 + (at - 0x63C0);
        const i16 size = bigcomi(0x24 + i, dst);
        v::ftr[i] = dst;
        at += size;
    }
    vocpop(2);
    frame = 0;
    Point p0 = {0, 0}, p1 = {0, 0}, p2 = {0, 0};  // 가장 앞, 그다음, 그다음
    auto push = [](Point& p) { p.x -= 8, p.y -= 10; };
    for (int t = 0; t < 4; t++) {
        const Point origin = {hero.x, i16(hero.y - 10)};
        const FP pic = v::ftr[t * 2];
        frame = i8(1 - frame);
        if (t == 0) p0 = origin;
        else push(p0);
        if (t == 1) p1 = origin;
        else if (t > 1) push(p1);
        if (t == 2) vocpop(1), p2 = origin;
        else if (t > 2) push(p2);
        msetactivepage(frame);
        if (t > 1) putimage(p2.x, p2.y, buf, COPY_PUT);
        if (t) getimage(p1.x, p1.y, pic[0] + p1.x, pic[2] + p1.y, buf);
        p_imag(p0.x, p0.y, pic, v::ftr[t * 2 + 1], 0);
        if (t) heroPut(4);
        setvisualpage(frame);
        delay(u16(t * 20 + 400));
    }
    putmark(p0.x, p0.y, v::ftr[7], 11);
    setactivepage(1 - frame);
    putimage(p1.x, p1.y, buf, COPY_PUT);
    getimage(p0.x, p0.y, v::ftr[6][0] + p0.x, v::ftr[6][2] + p0.y, buf);
    setvisualpage(1 - frame);
    msetactivepage(i8(frame));
    putimage(p0.x, p0.y, buf, COPY_PUT);
    setvisualpage(frame);
    i16 up = 0;
    for (int i = 0; i < 2; i++) {
        frame = i8(1 - frame);
        msetactivepage(frame);
        putimage(hero.x, hero.y + up, bg, COPY_PUT);
        heroSave();
        hero.y += 5, up = -5;
        heroPut(frame + 4);
        setvisualpage(frame);
        delay(400);
    }
    pagecopy(0, 0, 0, 1 - v::page);
    wonder();
    walk_up(&hero.x, &hero.y, 0, body + 6 * SPR, bg, 5, 100);

    // 수녀들이 모여든다
    for (int t = 0; t < 24; t++) {
        frame = i8(1 - frame);
        msetactivepage(frame);
        nuns.step(frame, 4, 7, [&](int i) -> int {
            switch (i) {
                case 0: return t < 8 ? RIGHT : t < 12 ? DOWN : STAY;
                case 1: return t < 4 ? DOWN : t < 23 ? RIGHT : STAY;
                case 2: return t < 15 ? RIGHT : STAY;
                case 3: return t < 4 ? DOWN : t < 13 ? LEFT : STAY;
                default: return t < 2 ? DOWN : t < 13 ? RIGHT : t < 14 ? UP : STAY;
            }
        });
        setvisualpage(frame);
        delay(60);
    }
    speak_w(n[0].x - 70, n[0].y - 50, n[0].x + 70, n[0].y - 30, 0x22D, 4, 0);
    speak_w(hero.x - 65, hero.y - 30, hero.x + 65, hero.y - 10, 0x22E, 3, 0);
    speak_w(n[0].x - 65, n[0].y - 50, n[0].x + 65, n[0].y - 30, 0x1B1, 4, 0);
    speak_w(n[0].x - 65, n[0].y - 50, n[0].x + 65, n[0].y - 30, 0x1B2, 4, 0);
    stopsong();
    colorp(16, 0, 0, 1);
}
