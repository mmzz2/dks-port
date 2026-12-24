#include <cstdlib>

#include "game.h"

// 시작 위치로 되돌리고, 대사 전투가 아니면 인물별 연출 상태를 지운다
void fitxyss() {
    for (int i = 0; i < 12; i++) {
        v::fitxy[i] = v::fgtxy[i];
        if (v::fttxt == 0) memset(&v::luni_sk[i * 4], 0, 8);
    }
}

// 능력치를 delta만큼 바꾸고 실제로 바뀐 양을 돌려준다. 체력과 마력(0, 1)은 최대치까지, 나머지는 두 배까지 오른다
i16 sexscc(i16 who, i16 k, i16 delta) {
    Stat& s = v::sexs(who, k);
    i16 old = s.cur, next = i16(old + delta);
    if (delta < 1) {
        if (next < 0) return s.cur = 0, i16(-old);
    } else {
        i16 top = k < 2 ? s.max : i16(s.max * 2);
        if (next > top) return s.cur = top, i16(top - old);
    }
    s.cur = next;
    return delta;
}

// 적 그림이 겹치거나 화면을 벗어나지 않게 자리를 맞춘다
i16 fixycheck(i16 who) {
    int count = 0, only = 0;
    for (int i = 0; i < 6; i++)
        if (v::gol[i]) count++, only = i + 5;
    if (count == 1) {
        i16 x = i16(160 - i16(rd16(v::ftr[only])) / 2);
        v::fitxy[only].x = x < 1 ? 30 : x;
        v::fitxy[only].y = 125 - (v::ftr[only][2] + 1) / 2;
        return x;
    }
    Point& p = v::fitxy[who];
    int w = v::mkfr[who][0];
    if (who > 7) {
        if (p.x + w * 8 > 248) p.x = 10;
        if (!v::gol[0] && !v::gol[1] && !v::gol[2] && w * 4 < 160) p.x = 160 - w * 4;
    }
    if (!v::gol[3] && !v::gol[4] && !v::gol[5] && who < 8) p.x = w * 4 < 160 ? 160 - w * 4 : 10;
    if ((who == 5 || who == 8) && p.y + v::ftr[who][2] + 1 < 105) p.y = 104 - v::mkfr[who][1];
    else if (who == 6 || who == 7 || who == 9 || who == 10) {
        int above = v::fitxy[who - 1].y + v::mkfr[who - 1][1];
        if (u16(p.y) <= u16(above + 1) && v::sexs(who - 1, 0).cur) p.y = above + 2;
    }
    return i16(count);
}

// 전투 그림을 읽어 배치하고 뒤의 배경을 저장한다. enemies가 0이면 아군과 이름난 적(0~4), 1이면 적 여섯(5~10)
void open_ft(i16 enemies) {
    FP pics = tcFopen("moster.0", "rb"), masks = tcFopen("moster.1", "rb");
    auto load = [](FP f, int n, FP dst) {
        tcFseek(f, n * 6, 0);
        u16 lo = u16(tcGetw(f)), hi = u16(tcGetw(f)), size = u16(tcGetw(f));
        tcFseek(f, i32(hi * 0xFFFFu + lo), 0);
        tcFread(dst, 1, size, f);
        return size;
    };
    if (enemies)
        for (int i = 0; i < 6; i++) v::motsize[i] = 0;
    if (enemies == 0) {
        int at = 0;
        for (int i = 0; i < 5; i++) {
            if (!v::sexs(i, 0).max) continue;
            int n = v::OP(i)[7];
            FP dst = i < 4 ? v::bigptr1 + at : v::bigptr2;
            u16 size = load(pics, n, dst);
            v::ftr[i] = dst;
            u16 msize = load(masks, n, dst + size);
            v::mkfr[i] = dst + size;
            at += size + msize;
            Point p = v::fitxy[i];
            getimage(p.x, p.y - 7, p.x + rd16(v::ftr[i]), p.y + v::ftr[i][2] + 3, v::bak[0] + i * 0x66E);
            fimg_1(p.x, p.y, 0, 0, i8(i), 0);
        }
    } else if (enemies == 1) {
        int at = 0x39DE;
        v::motsize[0] = 0;
        for (i16 i = 5; i < 11; i++) {
            if (v::sexs(i, 0).cur > 0) {
                int n = v::OP(i)[7];
                v::ftr[i] = v::bigptr2 + at;
                at += load(pics, n, v::ftr[i]);
                v::mkfr[i] = v::bigptr2 + at;
                at += load(masks, n, v::mkfr[i]);
                fixycheck(i);
                Point p = v::fitxy[i];
                i16 right = i16(p.x + v::mkfr[i][0] * 8), bottom = i16(p.y + v::mkfr[i][1]);
                if (i < 10) v::motsize[i - 4] = i16(imagesize(p.x, p.y, right, bottom));
                getimage(p.x, p.y, right, bottom, v::bigptr4 + v::motsize[i - 5]);
                fimg_1(p.x, p.y, 0, 0, i8(i), 0);
            }
            if (i < 10) v::motsize[i - 4] += v::motsize[i - 5];
        }
    }
    tcFclose(pics), tcFclose(masks);
}

// 전투 화면을 차린다. n은 LBR1의 편성 번호
void load_fight(i16 n) {
    v::toxs = 0, v::toys = 0, v::toxz = 639, v::toyz = 349;
    i16 background = ftpopsexe(n);
    for (int i = 0; i < 6; i++) {
        v::sexs(i + 5, 0) = {0, 0};
        if (v::gol[i] > 7) sssp(i8(i + 5), i8(v::gol[i]), 0);
        v::motsize[i] = 0;
        v::sexs(i, 12).max = v::sexs(i + 5, 12).max = 0;
    }
    fitxyss();
    colors_s(1);
    v::fitxy[6].y = v::gol[2] ? 110 : 125;
    v::fitxy[9].y = v::gol[5] ? 110 : 125;
    v::rc[8] = v::gc[8] = v::bc[8] = 30;
    v::rc[10] = 0, v::gc[10] = 38, v::bc[10] = 0;
    get();
    colorp(16, 20, 0, 8);
    setvisualpage(v::page);
    vclose();
    open_t(i8(background), 1 - v::page, 0, 640, 260);
    open_t(0, 1 - v::page, 260 * 80, 640, 90);
    vopen();
    txtput(0x1BC, 201, 287, 4, 1);
    txtput(0x1BD, 201, 307, 4, 1);
    txtput(0x1BE, 380, 287, 4, 1);
    txtput(0x1BF, 380, 307, 4, 1);
    setfillstyle(1, 0);
    bar(300, 297, 351, 312);
    txtput(0x1C0, 305, 297, 4, 1);
    get();
    setvisualpage(1 - v::page);
    colorp(16, 100, 0, 2);
    v::xyluni[0] = 0;
    open_ft(0);
    open_ft(1);
    pagecopy(0, 0, 0, 1 - v::page);
    msetactivepage(1 - v::page);
    v::key = 0;
}

// 오프닝의 전투 두 장면. 대사와 마법이 정해져 있다
void fight_s(i16 n, i8 scene) {
    soundput(0, -1, 70);
    load_fight(n);
    v::mok = 0;
    if (scene == 0) {
        speak_w(100, 30, 400, 50, 500, 5, 1);
        moho_pp(0x53, 5, 0);
        speak_w(300, 30, 500, 50, 501, 5, 1);
        speak_w(350, 30, 450, 50, 502, 5, 1);
        moho_pp(0x3C, 0, 5);
    } else if (scene == 1) {
        moho_pp(0x54, 0, 5);
        for (i16 i = 0; i < 6; i++) speak_w(i == 3 ? 250 : 200, 30, 0, 0, 0x218 + i, i == 3 ? 4 : 3, 0);
        moho_pp(0x69, 5, 0);
        speak_w(500, 30, 0, 0, 0x21E, 4, 1);
        speak_w(200, 30, 0, 0, 0x21F, 3, 0);
        speak_w(450, 30, 0, 0, 0x220, 4, 0);
        speak_w(300, 30, 0, 0, 0x221, 3, 0);
        speak_w(350, 30, 0, 0, 0x222, 3, 0);
        moho_pp(0x67, 5, 0);
        speak_w(440, 30, 600, 50, 0x223, 4, 0);
        moho_pp(0x3C, 0, 5);
        speak_w(350, 30, 0, 0, 0x224, 3, 0);
        speak_w(300, 30, 0, 0, 0x225, 3, 0);
        moho_pp(0x66, 5, 0);
        speak_w(450, 30, 0, 0, 0x226, 4, 0);
        colorl(16, 150, 0);
        sportrun(v::fitxy[0].x + 30, 0, 1, 1, 0, 0);
        colorl(16, 100, 0);
    }
    v::key = 0;
    msetactivepage(v::page);
    cleardevice();
    colorp(16, 0, 0, 1);
    stopsong();
    colore();
}

// 마법 정보(LBR6, 49바이트). mode 0은 이름만, 1은 종류를 돌려주고, 2는 체력과 마력을 쓴다(모자라면 -1)
u16 moho_p(i16 n, i16 who, i8 mode) {
    v::dtxt = n < 0x81 ? n + 0xFF : n - 0x1D;
    if (mode <= 0) return 0;
    u16 r = 0;
    FP f = tcFopen("lbr6", "rb");
    if (mode == 1) tcFseek(f, u16((n - 1) * 49), 0), r = u16(tcFgetc(f));
    else if (mode == 2) {
        r = 0xFFFF;
        u8* head = reinterpret_cast<u8*>(v::rc + 16);  // 원본이 팔레트 1의 자리를 임시로 쓴다
        tcFseek(f, u16((n - 1) * 49), 0);
        tcFread(head, 8, 1, f);
        if (head[0] <= 1) {
            tcFread(reinterpret_cast<u8*>(v::sexs_p), 4, 2, f);
            tcFseek(f, 29, 1);
            v::sexs_p[4] = tcGetw(f), v::sexs_p[5] = tcGetw(f);
            if (v::sexs_p[1] <= v::sexs(who, 1).cur || who < 0) sexscc(who, 1, -v::sexs_p[1]), sexscc(who, 0, -v::sexs_p[0]), r = 1;
        }
    }
    tcFclose(f);
    return r;
}

// 마법이나 기술 n을 쓴다. who와 target은 0~4 아군, 5~10 적. 썼으면 1
i16 moho_pp(i16 n, i16 who, i16 target) {
    struct Magic {
        i8 usable, unknown1, kind, usableNow, size, killed, unknown6, all;
        i16 cost[6];    // 체력, 마력, …, [5]는 변신할 그림
        u8 pose[4];
        u8 lump[8];     // MOHO 그림 번호 + 1. [0]은 맞는 효과, [2]는 모으는 효과
        u8 voice[3], style, flip, kindOf, p5, p6, p7, p8, ground, tint, speed;
    } m;
    static_assert(sizeof m == 46);
    const bool ally = who < 5;
    moho_p(n, 0, 0);
    if (n > 12) speak_w(ally ? 440 : 120, 30, 0, 0, v::dtxt, 12, 2), delay(100);
    u8 rec[45];
    FP f = tcFopen("lbr6", "rb");
    tcFseek(f, i16((n - 1) * 49), 0);
    tcFread(rec, 45, 1, f);
    memcpy(&m, rec, 45);
    for (int i = 0; i < 2; i++) v::sexs_p[i] = tcGetw(f);
    tcFclose(f);
    const bool sealed = v::OP(who)[15] == 1 && m.kind == 1;  // 마법이 막혀 헛쓴다
    v::lunisex = u8(m.kind), v::killed = u8(m.killed);
    if (m.kind == 3 && ally && target < 5) {
        i16 i = 5;
        while (i < 11 && (v::sexs(i, 0).max <= 0 || v::sexs(i, 0).cur == 0)) i++;
        if (i >= 11) return 0;
        target = i;
    }
    auto fail = [&] { return pagecopy(0, 0, 0, 1), i16(0); };
    if (m.usable <= 0) return ds<i16>(0x3172) = 0x21, fail();
    if (m.kind == 4 && ally && ds<u8>(u16(0xFD4 + (n - 0x81) * 2)) == 1) {
        i16 k = bagload(n - 128, -1);
        if (k < 0) k = sbcheck(who, n - 128);
        if (k < 0) return speak_w(320, 30, 0, 0, 0x1D4, 11, 1), i16(0);
    }
    if (m.usableNow < 0) return fail();
    v::gcho = m.size, v::sobys = u8(m.all);
    if (i16(v::sexs(who, 1).cur - m.cost[1]) < 0 || i16(v::sexs(who, 0).cur - m.cost[0]) < 0) return speak_w(320, 30, 0, 0, 0x33, 11, 1), fail();
    sexscc(who, 0, -m.cost[0]);
    sexscc(who, 1, -m.cost[1]);
    for (int i = 0; i < 4; i++) {
        v::sporter[i] = m.pose[i];
        if (!v::sporter[i] && i) v::sporter[i] = v::sporter[i - 1];
        if (i < 3) v::vocs[i] = m.voice[i];
    }
    int used = 0, first = target, last = target + 1;
    if (!sealed) {
        v::vocs[3] = v::vocs[4] = 0;
        vocpop(-1);
        for (i16 i = 0; i < 8; i++) {
            if (!m.lump[i]) continue;
            i16 size = opmohobbm(m.lump[i] - 1, v::bigptr0 + used, i);
            if ((i < 5 && who > 4) || (i > 4 && target < 5)) imag_b(0, 0, v::mohg[i], v::mohk[i], 0, 1);
            used += size;
        }
        if (!m.lump[6]) v::mohg[6] = v::mohg[5], v::mohk[6] = v::mohk[5];
        if (m.all == 1) first = target < 5 ? 0 : 5, last = target < 5 ? 5 : 11;
    }
    const FP save = v::bigptr0 + used;
    pagecopy(0, 0, 0, 1);
    if (ally) {
        sport(who, 0);
        if (target < 5 && m.style > 4) vocpop(1);
        sport_1(who, target, m.style);
        if (m.style <= 4) vocpop(1);
        if (m.lump[2] && !sealed) airs_1(v::fitxy[who].x, v::fitxy[who].y, save, m.flip, 0);
    } else popstar(who, 1, 3);
    if (sealed) talkpops(v::fitxy[who].x, v::fitxy[who].y - 20, 5, 0, save, 800);
    if (m.kind == 3) {  // 변신
        colors_s(2);
        unported("jokan", 0x291E, 0x131F, {who});
        unported("opmoster", 0x0C52, 0x1436, {m.cost[5], ally ? v::bigptr1 : v::bigptr2 + 0x39DE});
        if (ally && target < 5) target = 5;
        else if (!ally && target > 4) target = 0;
        colorl(16, 180, 0);
        unported("jokn_1", 0x291E, 0x1412, {0, who});
        colorl(16, 100, 0);
    }
    if (m.kindOf && !sealed)
        airs(i8(who), i8(target), i8(m.kindOf), m.all, i8(m.p5), i8(m.p6), i8(m.p7), i8(m.p8), i8(m.ground), m.speed, i8(m.tint), save, 4, 2);
    if (m.lump[0] && !sealed) {
        vocpop(3);
        for (i16 i = i16(first); i < last; i++) {
            if (!v::sexs(i, 0).cur) continue;
            airs_1(v::fitxy[i].x + rd16(v::ftr[i]) / 2 + 20, v::fitxy[i].y + v::ftr[i][2] / 2 + 15, save, 2, 0);
            popstar(i, 0, 3);
        }
    }
    colorl(16, 100, 0);
    if (m.kind == 3) {
        unported("jokn_1", 0x291E, 0x1412, {1, who});
        open_ft(ally ? 0 : 1);
        pagecopy(0, 0, 0, 1 - v::page);
    }
    if (ally) sport(who, 1);
    return sealed ? 0 : 1;
}

static u8* backup(int who) { return v::bak[0] + who * 0x66E; }

// 맞은 인물이 움찔하며 color로 번쩍인다
void popstar(i16 who, i16 dir, i16 color) {
    const Point p = v::fitxy[who];
    if (who < 5) {
        putimage(p.x, p.y - 7, backup(who), COPY_PUT);
        putmark(p.x + 25, p.y, v::mkfr[who] + 0x14A, color);
        delay(30);
        fimg_1(p.x + 25, p.y, 0, 0, i8(who), 0);
        delay(50);
        setvisualpage(v::page);
        pagecopy(0, 0, 0, v::page);
        setvisualpage(1 - v::page);
        return;
    }
    i16 x = p.x - (dir == 1 ? -10 : 10);
    msetactivepage(v::page);
    putimage(p.x, p.y, v::bigptr4 + v::motsize[who - 5], COPY_PUT);
    putmark(x, p.y, v::mkfr[who], color);
    setvisualpage(v::page);
    delay(20);
    p_imag(x, p.y, v::ftr[who], v::mkfr[who], 0);
    delay(50);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    pagecopy(0, 0, 0, 1 - v::page);
}

// 인물이 (toX, toY)로 달려간다. hide가 1이면 도착해서 사라진다
void sportrun(i16 toX, i16 toY, i16 pic, i16 hide, i16 who, i16 ms) {
    Point& p = v::fitxy[who];
    u8* save = backup(who);
    i16 w = i16(rd16(v::ftr[who])), h = i16(rd16(v::ftr[who] + 2));
    int dx = i16(toX - p.x), dy = i16(toY - p.y), ax = abs(dx), ay = abs(dy);
    int sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0, n, stepX, stepY;
    if (ax < ay) n = ay / 15, stepY = sy * 15, stepX = n < 1 ? 0 : ax / n * sx;
    else n = ax / 24, stepX = sx * 24, stepY = n < 1 ? 0 : ay / n * sy;
    Point old = p;
    for (int i = 1; i < n + 2; i++) {
        msetactivepage(i % 2);
        cputimage(old.x, old.y - 7, save, COPY_PUT);
        cgetimage(p.x, p.y - 7, p.x + w, p.y + h + 2, save);
        old = p;
        if (i == n) p = {toX, toY};
        else if (i < n) p.x += stepX, p.y += stepY;
        if (hide == 0 || (i < n && hide == 1)) fimg_1(p.x, p.y, pic, pic, i8(who), 0);
        setvisualpage(i % 2);
        delay(ms);
    }
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
}

// 마법을 쓰려고 한 걸음 나온다. back이 1이면 제자리로 돌아간다
void sport(i16 who, i16 back) {
    Point& p = v::fitxy[who];
    const Point home = v::fgtxy[who];
    u8* save = backup(who);
    i16 w = i16(rd16(v::ftr[who])), h = i16(rd16(v::ftr[who] + 2) + 2);
    int stepX = 24, stepY = 0, n = 3;
    if (back == 1) {
        int dx = i16(home.x - p.x), dy = i16(home.y - p.y);
        if (dx / 24 < abs(dy / 10)) {
            n = abs(dy / 20 + 1);
            if (n < 2) n = 2;
            stepX = -dx / ((n - 1) * 2), stepY = dy < 0 ? 10 : -10;
        } else {
            n = abs(dx / 48 + 1);
            if (n < 2) n = 2;
            stepX = -24, stepY = -dy / ((n - 1) * 2);
        }
    }
    Point old = p;
    auto keep = [&] { getimage(p.x, p.y - 7, p.x + w, p.y + h, save); };
    for (int i = 1; i < n; i++)
        for (int k = 0; k < 2; k++) {
            msetactivepage(1 - k);
            if (i == 1) putimage(p.x + stepX * k, p.y - 7 + stepY * k, save, COPY_PUT);
            else putimage(old.x, old.y - 7, save, COPY_PUT);
            keep();
            old = p;
            if (n - 1 == i && k == 1 && back == 1) p = home;
            else p.x -= stepX, p.y -= stepY;
            fimg_1(p.x, p.y, 1, 1, i8(who), 0);
            setvisualpage(v::page - k);
            if (i > 1) delay(40);
        }
    msetactivepage(v::page);
    putimage(old.x, old.y - 7, save, COPY_PUT);
    keep();
    fimg_1(p.x, p.y, 1 - back, 1 - back, i8(who), 0);
    setvisualpage(v::page);
    msetactivepage(1 - v::page);
    putimage(p.x, p.y - 7, save, COPY_PUT);
    fimg_1(p.x, p.y, 1 - back, 1 - back, i8(who), 0);
    setvisualpage(1 - v::page);
}

// 마법을 쓰는 몸짓. style 4~7은 적에게 달려가거나 화면을 휘젓는다
void sport_1(i16 who, i16 target, i16 style) {
    Point& p = v::fitxy[who];
    u8* save = backup(who);
    i16 w = i16(rd16(v::ftr[who])), h = i16(rd16(v::ftr[who] + 2) + 2);
    i16 x = i16(v::fitxy[target].x + rd16(v::ftr[target])), y = i16(v::fitxy[target].y + v::ftr[target][2] - h);
    if (target < 5) style = 0;
    if (style == 7) {
        sportrun(p.x, 0, 1, 1, who, 30);
        p.x = x;
        cgetimage(x, p.y - 7, x + w, p.y + h, save);
        sportrun(p.x - i16(rd16(v::ftr[target])) / 2, y, 1, 0, who, 0);
        sportrun(x, y, 1, 0, who, 0);
    } else if (style == 4) sportrun(x, y, 1, 0, who, 30);
    else if (style == 5) {
        static const Point path[5] = {{160, 10}, {0, 125}, {320, 165}, {0, 220}, {320, 125}};
        for (const Point& to : path) sportrun(to.x, to.y, 1, 0, who, 0);
    }
    if (style == 6) {
        sportrun(0, 120, 1, 1, who, 0);
        p.x = 580;
        getimage(p.x, p.y - 7, p.x + w, p.y + h, save);
        sportrun(v::fgtxy[who].x - 96, v::fgtxy[who].y, 1, 0, who, 30);
    }
    u8& small = v::OP(who)[6];
    bool changed = style == 2 && small == 0;
    if (changed) small = 1;
    if (style < 5)
        for (int i = 0; i < 4; i++)
            for (int k = 0; k < 2; k++) {
                msetactivepage(v::page - k);
                cputimage(p.x, p.y - 7, save, COPY_PUT);
                fimg_1(p.x, p.y, v::sporter[i], v::sporter[i], i8(who), 0);
                setvisualpage(v::page - k);
                delay(50);
            }
    if (changed) small = 0;
}

// 공격이나 마법, 물건의 효과를 target에게 적용한다. hp는 체력의 변화, effect는 what이 고르는 능력이나 상태의 변화다.
// 이로운 효과만 옮겼다. 공격(hp나 effect가 음수)과 전투 화면을 고치는 것은 4단계에서 옮긴다
i16 killai(i16 who, i16 target, i16 hp, i16 effect, i16 kind, i16 nature, i16 what) {
    u8* o = v::OP(target);
    Stat& life = v::sexs(target, 0);
    if (hp < 0 || effect < 0 || what == 23 || (what == 20 && v::ftcheck == 1)) return unported("killai", 0x20CC, 0x1136, {who, target, hp, effect, kind, nature, what});
    v::gcho = 0;
    tcSrand(u16(tcTime()));
    if (hp > 0 && kind < 4) hp += i16(u16(v::sexs(who, 7).cur) >> 3);
    if (hp > 0 && (life.cur || (what == 17 && effect > 0))) hp = sexscc(target, 0, hp);
    if (what < 8) {
        if (effect) sexscc(target, what, effect);
    } else if (what == 8) {
        if (effect) {
            o[2] += u8(effect);
            if (o[2] > 100) o[2] = 100;
            if (o[2] > 80) o[16] = 1;
        }
    } else if (what < 16) {  // 상태를 푼다. effect가 0이면 원본대로 거꾸로 건다
        o[what + 3] = effect ? 0 : 1;
        if (what == 11) sexscc(target, 4, i16(effect * 8));
    } else if (what == 16) o[19] = effect ? 0 : 1;
    else if (what == 17) {
        for (int k = 2; k < 8; k++) {
            i16& s = v::sexs(target, k).cur;
            s = s > 0 && s + effect >= 0 ? i16(s + effect) : i16(0);
        }
    } else if (what == 18) {
        if (effect) o[19] = 2;
        else if (o[19] == 2) o[19] = 0;
    } else if (what == 19) o[3] = effect ? 0 : 1;
    else if (what == 20 && effect && life.cur <= 0) life.cur = i16(u16(life.max) / 3);
    if (effect > 1) ss123(v::fitxy[target].x + (target < 5 ? -30 : 30), v::fitxy[target].y + 30, u16(effect), 1, 11, 4, 2);
    return hp;
}
