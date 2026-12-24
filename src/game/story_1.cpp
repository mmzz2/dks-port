// 이벤트 1 (MFKDLM0~3): 고향의 밤과 예언
#include "stage.h"

void mosterfly() {
    // 둘씩 때를 달리해 날아오른다. 앞의 여섯은 그림이 같고 마지막 하나만 크다
    auto out = [](int i, int j) { return i > (j < 2 ? 0 : j < 4 ? 4 : j < 6 ? 8 : 12); };
    int n = 0, p;
    for (int i = 1; i < 29; i++) {
        n = i % 2 - (1 - v::page);
        msetactivepage(n);
        if (1 < i) {
            putimage(v::sexs_p[0], v::sexs_p[1], v::bigptr0 + 20000, 0);
            putimage(v::sexs_p[2], v::sexs_p[3], v::bigptr0 + 22700, 0);
        }
        if (5 < i) {
            putimage(v::sexs_p[4], v::sexs_p[5], v::bigptr0 + 25400, 0);
            putimage(v::sexs_p[6], v::sexs_p[7], v::bigptr0 + 28100, 0);
        }
        if (9 < i) {
            putimage(v::sexs_p[8], v::sexs_p[9], v::bigptr0 + 30800, 0);
            putimage(v::sexs_p[10], v::sexs_p[11], v::bigptr0 + 33500, 0);
        }
        if (13 < i) putimage(v::sexs_p[12], v::sexs_p[13], v::bigptr0 + 36200, 0);
        p = 0;
        for (int j = 0; j < 7; j++) {
            v::sexs_p[j * 2] = v::lunix[j];
            v::sexs_p[j * 2 + 1] = v::luniy[j];
            if (j == 6) p = 4;
            if (out(i, j)) {
                getimage(v::lunix[j], v::luniy[j], v::lunix[j] + v::ftr[p][0], v::luniy[j] + v::ftr[p][2],
                         v::bigptr0 + j * 2700 + 20000);
            }
        }
        if ((0 < i) && (i < 13)) {
            v::luniy[0] -= 7;
            v::luniy[1] -= 7;
        }
        if ((4 < i) && (i < 23)) {
            v::luniy[2] -= 7;
            v::luniy[3] -= 7;
        }
        if ((8 < i) && (i < 17)) {
            v::luniy[4] -= 7;
            v::luniy[5] -= 7;
        }
        if ((12 < i) && (i < 27)) v::luniy[6] -= 7;
        p = 0;
        for (int j = 0; j < 7; j++) {
            if (j == 6) p = 4;
            if (out(i, j)) {
                p_imag(v::lunix[j], v::luniy[j], v::ftr[n * 2 + p], v::ftr[n * 2 + p + 1], 0);
            }
        }
        setvisualpage(n);
        delay(100 - i * 3);
    }
    pagecopy(0, 0, 0, n);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

void shodosrun() {
    // 가운데 하나, 양옆 둘, 바깥 둘의 차례로 나온다
    auto out = [](int i, int j) { return i > (j == 0 ? 0 : j < 3 ? 5 : 11); };
    int k = 0;
    i8 m[5] = {};
    for (int i = 1; i < 38; i++) {
        k = i % 2 - (1 - v::page);
        msetactivepage(k);
        if (1 < i) putimage(v::sexs_p[0], v::sexs_p[1], v::bak0(1), 0);
        if (6 < i) {
            putimage(v::sexs_p[2], v::sexs_p[3], v::bak0(2), 0);
            putimage(v::sexs_p[4], v::sexs_p[5], v::bak0(3), 0);
        }
        if (12 < i) {
            putimage(v::sexs_p[6], v::sexs_p[7], v::bak0(4), 0);
            putimage(v::sexs_p[8], v::sexs_p[9], v::bak0(5), 0);
        }
        for (int j = 0; j < 5; j++) {
            v::sexs_p[j * 2] = v::lunix[j + 7];
            v::sexs_p[j * 2 + 1] = v::luniy[j + 7];
            if (out(i, j)) keep(npc(j + 7), j + 1);
        }
        if ((i < 1) || (24 < i)) {
            if ((24 < i) && (i < 59)) {
                v::luniy[7] += 7;
                m[0] = 0;
            }
        } else {
            v::lunix[7] += 10;
            m[0] = '\x06';
        }
        if ((i < 6) || (23 < i)) {
            if ((23 < i) && (i < 29)) {
                v::luniy[8] += 7;
                m[1] = 0;
                v::luniy[9] += 7;
                m[2] = 0;
            }
        } else {
            v::lunix[8] += 10;
            m[1] = 6;
            v::lunix[9] -= 10;
            m[2] = 4;
        }
        if ((i < 12) || (23 < i)) {
            if ((23 < i) && (i < 27)) {
                v::luniy[10] += 7;
                m[3] = 0;
                v::luniy[11] += 7;
                m[4] = 0;
            }
        } else {
            v::lunix[10] += 10;
            m[3] = 6;
            v::lunix[11] -= 10;
            m[4] = 4;
        }
        for (int j = 0; j < 5; j++) {
            if (out(i, j)) {
                if (j == 0)
                    face(npc(7), m[0] + k + 48, 2);
                else
                    face(npc(j + 7), m[j] + k, 3);
            }
        }
        setvisualpage(k);
        delay(100);
    }
    pagecopy(0, 0, 0, k);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

i16 dlm_0() {
    v::daitay = 1;
    hero = {320, 180};
    v::opwt = 5;
    covdlm(0x4);
    return v::lunix[0];
}

void dlm_1() {
    v::aa = 1291;
    openwalk(10);
    dito1();
    msetactivepage(v::page);
    keep(hero, 0);
    v::daitay = 1;
    face(hero, 9, 2);
    pagecopy(0, 0, 0, 1);
    v::vocs[0] = 7;
    vocpop(-1);
    colorp(16, 100, 0, 0);
    delay(800);
    v::ptime = 0;
    msetactivepage(1 - v::page);
    go(hero, 0, pic(2, 8), 0, 2, 400);
    go(hero, 0, pic(2, 8), 0, 3, 400);
    npc(10) = {480, 26};
    getimage(480, 26, 519, 55, v::bak0(10));
    go(npc(10), 23, pic(3, 0), 10, 1, 100);
    go(npc(10), 13, pic(3, 0), 10, 2, 100);
    say(npc(10), -100, -50, 140, -30, 0x243, 5);
    mark(hero, 10, -30, 5, 0, 9);
    delay(800);
    mark(hero, 10, -30, 0, 3, 9);
    go(npc(10), 0, pic(3, 0), 10, 3, 100);
    // 뒤따르는 인물(npc 10)과 함께 걷는다: 오른쪽으로 넉 칸, 그 뒤 위로
    int dx = 40, dy = 0, look = 6;
    for (int i = 0; i < 14; i++) {
        v::aa = v::a, v::bb = v::b;
        if (i < 4) v::a++;
        else v::b--, dx = 0, dy = -35, look = 2;
        const bool alone = i == 3 || i >= 11;
        if (i == 3) {
            pagecopy(0, 0, 0, 0);
            go(npc(10), 6, pic(3, 0), 10, 0, 100);
        } else if (i == 11) {
            pagecopy(0, 0, 0, 0);
            v::lunix[10] = v::x;
            go(npc(10), 13, pic(3, 0), 10, 3, 100);
            go(npc(10), 0, pic(3, 0), 10, 2, 100);
        }
        // 한 걸음의 앞뒤 절반
        auto half = [&](int fromX, int fromY, int foot) {
            putimage(fromX, fromY, v::bak0(0), COPY_PUT);
            if (!alone) putimage(fromX + dx, fromY + dy, v::bak0(10), COPY_PUT);
            keep(hero, 0);
            if (!alone) getimage(v::x + dx, v::y + dy, v::x + dx + 39, v::y + dy + 29, v::bak0(10));
            face(hero, v::daitay * 8 + v::vd + foot, 2);
            if (!alone) fimg(look + foot, v::x + dx, v::y + dy, 3);
        };
        msetactivepage(v::page);
        movepage0();
        half(v::mlx, v::mly, 0);
        setvisualpage(v::page);
        movepage();
        msetactivepage(1 - v::page);
        half(v::px, v::py, 1);
        setvisualpage(1 - v::page);
        if (i > 5)
            for (int j = 0; j < v::lunisss; j++) {
                luni(j, j == 2 ? pic(2, 48) : pic(3, v::p_luni[j] * 8));
                if (i == 13) npc(j) = {(v::xyluni[j] % v::d - v::a) * 40 + 40, (v::xyluni[j] / v::d - v::b) * 30 + 30};
            }
    }
    pagecopy(0, 0, 0, 0);
    marks(hero, 10, -30, 4, 0, 14, 1000);
    say(npc(0), -80, -50, 0x258, 5);
    say(npc(0), -80, -50, 0x259, 5);
    marks(hero, 10, -30, 5, 0, 14, 1200);
    say(hero, -90, 50, 90, 70, 0x25A, 4);
    say(npc(0), -80, -50, 0x25B, 5);
    say(npc(0), -80, -50, 0x25C, 5);
    marks(hero, 10, -30, 4, 0, 14, 1200);
    go(npc(2), 0, pic(2, 48), 3, 2, 100);
    say(npc(2), -30, -50, 30, -30, 0x260, 3);
    say(npc(0), -100, -70, 120, -30, 0x25F, 5);
    say(npc(0), -100, -70, 120, -30, 0x261, 5);
    marks(npc(0), 10, -30, 5, 0, 14, 1500);
    say(npc(0), -120, -70, 120, -30, 0x262, 5);
    marks(hero, 10, -30, 4, 0, 14, 1200);
    marks(hero, 10, -30, 5, 0, 14, 1200);
    go(hero, 9, pic(2, 8), 0, 0, 200);
    msetactivepage(v::page);
    wipe(hero, 0);
    fimg(v::vd + 9, v::x, v::y + 1, 2);
    vocpop(1);
    for (int k = 0; k < 3; k++) {
        setvisualpage(v::page);
        if (k == 0) {
            msetactivepage(1 - v::page);
            getimage(240, 120, 440, 149, v::bigptr4);
            putimage(240, 119, v::bigptr4, 0);
        }
        delay(100);
        setvisualpage(1 - v::page);
        delay(100);
    }
    say(hero, -20, 50, 20, 70, 0x263, 3);
    mark(hero, 10, -30, 6, 0, 9);
    say(hero, -130, 50, 130, 70, 0x265, 4);
    go(hero, 4, pic(2, 8), 0, 7, 200);
    say(hero, -100, 50, 100, 90, 0x266, 4);
    say(hero, -120, 50, 120, 90, 0x267, 4);
    window_p(v::x - 106, v::y - 50, v::x + 90, v::y - 20);
    txtput(0x268, v::x - 80, v::y - 38, 3, 1);
    for (int i = 0; i < 8; i++) {  // 떨면서 빛난다
        auto shake = [](int dy, i16 pal) {
            wipe(hero, 0);
            v::y += i16(dy);
            keep(hero, 0);
            face(hero, 10, 2);
            colorp(16, 100, pal, 3);
            delay(300);
        };
        shake(-1, 3);
        shake(1, 0);
    }
    pagecopy(0, 0, 0, 1);
    go(npc(2), 0, pic(2, 48), 3, 1, 10);
    setvisualpage(v::page);
    for (int k = 0; k < v::lunisss; k++) mark(npc(k), 10, -30, 7, 0, 9);
    mark(npc(10), 10, -30, 7, 0, 9);
    setvisualpage(1 - v::page);
    delay(1300);
    say(hero, -120, 50, 120, 110, 0x269, 4);
    say(npc(2), -40, -50, 40, -30, 0x26A, 3);
    marks(npc(0), 10, -30, 5, 0, 9, 1500);
    say(npc(0), -100, -70, 120, -30, 0x26B, 5);
    say(hero, -40, 50, 40, 70, 0x26C, 4);
    go(npc(2), 0, pic(2, 48), 3, 2, 10);
    say(npc(2), -40, -50, 80, -30, 0x26D, 5);
    go(npc(2), 0, pic(2, 48), 3, 1, 10);
    for (int k = 0; k < 6; k++) say(npc(0), -90, -50, 110, -30, k + 622, 5);
    colorp(16, 150, 0, 0);
    colorp(16, 0, 0, 0);
}

i16 hanapop() {
    dlm_1();
    mat({6, 0});
    mfmk({19, 20, 21, 0});
    openpt(0, 5, v::bigptr0 + 10000);
    openbd(0);
    openpt(16, 1, v::bigptr1);
    openpt(12, 0, v::bigptr4);
    v::a = 18;
    v::b = 10;
    dito1();
    msetactivepage(v::page);
    keep(hero, 0);
    face(hero, 15, 2);
    pagecopy(0, 0, 0, 1);
    msetactivepage(v::page);
    colorp(16, 100, 0, 0);
    mark(hero, 10, -30, 5, 0, 9);
    for (int i = 0; i < 14; i++) {
        dacSet(8, 63, 63, 63);
        delay(300);
        dacSet(8, 63, 63, 43);
        if (i == 6) {
            go(hero, 0, pic(2, 8), 0, 1, 0);
        } else if (i == 7) {
            msetactivepage(v::page);
            wipe(hero, 0);
            put(hero, 5, 0);
            setvisualpage(v::page);
            msetactivepage(1 - v::page);
            wipe(hero, 0);
            put(hero, 5, 1);
        } else if (7 < i) {
            setvisualpage(i % 2);
        }
        delay(300);
    }
    setvisualpage(1 - v::page);
    delay(400);
    mark(hero, 10, -30, 0, 3, 9);
    go(hero, 0, pic(2, 8), 0, 3, 0);
    msetactivepage(1 - v::page);
    npc(0) = {40, v::y + 30};
    delay(1300);
    keep(npc(0), 1);
    go(npc(0), 19, pic(2, 48), 1, 3, 150);
    marks(npc(0), -10, -30, 5, 1, 10, 1200);
    msetactivepage(v::page);
    wipe(npc(0), 1);
    put(npc(0), 5, 2);
    setvisualpage(v::page);
    delay(1200);
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
    go(npc(0), 11, pic(2, 48), 1, 3, 400);
    mark(hero, -10, -30, 5, 1, 9);
    mark(npc(0), -10, -30, 5, 1, 10);
    delay(1000);
    pagecopy(0, 0, 0, 1);
    go(npc(0), 0, pic(2, 48), 1, 0, 100);
    say(npc(0), -130, 0, -20, 20, 0x274, 5);
    say(hero, -60, -50, 60, -30, 0x275, 4);
    go(npc(0), 0, pic(2, 48), 1, 3, 100);
    say(npc(0), -160, 0, -20, 20, 0x276, 5);
    say(hero, -50, -50, 50, -30, 0x277, 4);
    marks(npc(0), -10, -30, 5, 1, 10, 1200);
    say(npc(0), -180, 0, -20, 20, 0x278, 5);
    say(npc(0), -180, 0, -20, 20, 0x279, 5);
    say(hero, -50, -50, 50, -30, 0x27A, 4);
    say(npc(0), -260, 0, -20, 20, 0x27B, 5);
    kaoss(v::x, v::y, pic(5, 0), pic(5, 1), v::bak0(0), 0, 500);
    say(hero, -70, -50, 70, -30, 0x27C, 4);
    setvisualpage(v::page);
    delay(500);
    setvisualpage(1 - v::page);
    delay(800);
    go(hero, 0, pic(2, 8), 0, 3, 0);
    say(npc(0), -270, 0, -20, 40, 0x27D, 5);
    say(hero, -20, -50, 20, -30, 0x27E, 4);
    mark(hero, -10, -30, 5, 1, 9);
    delay(1000);
    say(hero, -80, -70, 80, -50, 0x27F, 4);
    go(npc(0), 0, pic(2, 48), 1, 0, 100);
    mark(npc(0), -10, -30, 2, 1, 10);
    delay(2000);
    mark(npc(0), -10, -30, 0, 3, 10);
    delay(300);
    go(npc(0), 0, pic(2, 48), 1, 3, 100);
    say(npc(0), -260, 0, -20, 40, 0x280, 5);
    mark(npc(0), -10, -30, 5, 1, 10);
    delay(1000);
    say(npc(0), -240, 0, -20, 40, 0x281, 5);
    say(npc(0), -290, 0, -20, 40, 0x282, 5);
    marks(hero, -10, -30, 5, 1, 9, 1000);
    say(hero, -80, -65, 80, -45, 0x283, 4);
    marks(npc(0), -10, -30, 5, 1, 10, 1000);
    go(npc(0), 11, pic(2, 48), 1, 2, 100);
    go(npc(0), 0, pic(2, 48), 1, 3, 100);
    setvisualpage(v::page);
    wipe(npc(0), 1);
    put(npc(0), 5, 2);
    setvisualpage(1 - v::page);
    delay(1200);
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    setvisualpage(1 - v::page);
    say(npc(0), -40, -40, 40, -20, 0x284, 5);
    mark(hero, -10, -30, 4, 1, 9);
    go(hero, 0, pic(2, 8), 0, 2, 0);
    delay(1000);
    mark(hero, -10, -30, 0, 3, 9);
    delay(1500);
    say(npc(0), -70, -40, 70, -20, 0x285, 5);
    marks(npc(0), -10, -30, 8, 1, 10, 1000);
    go(npc(0), 19, pic(2, 48), 1, 2, 100);
    setvisualpage(v::page);
    wipe(npc(0), 1);
    setvisualpage(1 - v::page);
    msetactivepage(v::page);
    wipe(npc(0), 1);
    msetactivepage(v::page);
    marks(hero, -10, -30, 5, 1, 9, 1200);
    kaoss(v::x, v::y, pic(5, 0), pic(5, 1), v::bak0(0), 0, 500);
    say(hero, -80, -50, 80, -30, 0x286, 4);
    delay(800);
    go(hero, 0, pic(2, 8), 0, 3, 200);
    delay(800);
    for (int i = 0; i < 2; i++) {
        v::aa = v::a;
        v::bb = v::b;
        v::a--;
        msetactivepage(v::page);
        movepage0();
        setvisualpage(v::page);
        movepage();
        msetactivepage(1 - v::page);
        if (i == 0) {
            npc(0) = {40, v::y - 80};
            getimage(40, v::luniy[0], 79, v::y - 51, v::bak0(1));
            face(npc(0), 1, 3);
        }
        setvisualpage(1 - v::page);
    }
    pagecopy(0, 0, 0, 0);
    delay(1200);
    v::lunix[0] = 80;
    talkpop(70, v::luniy[0] - 30, 9, 1, v::bak0(10));
    delay(800);
    say(npc(0), 0, 50, 180, 90, 0x287, 5);
    delay(800);
    colorp(16, 180, 0, 0);
    colorp(16, 0, 0, 0);
    hero = {320, 180};
    v::aa = here();
    return 12;
}

void sodaspop() {
    int k;
    v::aa = 1306;
    hero = {320, 180};
    mra1(4);
    for (int i = 0; i < v::lunisss; i++) v::lunistop[i] = 1;
    for (int j = 0; j < 16; j++) {
        if (j < 16) {
            v::aa = v::a;
            v::bb = v::b;
            v::b--;
            msetactivepage(v::page);
            movepage1(1);
        }
        for (int i = 0; i < v::lunisss; i++) luni(i, pic(3, v::p_luni[i] * 8));
    }
    pagecopy(0, 0, 0, 0);
    mfmk({22, 23, 24, 25, 27, 28, 30, 29});
    openpt(0, 5, v::bigptr0 + 11904);
    for (int i = 0; i < v::lunisss; i++) npc(i) = {(v::xyluni[i] % v::d - v::a) * 40 + 40, (v::xyluni[i] / v::d - v::b) * 30 + 30};
    v::xyluni[0] = 8000;
    for (int i = 0; i < 8; i++) {
        if (0 < i) v::xyluni[i] = v::xyluni[i - 1] + (i % 2) * 2700 + (1 - i % 2) * 800;
        bigcomi(i + 44, v::bigptr4 + v::xyluni[i]);
        v::ftr[i] = v::bigptr4 + v::xyluni[i];
    }
    v::vocs[0] = 17;
    v::vocs[1] = 8;
    v::vocs[2] = 15;
    v::vocs[3] = 2;
    v::vocs[4] = 22;
    vocpop(-1);
    stopsong();
    colorp(16, 120, 0, 4);
    colorp(16, 60, 0, 4);
    mark(hero, -10, -30, 4, 1, 10);
    for (int i = 0; i < v::lunisss; i++) mark(npc(i), 20, -30, 3, 1, 9);
    vocpop(1);
    delay(1200);
    pagecopy(0, 0, 0, 1);
    go(hero, 0, pic(2, 8), 0, 2, 100);
    delay(600);
    go(hero, 0, pic(2, 8), 0, 3, 100);
    delay(600);
    go(hero, 0, pic(2, 8), 0, 1, 100);
    dacSet(15, 63, 63, 63);
    say(hero, -90, -70, 90, -50, 0x288, 4);
    colors_s(2);
    ditsin(0, 5, 300, 0);
    say(hero, -40, -70, 40, -50, 0x289, 3);
    vocpop(5);
    colorp(16, 200, 1, 4);
    colorp(16, 70, 1, 3);
    dacSet(15, 63, 63, 63);
    ditsin(0, 20, 200, 0);
    colors_s(1);
    colorp(16, 1000, 1, 10);
    say(hero, -30, -70, 30, -50, 0x28A, 3);
    msetactivepage(v::page);
    wipe(hero, 0);
    put(hero, 5, 0);
    k = 4;
    for (int i = 0; i < v::lunisss; i++) {
        if (0 < i) k = 5;
        wipe(npc(i), i + 1);
        put(npc(i), 5, k);
    }
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    soundput(8, -1, 70);
    delay(800);
    colorp(16, 100, 0, 0);
    mark(hero, -10, -30, 5, 1, 10);
    delay(1000);
    mark(hero, -10, -30, 0, 3, 10);
    delay(800);
    go(hero, 0, pic(2, 8), 0, 1, 0);
    kaoss(v::x, v::y, pic(5, 6), pic(5, 7), v::bak0(0), 0, 500);
    go(hero, 0, pic(2, 8), 0, 2, 0);
    delay(600);
    go(hero, 0, pic(2, 8), 0, 3, 0);
    delay(1000);
    mark(hero, -10, -30, 4, 1, 10);
    delay(1000);
    mark(hero, -10, -30, 0, 3, 10);
    say(hero, 0, -50, 120, -30, 0x28B, 3);
    marks(hero, -10, -30, 7, 1, 10, 1000);
    delay(300);
    npc(0) = {v::x, v::y + 150};
    getimage(v::x, v::luniy[0], v::x + 39, v::y + 179, v::bak0(1));
    go(npc(0), 7, pic(3, 0), 1, 0, 200);
    go(npc(0), 7, pic(3, 0), 1, 0, 500);
    go(hero, 0, pic(2, 8), 0, 1, 0);
    marks(hero, -10, -30, 4, 1, 10, 800);
    go(npc(0), 5, pic(3, 0), 1, 0, 700);
    say(npc(0), -40, 50, 40, 70, 0x28C, 5);
    say(npc(0), -90, 50, 90, 70, 0x28D, 5);
    go(npc(0), 5, pic(3, 0), 1, 3, 700);
    go(npc(0), 0, pic(5, 5), 1, 5, 700);
    go(hero, 3, pic(2, 8), 0, 1, 200);
}

void sodaspop1() {
    int k, m = 15;
    for (int i = 0; i < 2; i++) {
        v::aa = v::a;
        v::bb = v::b;
        v::b++;
        msetactivepage(v::page);
        movepage1(0);
    }
    pagecopy(0, 0, 0, 0);
    v::y -= 60;
    npc(0) = {40, 300};
    npc(1) = {520, 300};
    npc(2) = {120, 300};
    npc(3) = {440, 300};
    npc(4) = {200, 300};
    npc(5) = {360, 300};
    npc(6) = {300, 300};
    npc(7) = {40, 65};
    npc(8) = {40, 65};
    npc(9) = {600, 65};
    npc(10) = {40, 65};
    npc(11) = {600, 65};
    soundput(12, -1, 70);
    vocpop(1);
    mosterfly();
    marks(hero, -10, -30, 4, 1, 10, 1000);
    say(hero, -80, -50, 80, -30, 0x28F, 4);
    say(npc(6), -100, 60, 0x290, 14);
    say(hero, -100, -50, 100, -30, 0x291, 4);
    say(npc(6), -100, 50, 0x292, 14);
    say(npc(6), -120, 60, 0x293, 14);
    mark(hero, -10, -30, 11, 1, 10);
    delay(1000);
    say(hero, -60, -50, 60, -30, 0x294, 4);
    speak_w(60, 30, 140, 50, 0x295, 5, 0);
    colors_s(2);
    colorp(16, 130, 1, 6);
    const i16 n1 = opmohobbm(112, v::bigptr0 + 41000, 2);
    const i16 n2 = opmohobbm(113, v::bigptr0 + n1 + 41000, 3);
    opmohobbm(59, v::bigptr0 + n1 + n2 + 41000, 0);
    moho_crc(v::lunix[7] + 40, v::luniy[7] + 30, v::lunix[6] + 30, v::luniy[6] + 20, v::mohg[0], v::mohk[0], v::bigptr4 + 45000, 10, 0, v::mohg[0], v::mohk[0], 2);
    say(npc(6), -20, 60, 20, 80, 0x296, 3, 0);
    setvisualpage(v::page);
    vocpop(3);
    for (int i = 0; i < 2; i++) {
        msetactivepage(i - (1 - v::page));
        for (int j = 0; j < 7; j++) {
            if (j == 6) m = 10;
            p_imag(v::lunix[j] + m, v::luniy[j] + 5, v::mohg[i + 2], v::mohk[i + 2], 0);
        }
        setvisualpage(i - (1 - v::page));
    }
    for (int i = 0; i < 9; i++) {
        delay(300);
        setvisualpage(i % 2);
    }
    pagecopy(0, 0, 0, 0);
    msetactivepage(1 - v::page);
    colorp(16, 100, 0, 6);
    shodosrun();
    say(npc(7), -50, -50, 50, -30, 0x297, 5);
    speak_w(300, 50, 340, 70, 0x298, 3, 1);
    go(npc(8), 5, pic(3, 0), 2, 1, 100);
    go(npc(8), 7, pic(3, 0), 2, 3, 100);
    go(npc(9), 5, pic(3, 0), 3, 1, 100);
    go(npc(9), 7, pic(3, 0), 3, 2, 100);
    marks(hero, -10, -30, 7, 1, 10, 800);
    go(npc(7), 0, pic(2, 48), 1, 3, 100);
    say(npc(7), -60, -70, 20, -50, 0x29A, 5);
    say(npc(7), -160, -70, 40, -50, 0x29B, 5);
    go(npc(7), 0, pic(2, 48), 1, 1, 100);
    go(hero, 0, pic(2, 8), 0, 2, 200);
    mark(hero, -10, -30, 6, 1, 10);
    say(hero, -80, -60, 80, -40, 0x29C, 4);
    speak_w(230, 50, 410, 70, 0x29D, 3, 1);
    go(hero, 0, pic(2, 8), 0, 1, 200);
    say(hero, -70, -60, 70, -40, 0x29E, 4);
    colors_s(1);
    colorp(16, 80, 1, 6);
    markpop(v::lunix[6], v::luniy[6], v::ftr[5], v::bigptr0 + 36200);
    msetactivepage(v::page);
    p_imag(v::lunix[6], v::luniy[6], v::ftr[4], v::ftr[5], 0);
    msetactivepage(1 - v::page);
    p_imag(v::lunix[6], v::luniy[6], v::ftr[4], v::ftr[5], 0);
    opmohobbm(87, v::bigptr0 + 41000, 1);
    moho_crc(v::lunix[6], v::luniy[6], v::x + 10, v::y, v::mohg[1], v::mohk[1], v::bigptr4 + 45000, 40, 0, v::mohg[1], v::mohk[1], 2);
    speak_w(290, 50, 350, 70, 0x29F, 15, 1);
    colorl(16, 200, 1);
    msetactivepage(v::page);
    wipe(hero, 0);
    put(hero, 5, 0);
    k = 3;
    for (int i = 7; i < 12; i++) {
        if (7 < i) k = 5;
        wipe(npc(i), (i - 7) + 1);
        put(npc(i), 5, k);
    }
    setvisualpage(v::page);
    pagecopy(0, 0, 0, v::page);
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
    colorp(16, 100, 0, 6);
    delay(500);
    mark(hero, -10, -30, 5, 1, 10);
    mark(npc(7), -10, -30, 5, 1, 11);
    delay(500);
    go(npc(7), 0, pic(5, 2), 1, 5, 100);
    delay(500);
    go(hero, 0, pic(5, 6), 0, 5, 100);
    say(npc(6), -100, 50, 100, 90, 0x2A3, 14);
    say(npc(6), -100, 50, 100, 90, 0x2A4, 14);
    say(hero, -70, -60, 70, -40, 0x2A5, 4);
    say(npc(6), -80, 50, 80, 70, 0x2A6, 14);
    markpop(v::lunix[6], v::luniy[6], v::ftr[5], v::bigptr0 + 36200);
    msetactivepage(v::page);
    p_imag(v::lunix[6], v::luniy[6], v::ftr[4], v::ftr[5], 0);
    msetactivepage(1 - v::page);
    p_imag(v::lunix[6], v::luniy[6], v::ftr[4], v::ftr[5], 0);
    mark(hero, -10, -30, 0, 3, 10);
    mark(npc(7), -10, -30, 0, 3, 11);
    mark(hero, -10, -30, 4, 1, 10);
    go(npc(7), 3, pic(2, 48), 1, 1, 100);
    mark(hero, -10, -30, 0, 3, 10);
    say(hero, -70, -60, 70, -40, 0x2A1, 4);
    say(hero, -70, -60, 70, -40, 0x2A7, 4);
}

void sodaspop2() {
    go(npc(7), 0, pic(5, 7), 1, 5, 200);
    speak_w(290, 50, 350, 70, 0x2A9, 15, 1);
    soundput(10, -1, 70);
    const i16 n1 = opmohobbm(59, v::bigptr0 + 41000, 0);
    const i16 n2 = opmohobbm(171, v::bigptr0 + n1 + 41000, 4);
    const i16 n3 = opmohobbm(172, v::bigptr0 + n1 + n2 + 41000, 5);
    opmohobbm(172, v::bigptr0 + n1 + n2 + n3 + 41000, 6);
    moho_crc(v::lunix[7], v::luniy[7], v::lunix[7], v::luniy[7], v::mohg[0], v::mohk[0], v::bigptr4 + 40000, 15, 1, v::mohg[0], v::mohk[0], 0);
    colors_s(4);
    five_star(v::lunix[7] - 30, v::luniy[7] - 20, v::mohg[4], v::mohk[4], 0, 0, 0, 0);
    super_smov(v::lunix[6], v::luniy[6], v::lunix[6], 50, 5, 3, 50, v::bigptr4 + 40000, 0, 4, 1, 5, 2);
    no_pimage(v::lunix[7] - 30, v::luniy[7] - 20, v::mohg[4]);
    colorp(16, 140, 1, 6);
    delay(40);
    colorp(16, 70, 1, 6);
    say(npc(6), -30, 50, 30, 70, 0x2AA, 3);
    msetactivepage(v::page);
    int m = 3;
    for (int i = 0; i < 7; i++) {
        if (i == 6) m = 5;
        putimage(v::lunix[i], v::luniy[i], v::bigptr0 + i * 2700 + 20000, 0);
        putmark(v::lunix[i], v::luniy[i], v::ftr[m], 15);
    }
    setvisualpage(v::page);
    delay(500);
    msetactivepage(1 - v::page);
    for (int i = 0; i < 6; i++) putimage(v::lunix[i], v::luniy[i], v::bigptr0 + i * 2700 + 20000, 0);
    colorp(16, 100, 0, 6);
    setvisualpage(1 - v::page);
    pagecopy(0, 0, 0, 0);
    go(npc(7), 0, pic(2, 48), 1, 1, 200);
    mark(npc(6), 50, -30, 6, 1, 10);
    say(npc(6), -70, 50, 70, 90, 0x2A8, 14);
    i16 mx = v::lunix[6], my = v::luniy[6];
    opmohobbm(104, v::bigptr0 + 41000, 6);
    move_bbm(&mx, &my, v::lunix[7] + 10, v::luniy[7] + 5, v::mohg[6], v::mohk[6], v::bigptr4 + 41000, 30, 0, 1);
    colorl(16, 140, 0);
    markpop(v::lunix[7], v::luniy[7], msk(2, 48), v::bak0(1));
    go(npc(7), 0, pic(2, 48), 1, 1, 0);
    colorl(16, 90, 0);
    vocpop(4);
    move_bbm(&npc(7).x, &npc(7).y, v::x - 40, v::y, pic(2, 48), msk(2, 48), v::bak0(1), 80, 2, 0);
    go(npc(7), 0, pic(5, 1), 1, 5, 200);
    colorl(16, 100, 0);
    go(hero, 0, pic(2, 8), 0, 2, 100);
    mark(hero, 30, -30, 4, 1, 10);
    delay(500);
    mark(hero, 30, -30, 0, 3, 10);
    say(hero, -30, -50, 30, -30, 0x299, 4);
    colors_s(1);
    colorp(16, 80, 1, 0);
    say(npc(7), -80, -50, 80, -30, 0x2AB, 5);
    colorp(16, 120, 1, 0);
    say(npc(7), -80, -50, 80, -30, 0x2AC, 5);
    marks(hero, 30, -30, 4, 1, 10, 1000);
    say(npc(7), -150, -50, 150, -30, 0x2AD, 5);
    say(npc(7), -140, -50, 140, -30, 0x2AE, 5);
    marks(npc(7), 30, -30, 5, 1, 10, 1000);
    say(npc(7), -150, -50, 150, -30, 0x2AF, 5);
    setvisualpage(v::page);
    delay(400);
    setfillstyle(1, 0);
    bar(40, 20, 620, 330);
    put(hero, 2, 13);
    put(npc(7), 5, 1);
    setvisualpage(1 - v::page);
    txtput(0x2B0, v::x - 90, v::y - 70, 4, 1);
    delay(3000);
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    marks(hero, 10, -30, 5, 1, 10, 1000);
    say(hero, -90, -50, 90, -30, 0x2B1, 4);
    mark(npc(7), 10, -30, 5, 1, 10);
    say(npc(7), -140, -70, 140, -30, 0x2B2, 5);
    say(npc(7), -90, -50, 90, -30, 0x2B3, 5);
    colorp(16, 100, 0, 0);
    marks(npc(7), 10, -30, 5, 1, 10, 1200);
    marks(hero, 10, -30, 4, 1, 10, 1200);
    mark(hero, 10, -30, 5, 1, 10);
    say(npc(6), -130, 50, 130, 90, 0x2B4, 14);
    go(hero, 0, pic(2, 8), 0, 1, 100);
    mark(hero, 10, -30, 0, 6, 10);
    say(hero, -130, -80, 130, -40, 0x2B5, 4);
    putmark(v::x, v::y, msk(2, 8), 3);
    putimage(v::x, v::y, pic(2, 8), 1);
    delay(100);
    for (int i = 0; i < 5; i++) {
        delay(100);
        setvisualpage(i % 2);
        if (i % 2 == 0)
            colors_s(4);
        else
            colorl(16, 90, 0);
    }
    msetactivepage(1 - v::page);
    say(hero, -90, -60, 90, -40, 0x2B6, 4);
    colors_s(2);
    go(hero, 6, pic(2, 8), 0, 1, 60);
    colorp(16, 180, 0, 10);
    delay(500);
    colorp(16, 100, 0, 10);
    const i16 n4 = opmohobbm(58, v::bigptr0 + 41000, 0);
    opmohobbm(59, v::bigptr0 + n4 + 41000, 7);
    vocpop(4);
    move_bbm(&npc(6).x, &npc(6).y, v::lunix[6], v::luniy[6] + 40, v::ftr[4], v::ftr[5], v::bigptr0 + 36200, 40, 2, 0);
    getimage(v::lunix[6] + 30, v::luniy[6], v::mohg[7][0] + v::lunix[6] + 30, v::mohg[7][2] + v::luniy[6], v::bigptr4 + 40000);
    getimage(v::lunix[6], v::luniy[6] + 40, v::mohg[7][0] + v::lunix[6], v::mohg[7][2] + v::luniy[6] + 40, v::bigptr4 + 44000);
    getimage(v::lunix[6] + 60, v::luniy[6] + 40, v::mohg[7][0] + v::lunix[6] + 60, v::mohg[7][2] + v::luniy[6] + 40, v::bigptr4 + 48000);
    p_imag(v::lunix[6] + 30, v::luniy[6], v::mohg[7], v::mohk[7], 0);
    p_imag(v::lunix[6], v::luniy[6] + 40, v::mohg[7], v::mohk[7], 0);
    p_imag(v::lunix[6] + 60, v::luniy[6] + 40, v::mohg[7], v::mohk[7], 0);
    msetactivepage(v::page);
    p_imag(v::lunix[6], v::luniy[6], v::mohg[0], v::mohk[0], 0);
    p_imag(v::lunix[6] + 60, v::luniy[6], v::mohg[0], v::mohk[0], 0);
    p_imag(v::lunix[6] + 30, v::luniy[6] + 40, v::mohg[0], v::mohk[0], 0);
    for (int i = 0; i < 7; i++) {
        setvisualpage(i % 2);
        if (i % 2 == 0)
            colors_s(4);
        else
            colorl(16, 100, 0);
        delay(150);
    }
    colorl(16, 100, 0);
    msetactivepage(1 - v::page);
    putimage(v::lunix[6] + 30, v::luniy[6], v::bigptr4 + 40000, 0);
    putimage(v::lunix[6], v::luniy[6] + 40, v::bigptr4 + 44000, 0);
    putimage(v::lunix[6] + 60, v::luniy[6] + 40, v::bigptr4 + 48000, 0);
    say(npc(6), -110, -50, 110, -30, 0x2B7, 14);
    markpop(v::lunix[6], v::luniy[6], v::ftr[5], v::bigptr0 + 36200);
    marks(hero, 10, -30, 5, 1, 10, 1000);
    npc(0) = {v::x, 240};
    npc(1) = {v::x + 40, 270};
    npc(2) = {v::x - 40, 270};
    for (int i = 0; i < 2; i++) {
        scroll(0, 0, 1);
        if (i == 0) p_imag(v::x, 300, pic(3, 11), msk(3, 11), 0);
        if (i == 1) {
            p_imag(v::x + 40, 300, pic(3, 11), msk(3, 11), 0);
            p_imag(v::x - 40, 300, pic(3, 11), msk(3, 11), 0);
        }
    }
    pagecopy(0, 0, 0, 0);
    msetactivepage(1 - v::page);
    v::y -= 60;
    say(npc(0), -80, -50, 80, -30, 0x2B8, 5);
    mark(hero, 10, -30, 5, 1, 10);
    delay(800);
    mark(hero, 10, -30, 0, 3, 10);
    say(hero, -80, -60, 80, -40, 0x2B9, 4);
    say(npc(0), -90, -90, 90, -30, 0x2BA, 5);
    say(npc(0), -150, -50, 150, -30, 0x2BB, 5);
    mark(hero, 10, -30, 4, 1, 10);
    say(hero, -30, -60, 30, -40, 0x2BC, 4);
    say(npc(0), -100, -70, 100, -30, 0x2BD, 5);
    say(npc(0), -120, -70, 120, -30, 0x2BE, 5);
    mark(hero, 10, -30, 5, 1, 10);
    delay(800);
    mark(hero, 10, -30, 0, 3, 10);
    say(hero, -80, -60, 80, -40, 0x2BF, 4);
    colorp(16, 100, 0, 0);
    v::progress = 0;
    v::opwt = 10;
}

void timemach() {
    openwalk(11);
    mat({6, 0});
    openbd(0);
    hero = {300, 180};
    v::a = 7;
    v::b = 9;
    npc(1) = {440, 180};
    npc(2) = {180, 180};
    npc(0) = {300, 270};
    dito1();
    msetactivepage(v::page);
    keep(hero, 0);
    face(hero, 9, 2);
    face(npc(0), 3, 3);
    face(npc(1), 5, 3);
    face(npc(2), 7, 3);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    colorp(16, 100, 0, 0);
    say(npc(0), -100, -60, 100, -20, 0x2C0, 5);
    say(npc(0), -80, -40, 80, -20, 0x2C1, 5);
    mark(npc(7), 10, -30, 5, 0, 9);
    for (int i = 0; i < 3; i++) mark(npc(i), 10, -30, 5, 0, 10);
    delay(1000);
    mark(npc(7), 10, -30, 4, 0, 9);
    delay(800);
    mark(npc(7), 10, -30, 0, 3, 9);
    wipe(hero, 0);
    putmark(v::x, v::y, msk(2, 8), 2);
    putimage(v::x, v::y, pic(2, 8), 1);
    for (int i = 0; i < 7; i++) {
        setvisualpage(i % 2);
        if (i % 2 == 0)
            colors_s(4);
        else
            colorl(16, 100, 0);
        delay(150);
    }
    say(hero, -110, -50, 110, -30, 0x2C2, 4);
    putmark(v::x, v::y, msk(2, 8), 2);
    putimage(v::x, v::y, pic(2, 8), 1);
    ditsin(0, 20, 70, 1);
    move_bbm(&hero.x, &hero.y, v::x, 30, pic(2, 8), msk(2, 8), v::bak0(0), 100, 2, 1);
    delay(1000);
    colorp(16, 0, 0, 2);
    setfillstyle(1, 0);
    bar(40, 30, 600, 330);
    pagecopy(0, 0, 0, 0);
    colors_s(2);
    delay(800);
    colors_s(1);
    speak_w(280, 100, 0, 0, 0x2C3, 14, 1);
    speak_w(280, 100, 0, 0, 0x2C4, 14, 1);
    colorp(16, 0, 0, 2);
}

i16 flowetime() {
    mfmk({22, 30, 21, 19, 20, 0});
    openpt(0, 5, v::bigptr0 + 10000);
    openwalk(12);
    v::a = 18;
    v::b = 10;
    hero = {320, 180};
    npc(0) = {280, 180};
    npc(1) = {80, 180};
    mat({6, 0});
    openbd(0);
    dito1();
    msetactivepage(v::page);
    keep(hero, 0);
    keep(npc(0), 1);
    face(hero, 0, 5);
    face(npc(0), 55, 2);
    msetactivepage(1 - v::page);
    setfillstyle(0, 0);
    bar(39, 29, 601, 320);
    face(hero, 0, 5);
    colorp(16, 100, 0, 3);
    txtput(0x2C7, v::x - 80, v::y - 30, 5, 1);
    delay(1000);
    colorp(16, 0, 0, 0);
    pagecopy(0, 0, 0, 1);
    colorp(16, 100, 0, 2);
    go(hero, 0, pic(5, 1), 0, 5, 200);
    delay(200);
    go(hero, 0, pic(2, 13), 0, 5, 200);
    mark(hero, 10, -30, 4, 1, 10);
    delay(800);
    mark(hero, 10, -30, 0, 3, 10);
    say(hero, -30, -60, 30, -20, 0x2C8, 4);
    delay(200);
    mark(npc(0), 10, -30, 3, 0, 9);
    delay(300);
    say(npc(0), -80, -70, 80, -20, 0x2C9, 5);
    delay(200);
    mark(hero, 10, -30, 7, 1, 10);
    delay(300);
    mark(npc(0), 10, -30, 3, 10, 9);
    say(npc(0), -80, -40, 80, -20, 0x2CA, 5);
    for (int i = 0; i < 3; i++) {
        scroll(0, -1, 0);
        if (i == 1) {
            getimage(40, v::y, 79, v::y + 39, v::bak0(2));
            p_imag(40, v::y, pic(3, 7), msk(3, 7), 0);
        }
    }
    pagecopy(0, 0, 0, 0);
    msetactivepage(1 - v::page);
    v::lunix[0] += 120;
    speak_w(100, v::y - 40, 0, 0, 0x2CB, 14, 1);
    go(npc(0), 0, pic(2, 48), 1, 2, 200);
    say(npc(0), -80, -40, 80, -20, 0x2CC, 5);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    go(npc(0), 0, pic(5, 2), 1, 5, 200);
    delay(100);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    go(npc(0), 29, pic(2, 48), 1, 2, 150);
    say(npc(0), -60, -40, 80, -20, 0x2CD, 14);
    say(npc(0), -20, -40, 80, -20, 0x2CE, 5);
    say(npc(0), -60, -40, 80, -20, 0x2CF, 14);
    go(npc(1), 8, pic(3, 0), 2, 2, 150);
    no_pimage(v::lunix[1], v::luniy[1], v::bak0(2));
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    delay(300);
    mark(npc(0), 10, -30, 5, 2, 9);
    delay(1000);
    mark(npc(0), 10, -30, 0, 3, 9);
    go(npc(0), 10, pic(2, 48), 1, 2, 150);
    no_pimage(v::lunix[0], v::luniy[0], v::bak0(1));
    for (int i = 0; i < 3; i++) scroll(0, 1, 0);
    pagecopy(0, 0, 0, 0);
    kaoss(v::x, v::y, pic(5, 3), pic(5, 4), v::bak0(0), 0, 500);
    say(hero, -40, -60, 30, -20, 0x2D0, 4);
    say(hero, -40, -60, 30, -20, 0x2D1, 4);
    go(hero, 0, pic(2, 8), 0, 1, 150);
    colorp(16, 0, 0, 2);
    if (v::mouins != 0) samuxy(320, 180);
    v::aa = here();
    newko();
    return 12;
}

i16 story_0() {
    sodaspop();
    sodaspop1();
    sodaspop2();
    timemach();
    const i16 next = flowetime();
    v::progress = 1;
    return next;
}

