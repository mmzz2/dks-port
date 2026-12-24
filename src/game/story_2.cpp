// 이벤트 2 (MFKDLM4, 5)
#include "stage.h"

i16 iki_0() {
    mra1(18);
    mfmk({23, 24, 21, 19, 20, 31, 32, 0});
    openpt(0, 5, v::bigptr0);
    hero = {320, 180};
    npc(0) = {280, 180};
    for (int i = 0; i < 13; i++) {
        v::aa = v::a;
        v::bb = v::b;
        if (i < 10)
            v::b--;
        else if (i == 12)
            v::a--;
        else
            v::a++;
        msetactivepage(v::page);
        movepage1(1);
        msetactivepage(1 - v::page);
        if (i == 4) {
            getimage(v::x, 30, v::x + 39, 59, v::bak0(1));
            p_imag(v::x, 30, pic(5, 0), msk(5, 0), 0);
            delay(200);
            marks(hero, 10, -30, 4, 1, 10, 1500);
        }
        if (i == 8) colorp(16, 0, 0, 0);
    }
    fimg(6, v::x - 20, v::y + 30, 5);
    pagecopy(0, 0, 0, 0);
    colorp(16, 100, 0, 0);
    go(npc(0), 0, pic(5, 1), 1, 5, 200);
    delay(200);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    delay(200);
    say(npc(0), -60, -40, 80, -20, 0x2F3, 5);
    mark(hero, 10, -30, 5, 1, 10);
    delay(1000);
    mark(hero, 10, -30, 0, 3, 10);
    say(hero, -50, -40, 0x2F4, 4);
    say(npc(0), -60, -40, 80, -20, 0x2F5, 5);
    say(hero, -40, -40, 0x2F6, 4);
    delay(200);
    kaoss(v::x, v::y, pic(5, 3), pic(5, 4), v::bak0(0), 0, 500);
    mark(hero, 10, -30, 5, 1, 10);
    delay(1000);
    mark(hero, 10, -30, 0, 3, 10);
    kaoss(v::x, v::y, pic(5, 3), pic(5, 4), v::bak0(0), 0, 500);
    delay(500);
    go(hero, 0, pic(2, 8), 0, 2, 200);
    say(hero, -40, -40, 0x2F7, 4);
    say(hero, -40, -40, 0x2F8, 4);
    say(hero, -40, -40, 0x2F9, 4);
    marks(npc(0), 10, -30, 7, 2, 9, 1500);
    go(npc(0), 0, pic(5, 5), 1, 5, 200);
    mark(npc(0), 10, -30, 10, 2, 9);
    delay(800);
    say(npc(0), -60, -70, 80, -20, 0x2FA, 5);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    say(hero, -20, -40, 0x2FB, 4);
    say(npc(0), -60, -40, 0x2FC, 5);
    go(npc(0), 4, pic(2, 48), 1, 3, 200);
    no_pimage(v::lunix[0], v::luniy[0], v::bak0(1));
    say(hero, -40, -40, 0x2FD, 3);
    sssp(1, 6, 0);
    xys();
    v::aa = v::xy;
    return 18;
}

void iki_1() {
    pagecopy(0, 0, 0, 0);
    colorl(16, 150, 0);
    bigcomi(52, v::bigptr0);
    colorl(16, 100, 0);
    say(hero, -20, -70, 0x2FE, 2);
    say(hero, -20, 70, 0x300, 4);
    putmark(v::x + 40, v::y - 30, v::bigptr0, 15);
    for (int i = 0; i < 5; i++) {
        delay(200);
        setvisualpage(i % 2);
        colors_s(i + 1);
    }
    colorp(16, 200, 0, 8);
    v::walk_pd = 0;
    v::ftcheck = 1;
    v::lunix[1] = 26;
}

i16 iki_2() {
    v::aa = 604;
    v::daitay = 1;
    mra1(23);
    mfmk({33, 34, 0});
    openpt(0, 5, v::bigptr0);
    hero = {320, 180};
    npc(0) = {320, 165};
    for (int i = 0; i < 5; i++) scroll(1, 0, -1);
    pagecopy(0, 0, 0, 0);
    go(npc(0), 5, pic(2, 48), 1, 0, 200);
    marks(npc(0), 10, -30, 1, 2, 9, 1200);
    say(npc(0), -40, -40, 0x2FF, 5);
    delay(200);
    marks(hero, 10, -30, 5, 2, 9, 1200);
    say(hero, -60, 70, 0x301, 4);
    go(npc(0), 0, pic(2, 48), 1, 1, 200);
    delay(150);
    go(npc(0), 0, pic(5, 0), 1, 5, 200);
    say(npc(0), -40, -40, 0x302, 5);
    delay(200);
    say(hero, -60, 70, 0x303, 4);
    delay(200);
    go(npc(0), 0, pic(5, 1), 1, 5, 200);
    delay(200);
    go(npc(0), 0, pic(2, 48), 1, 1, 200);
    delay(300);
    go(npc(0), 7, pic(2, 48), 1, 0, 200);
    bigcomi(52, v::bigptr0);
    putmark(v::x + 40, v::y - 120, v::bigptr0, 15);
    for (int i = 0; i < 5; i++) {
        delay(200);
        setvisualpage(i % 2);
        colors_s(i + 1);
    }
    colorp(16, 200, 0, 8);
    v::ftcheck = 1;
    v::lunix[1] = 26;
    v::fttxt = 1;
    v::aa = 604;
    return 23;
}

i16 iki_3() {
    mfmk({25, 24, 35, 31, 37, 21, 19, 20});
    openpt(0, 5, v::bigptr0);
    openwalk(23);
    opmohobbm(59, v::bigptr0 + 10000, 0);
    v::a = 8;
    v::b = 7;
    npc(0) = {v::x, v::y};
    msetactivepage(1 - v::page);
    setfillstyle(1, 0);
    bar(0, 0, 639, 349);
    face(npc(0), 0, 5);
    pagecopy(0, 0, 0, 0);
    colorp(16, 100, 0, 0);
    txtput(0x304, v::x - 30, v::y - 50, 11, 1);
    delay(1200);
    bar(v::x - 35, v::y - 55, v::x + 70, v::y - 20);
    colors_s(4);
    moho_crc(v::x, v::y, v::x, v::y, v::mohg[0], v::mohk[0], v::bigptr0 + 20000, 25, 1, v::mohg[0], v::mohk[0], 0);
    colorp(16, 0, 0, 0);
    v::lunix[0] = v::x - 40;
    msetactivepage(v::page);
    dito1();
    keep(hero, 0);
    face(hero, 13, 2);
    keep(npc(0), 1);
    face(npc(0), 0, 5);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    colorp(16, 100, 0, 1);
    say(npc(0), -40, -40, 0x305, 5);
    marks(npc(0), 10, -30, 5, 2, 9, 800);
    delay(300);
    go(npc(0), 0, pic(5, 1), 1, 5, 200);
    delay(150);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    delay(150);
    go(npc(0), 0, pic(2, 48), 1, 2, 200);
    delay(150);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    say(npc(0), -40, -40, 0x306, 5);
    mark(npc(0), 10, -30, 3, 2, 9);
    delay(800);
    say(npc(0), -80, -70, 0x307, 5);
    say(hero, 0, -50, 0x308, 5);
    say(hero, 0, -50, 0x309, 5);
    marks(npc(0), 10, -30, 4, 2, 9, 800);
    delay(200);
    go(hero, 0, pic(5, 2), 0, 5, 200);
    delay(150);
    go(hero, 0, pic(2, 8), 0, 2, 200);
    delay(200);
    go(npc(0), 0, pic(5, 3), 1, 5, 200);
    marks(npc(0), 10, -30, 5, 2, 9, 800);
    go(npc(0), 0, pic(5, 4), 1, 5, 200);
    say(npc(0), -40, -40, 0x30A, 5);
    delay(300);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    marks(npc(0), 10, -30, 5, 2, 9, 800);
    go(npc(0), 0, pic(5, 3), 1, 5, 200);
    say(npc(0), -40, -40, 0x30B, 5);
    marks(hero, 10, -30, 5, 1, 10, 900);
    kaoss(v::x, v::y, pic(5, 6), pic(5, 7), v::bak0(0), 3, 500);
    delay(300);
    go(hero, 0, pic(2, 8), 0, 2, 200);
    say(hero, 0, -50, 0x30C, 5);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    delay(200);
    go(npc(0), 0, pic(5, 5), 1, 5, 200);
    delay(200);
    go(npc(0), 4, pic(2, 48), 1, 3, 200);
    no_pimage(v::lunix[0], v::luniy[0], v::bak0(1));
    pagemoves(0, 1);
    pagecopy(0, 0, 0, 0);
    v::aa = here();
    v::xy = v::aa;
    bagpop(v::puter[8][v::aa] - 25);
    hero = {320, 180};
    v::ftcheck = 0;
    return 23;
}

// 여섯이 둘씩 때를 달리해 내려온다
void shod_happ() {
    auto out = [](int i, int j) { return i > (j < 2 ? 0 : j < 4 ? 2 : 5); };
    int k = 0;
    i8 m[6] = {};
    for (int i = 1; i < 30; i++) {
        k = i % 2 - (1 - v::page);
        msetactivepage(k);
        auto back = [](int j) { putimage(v::sexs_p[j * 2], v::sexs_p[j * 2 + 1], v::bak0(j + 2), COPY_PUT); };
        if (i > 1) back(0), back(1);
        if (i > 3) back(3), back(2);
        if (i > 6) back(4), back(5);
        for (int j = 0; j < 6; j++) {
            v::sexs_p[j * 2] = v::lunix[j + 1], v::sexs_p[j * 2 + 1] = v::luniy[j + 1];
            if (out(i, j)) keep(npc(j + 1), j + 2);
        }
        if (i < 17) v::luniy[1] += 7, v::luniy[2] += 7, m[0] = m[1] = 0;
        if (i < 3 || i > 23) m[2] = 6, m[3] = 4;
        else v::luniy[3] += 7, v::luniy[4] += 7, m[2] = m[3] = 0;
        if ((i >= 6 && i < 17) || (i > 21 && i < 28)) v::luniy[5] += 7, v::luniy[6] += 7, m[4] = m[5] = 0;
        else if (i >= 17 && i <= 21) v::lunix[5] -= 10, v::lunix[6] += 10, m[4] = 4, m[5] = 6;
        for (int j = 0; j < 6; j++)
            if (out(i, j)) face(npc(j + 1), m[j] + k + (j == 0 ? 8 : 0), 3);
        setvisualpage(k);
        delay(10);
    }
    pagecopy(0, 0, 0, k);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
}

void happs() {
    mfmk({38, 39, 0});
    openpt(0, 5, v::bigptr0 + 20000);
    mra1(3);
    hero = {320, 180};
    v::lunix[0] = 320;
    v::lunix[1] = 280;
    v::lunix[2] = 320;
    v::lunix[3] = 240;
    v::lunix[4] = 360;
    v::luniy[0] = 180;
    v::luniy[1] = 30;
    v::luniy[2] = 30;
    v::luniy[3] = 30;
    v::luniy[4] = 30;
    v::lunix[5] = 280;
    v::lunix[6] = 320;
    v::lunix[7] = 560;
    v::luniy[5] = 30;
    v::luniy[6] = 30;
    v::luniy[7] = 150;
    for (int i = 0; i < 5; i++) scroll(1, 0, -1);
    pagecopy(0, 0, 0, 0);
    delay(600);
    keep(npc(7), 9);
    go(npc(7), 52, v::bigptr0 + 16976, 9, 2, 100);
    no_pimage(v::lunix[7], v::luniy[7], v::bak0(9));
    for (int i = 0; i < 6; i++) scroll(1, 0, -1);
    pagecopy(0, 0, 0, 0);
    keep(npc(0), 1);
    go(npc(0), 5, pic(2, 48), 1, 2, 200);
    go(npc(0), 0, pic(2, 48), 1, 0, 200);
    shod_happ();
    say(npc(1), -60, -50, 0x30E, 14);
    say(npc(1), -60, -50, 0x30F, 14);
    say(npc(1), -60, -70, 0x310, 14);
    say(npc(1), -60, -70, 0x311, 14);
    say(npc(1), -60, -70, 0x312, 14);
    say(npc(1), -60, -70, 0x313, 14);
    colorp(16, 0, 0, 0);
}

void dream_go() {
    mfmk({10, 11, 40, 41, 0});
    openpt(0, 5, v::bigptr0 + 20000);
    openwalk(10);
    v::a = 14;
    v::b = 13;
    hero = {280, 240};
    npc(0) = {320, 180};
    npc(1) = {320, 90};
    npc(2) = {320, 120};
    npc(3) = {280, 90};
    npc(4) = {280, 120};
    npc(5) = {360, 90};
    npc(6) = {360, 120};
    msetactivepage(v::page);
    dito1();
    keep(hero, 0);
    face(hero, 10, 2);
    for (int i = 0; i < 7; i++) keep(npc(i), i + 1);
    face(npc(0), 50, 2);
    for (int i = 0; i < 6; i++) face(npc(i + 1), i % 2 * 8, 3);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    colorp(16, 100, 0, 1);
    say(npc(1), -60, -70, 0x316, 14);
    say(npc(0), -30, -40, 0x317, 5);
    say(npc(1), -60, -70, 0x314, 13);
    say(npc(1), -60, -70, 0x315, 1);
    mark(npc(2), 10, -30, 4, 2, 9);
    delay(1200);
    mark(npc(2), 10, -30, 0, 3, 9);
    go(npc(2), 5, pic(3, 8), 3, 1, 200);
    go(npc(2), 5, pic(3, 8), 3, 2, 200);
    go(npc(2), 6, pic(3, 8), 3, 1, 200);
    say(npc(1), -60, -70, 0x318, 14);
    mark(hero, 10, -30, 4, 2, 9);
    delay(1000);
    mark(hero, 10, -30, 0, 3, 9);
    say(npc(2), -60, -70, 0x319, 14);
    go(npc(0), 0, pic(2, 48), 1, 2, 200);
    say(npc(0), -30, -70, 0x31A, 5);
    go(npc(2), 0, pic(3, 8), 3, 3, 200);
    say(npc(2), -60, -90, 0x31B, 14);
    go(npc(0), 0, pic(2, 48), 1, 1, 200);
    say(npc(0), -30, -70, 0x31C, 5);
    go(hero, 3, pic(2, 8), 0, 0, 200);
    say(hero, -60, 60, 0x31D, 4);
    go(npc(2), 0, pic(3, 8), 3, 1, 200);
    say(npc(2), -30, -70, 0x31E, 14);
    colorp(16, 150, 0, 15);
    say(hero, -80, 60, 0x31F, 4);
    colorp(16, 100, 0, 15);
    mark(npc(2), 10, -30, 7, 2, 9);
    mark(npc(0), 10, -30, 4, 2, 10);
    delay(1200);
    mark(npc(2), 10, -30, 0, 3, 9);
    mark(npc(0), 10, -30, 0, 3, 10);
    say(npc(2), -30, -70, 0x320, 14);
    mark(hero, 10, -30, 4, 2, 9);
    delay(1000);
    mark(hero, 10, -30, 0, 3, 9);
    say(hero, -80, 60, 0x321, 4);
    go(hero, 0, pic(5, 2), 0, 5, 200);
    i16 bx = i16(v::x + 40), by = i16(v::y);
    walk_up(&bx, &by, 0, pic(5, 3), v::bak0(10), 5, 200);
    colors_s(4);
    setvisualpage(v::page);
    for (int i = 1; i < 7; i++) {
        wipe(npc(i), (i + 1));
        put(npc(i), 5, (1 - i % 2));
    }
    setvisualpage(1 - v::page);
    colorl(16, 100, 0);
    delay(1300);
    pagecopy(0, 0, 0, 1);
    mark(npc(2), 10, -30, 7, 2, 9);
    say(npc(2), -30, -70, 0x322, 14);
    go(npc(0), 0, pic(2, 48), 1, 2, 200);
    mark(npc(0), 10, -30, 7, 2, 9);
    say(npc(0), -60, -90, 0x323, 5);
    go(npc(0), 0, pic(2, 48), 1, 1, 200);
    say(npc(0), -60, -90, 0x324, 5);
    mark(npc(2), 10, -30, 4, 2, 9);
    say(npc(2), -30, -70, 0x325, 14);
    setvisualpage(v::page);
    for (int i = 0; i < 7; i++)
        if (i != 2) mark(npc(i), 10, -30, 4, 2, 9);
    setvisualpage(1 - v::page);
    delay(1200);
    pagecopy(0, 0, 0, 1);
    say(npc(2), -30, -70, 0x326, 14);
    say(npc(2), -50, -70, 0x327, 14);
    go(hero, 0, pic(2, 8), 0, 0, 200);
    no_pimage(v::x + 40, v::y, v::bak0(10));
    mark(npc(2), 10, -30, 5, 2, 9);
    delay(800);
    say(npc(2), -60, -70, 0x328, 14);
    say(npc(2), -60, -70, 0x329, 14);
    go(npc(2), 0, pic(3, 8), 3, 3, 200);
    say(npc(2), -60, -70, 0x32A, 14);
    go(npc(0), 0, pic(2, 48), 1, 2, 200);
    go(npc(4), 5, pic(3, 8), 5, 1, 100);
    say(npc(4), -10, -50, 0x32B, 3);
    say(npc(4), -10, -50, 0x32C, 2);
    go(npc(2), 0, pic(3, 8), 3, 0, 200);
    say(npc(2), -80, 60, 0x32D, 14);
    go(npc(0), 0, pic(2, 48), 1, 0, 200);
    say(npc(0), -60, 70, 0x32E, 5);
    colorp(16, 0, 0, 0);
}

i16 good_bye() {
    mfmk({21, 35, 19, 20, 0});
    openpt(0, 5, v::bigptr0 + 20000);
    openwalk(4);
    v::a = 13;
    v::b = 8;
    hero = {320, 180};
    npc(0) = {280, 180};
    npc(1) = {240, 150};
    msetactivepage(v::page);
    dito1();
    inz(40, 30, 639, 93, 1);  // 원본은 349를 1바이트로 넘긴다
    keep(hero, 0);
    face(hero, 10, 2);
    for (int i = 0; i < 2; i++) keep(npc(i), i + 1);
    face(npc(0), 50, 2);
    face(npc(1), 10, 3);
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    colorp(16, 80, 0, 0);
    mark(npc(0), 10, -30, 5, 2, 10);
    delay(1000);
    mark(npc(0), 10, -30, 0, 3, 10);
    kaoss(v::x, v::y, pic(5, 2), pic(5, 3), v::bak0(0), 3, 200);
    mark(hero, 10, -30, 4, 2, 9);
    delay(1000);
    mark(hero, 10, -30, 0, 3, 9);
    go(hero, 0, pic(2, 8), 0, 0, 200);
    delay(300);
    say(hero, -30, -60, 0x32F, 4);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    say(npc(0), -60, -60, 0x330, 5);
    say(npc(0), -60, -60, 0x331, 5);
    say(npc(0), -60, -60, 0x332, 5);
    go(hero, 0, pic(2, 8), 0, 2, 200);
    delay(300);
    go(npc(0), 0, pic(5, 0), 1, 5, 200);
    delay(300);
    go(npc(0), 0, pic(2, 48), 1, 3, 200);
    delay(300);
    go(npc(0), 5, pic(2, 48), 1, 3, 200);
    no_pimage(v::lunix[0], v::luniy[0], v::bak0(1));
    v::aa = here();
    colorp(16, 0, 0, 0);
    return 4;
}

i16 story_5() {
    happs();
    dream_go();
    return good_bye();
}

