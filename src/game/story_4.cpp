// 이벤트 4
#include "stage.h"

void kans0() {
    v::daitay = 1;
    opentxt(1, 2);
    pagecopy(0, 0, 0, 0);
    movesss(0, 1, 0);
    mat({31});
    openbd(0);
    mfmk({19, 20, 49, 33, 0, 0, 0, 0});
    openpt(0, 5, v::bigptr0 + 6048);
    say(hero, -60, -60, 0x3D, 4);
    go(npc(1), 0, pic(2, 24), 2, 3, 100);
    say(npc(1), -60, -60, 0x3E, 11);
    go(npc(0), 0, pic(2, 48), 1, 2, 100);
    say(npc(0), -20, -60, 0x3F, 5);
    kaoss(v::x, v::y, pic(5, 0), pic(5, 1), v::bak0(0), 3, 200);
    say(hero, -70, -60, 0x40, 4);
    go(npc(1), 0, pic(5, 2), 2, 5, 100);
    say(npc(1), -60, -60, 0x41, 11);
    delay(800);
    go(npc(0), 0, pic(5, 3), 1, 5, 100);
    mark(hero, 10, -30, 5, 1, 5);
    mark(npc(0), 10, -30, 5, 1, 6);
    mark(npc(1), 10, -30, 5, 1, 7);
    delay(1200);
    pagecopy(0, 0, 0, 1);
    go(hero, 0, pic(2, 8), 1, 1, 100);
    go(npc(0), 0, pic(2, 48), 1, 1, 100);
    go(npc(1), 0, pic(2, 24), 2, 1, 100);
    npc(3) = {600, 180};
    move_bbm(&npc(3).x, &npc(3).y, 180, 250, pic(3, 5), msk(3, 5), v::bak0(4), 30, 0, 1);
    move_bbm(&npc(3).x, &npc(3).y, 20, 150, pic(3, 5), msk(3, 5), v::bak0(4), 30, 0, 1);
    mark(hero, 10, -30, 4, 1, 5);
    mark(npc(0), 10, -30, 4, 1, 6);
    mark(npc(1), 10, -30, 4, 1, 7);
    delay(1200);
    pagecopy(0, 0, 0, 1);
    say(npc(1), -60, -60, 0x42, 11);
    go(npc(1), 0, pic(2, 24), 2, 3, 100);
    say(npc(1), -60, -60, 0x43, 11);
    marks(hero, 10, -30, 4, 1, 5, 1200);
    say(hero, -70, -60, 0x44, 4);
    go(npc(1), 0, pic(2, 24), 2, 1, 100);
    marks(npc(1), 10, -30, 7, 1, 7, 1200);
    say(npc(1), -60, -60, 0x45, 11);
    say(hero, -70, -60, 0x46, 4);
    say(hero, -70, -60, 0x47, 4);
    movelll(0, 1);
    opentxt(1, 0);
    v::walk_pd = 0;
    v::pd_a = 0;
    v::pd_b = 0;
    v::lovepd = 0;
    const WaitFor waiting({Waiting::Key});
    biosKey();
}

void kanbo0() {
    v::daitay = 1;
    hero = {320, 180};
    v::a = v::aa;
    v::b = v::bb;
    mfmk({63, 21, 58, 59, 0, 0, 0, 0});
    openpt(0, 5, v::bigptr0);
    opentxt(1, 2);
    pagecopy(0, 0, 0, 0);
    for (int i = 0; i < 5; i++) {
        v::aa = v::a;
        v::bb = v::b;
        if (i < 2)
            v::b--;
        else
            v::a--;
        msetactivepage(v::page);
        movepage1(1);
        msetactivepage(1 - v::page);
    }
    pagecopy(0, 0, 0, 0);
    movesss(0, 1, 0);
    npc(6) = {v::x, v::y - 30};
    marks(hero, 10, -60, 5, 1, 9, 1200);
    say(npc(6), -60, -60, 0x48, 14);
    marks(npc(0), 30, -30, 5, 2, 9, 1500);
    say(npc(0), -30, 60, 0x49, 5);
    marks(npc(6), 10, -30, 5, 1, 9, 1200);
    go(npc(6), 5, pic(2, 32), 7, 3, 150);
    go(npc(6), 0, pic(5, 0), 7, 5, 150);
    marks(npc(6), 10, -30, 5, 1, 9, 1200);
    go(npc(0), 5, pic(2, 48), 1, 3, 100);
    go(npc(0), 5, pic(2, 48), 1, 0, 100);
    go(npc(0), 0, pic(2, 48), 1, 2, 100);
    say(npc(0), -30, -60, 0x4A, 5);
    say(npc(6), -60, -60, 0x4B, 14);
    go(npc(6), 0, pic(2, 32), 7, 3, 150);
    say(npc(0), -30, -60, 0x4C, 5);
    marks(npc(6), 10, -30, 6, 1, 9, 1200);
    say(npc(6), -60, -60, 0x4D, 14);
    marks(hero, 10, -30, 5, 1, 9, 1200);
    go(hero, 5, pic(2, 8), 0, 0, 200);
    go(hero, 0, pic(2, 8), 0, 3, 200);
    go(npc(1), 0, pic(2, 24), 2, 3, 150);
    marks(npc(0), 10, -30, 4, 1, 9, 1200);
    say(npc(0), -30, -60, 0x4E, 5);
    go(npc(6), 0, pic(2, 32), 7, 2, 150);
    say(npc(6), -60, -60, 0x4F, 14);
    marks(hero, 10, -30, 6, 1, 9, 1200);
    say(hero, -80, -60, 0x50, 4);
    say(hero, -100, -100, 0x51, 4);
    marks(npc(6), 10, -30, 7, 1, 9, 1200);
    say(npc(6), -60, -60, 0x52, 14);
    marks(npc(6), 10, -30, 5, 1, 9, 1200);
    go(npc(6), 0, pic(2, 32), 7, 3, 150);
    marks(npc(6), 10, -30, 5, 1, 9, 1200);
    go(npc(6), 0, pic(2, 32), 7, 2, 150);
    marks(npc(6), 10, -30, 5, 1, 9, 1200);
    go(npc(6), 0, pic(2, 32), 7, 0, 150);
    marks(npc(6), 10, -30, 7, 1, 9, 1200);
    say(npc(6), -60, -60, 0x53, 14);
    marks(hero, 10, -30, 5, 1, 9, 1200);
    say(hero, -100, -60, 0x54, 4);
    go(hero, 0, pic(2, 8), 0, 1, 100);
    say(hero, -100, -60, 0x55, 4);
    kaoss(v::lunix[1], v::luniy[1], pic(5, 2), pic(5, 3), v::bak0(2), 3, 200);
    say(npc(1), -60, 60, 0x56, 14);
    go(npc(1), 0, pic(2, 24), 2, 0, 150);
    say(npc(0), -30, -60, 0x57, 5);
    go(npc(0), 0, pic(5, 1), 1, 5, 100);
    delay(200);
    go(npc(0), 0, pic(2, 48), 1, 2, 100);
    movelll(0, 1);
    go(hero, 12, pic(2, v::daitay * 8), 0, 3, 150);
    go(hero, 17, pic(2, v::daitay * 8), 0, 1, 150);
    no_pimage(v::x, v::y, v::bak0(0));
    marks(npc(6), 10, -30, 5, 1, 9, 1500);
    say(npc(6), -60, -60, 0x58, 14);
    opentxt(1, 0);
    hero = {320, 180};
    v::walk_pd = 255;
    v::pd_a = 0;
    v::pd_b = 0;
    v::lovepd = 0;
    v::lunix[0] = 76;
    v::aa = 2704;
}

i16 fgtft() {
    v::daitay = 1;
    fight(2, 1);
    openpt(0, 2, v::bigptr2);
    opentxt(1, 2);
    ftsoroy1();
    opentxt(1, 0);
    fight(3, 0);
    for (int i = 0; i < 3; i++) {
        v::sexs(i, 0).max = v::lunix[i];
        v::sexs(i, 0).cur = v::luniy[i];
    }
    openpt(0, 2, v::bigptr2);
    opentxt(1, 2);
    popheart();
    akira();
    v::aa = 1236;
    return 69;
}

void ftsoroy1() {
    v::daitay = 1;
    openwalk(76);
    mat({31});
    openbd(0);
    mfmk({30, 23, 61, 0});
    openpt(0, 5, v::bigptr0 + 6048);
    hero = {320, 180};
    setvisualpage(1 - v::page);
    v::a = 11;
    v::b = 6;
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    npc(0) = {v::x + 40, v::y - 30};
    npc(1) = {v::x + 40, v::y + 30};
    npc(2) = {560, v::y + 60};
    npc(3) = {v::x - 40, v::y};
    keep(hero, 0);
    for (int i = 0; i < 4; i++) keep(npc(i), (i + 1));
    go(hero, 0, pic(5, 0), 0, 5, 150);
    go(npc(0), 0, pic(5, 1), 1, 5, 150);
    go(npc(1), 0, pic(5, 2), 2, 5, 150);
    go(npc(3), 0, pic(3, 7), 4, 5, 150);
    colorp(16, 100, 0, 0);
    marks(hero, 10, -30, 6, 1, 9, 1200);
    say(hero, -60, -60, 0x71, 4);
    go(npc(2), 29, pic(2, 32), 3, 2, 120);
    go(npc(2), 4, pic(2, 32), 3, 0, 120);
    marks(hero, 10, -30, 4, 1, 9, 1200);
    say(hero, -20, -60, 0x72, 4);
    say(npc(2), -60, 60, 0x59, 14);
    go(npc(3), 0, pic(3, 0), 4, 1, 150);
    marks(npc(3), 10, -30, 11, 1, 9, 1200);
    say(npc(3), -60, 60, 0x5A, 1);
    marks(npc(2), 10, -30, 9, 1, 9, 1500);
    say(npc(2), -60, 60, 0x5B, 14);
    for (int i = 0; i < 3; i++) {
        npc(i) = {v::sexs(i, 0).max, v::sexs(i, 0).cur};
        v::sexs(i, 0).max = 0;
        v::sexs(i, 0).cur = 0;
    }
    sssp(3, 4, 0);
    colorp(16, 0, 0, 4);
}

void popheart() {
    openwalk(76);
    mfmk({64, 65, 66, 67});
    openpt(0, 5, v::bigptr0);
    int at = 3780;
    for (int i = 0; i < 3; i++) at += opmohobbm(i + 124, v::bigptr0 + at, i);
    hero = {360, 180};
    setvisualpage(1 - v::page);
    v::a = 11;
    v::b = 6;
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    npc(0) = {v::x, v::y - 30};
    npc(1) = {v::x, v::y + 30};
    npc(2) = {320, v::y};
    npc(3) = {v::x - 80, v::y};
    keep(hero, 0);
    for (int i = 0; i < 4; i++) keep(npc(i), (i + 1));
    go(hero, 0, pic(2, 8), 0, 2, 150);
    go(npc(0), 0, pic(2, 48), 1, 2, 150);
    go(npc(1), 0, pic(2, 24), 2, 2, 150);
    go(npc(2), 0, pic(2, 32), 3, 2, 150);
    go(npc(3), 0, pic(5, 0), 4, 5, 150);
    colorp(16, 100, 0, 0);
    marks(npc(3), 10, -30, 5, 1, 9, 1500);
    say(npc(3), -60, -60, 0x5C, 1);
    marks(npc(3), 10, -30, 5, 1, 9, 1500);
    say(npc(3), -60, -60, 0x5D, 1);
    v::vocs[0] = 11;
    vocpop(-1);
    say(npc(3), -60, -60, 0x5E, 1);
    marks(npc(2), 10, -30, 9, 1, 9, 1500);
    say(npc(2), -30, -60, 0x5F, 14);
    say(npc(3), -60, -60, 0x60, 1);
    go(npc(3), 0, pic(5, 1), 4, 5, 150);
    say(npc(2), -30, -60, 0x61, 3);
    markpop(v::lunix[3], v::luniy[3], msk(5, 1), v::bak0(4));
    marks(npc(2), 10, -30, 5, 1, 9, 1500);
    go(npc(2), 6, pic(2, 32), 3, 0, 150);
    go(npc(2), 4, pic(5, 2), 3, 5, 150);
    mark(npc(2), 10, -30, 5, 1, 9);
    say(npc(2), -30, -80, 0x62, 3);
    go(npc(2), 0, pic(5, 3), 3, 5, 150);
    setvisualpage(v::page);
    putbbm(v::x - 40, v::y - 120, v::puter[1], 0);
    putbbm(v::x - 80, v::y - 90, v::puter[1] + 8400, 0);
    putbbm(v::x - 40, v::y - 90, v::puter[1], 0);
    putbbm(v::x, v::y - 90, v::puter[1] + 7200, 0);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    aniputo(0, 2, 260, 50, v::bigptr4, 500, 1, 0, 0, 2, 0, 0);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    putbbm(v::x - 40, v::y - 120, v::puter[1], 0);
    putbbm(v::x - 40, v::y - 120, v::puter[1], 1);
    putbbm(v::x - 40, v::y - 150, v::puter[1], 0);
    putbbm(v::x - 40, v::y - 150, v::puter[1], 1);
    go(npc(2), 0, pic(2, 32), 3, 0, 150);
    go(hero, 0, pic(2, 8), 0, 0, 150);
    go(npc(1), 0, pic(2, 24), 2, 0, 150);
    go(npc(1), 4, pic(2, 24), 2, 2, 150);
    go(npc(1), 0, pic(2, 24), 2, 0, 150);
    say(npc(1), -30, 60, 0x63, 11);
    colorp(16, 0, 0, 0);
}

void akira() {
    openwalk(69);
    hero = {320, 180};
    opmohobbm(127, v::bigptr0, 0);
    opmohobbm(128, v::bigptr0 + 756, 1);
    setvisualpage(1 - v::page);
    v::a = 32;
    v::b = 14;
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    npc(0) = {v::x + 40, v::y};
    npc(1) = {v::x - 40, v::y};
    npc(2) = {v::x, v::y - 30};
    keep(hero, 0);
    for (int i = 0; i < 3; i++) keep(npc(i), (i + 1));
    go(hero, 0, pic(2, 8), 0, 0, 150);
    go(npc(0), 0, pic(2, 48), 1, 0, 150);
    go(npc(1), 0, pic(2, 24), 2, 0, 150);
    go(npc(2), 0, pic(2, 32), 3, 0, 150);
    colorp(16, 100, 0, 0);
    marks(hero, 30, -30, 5, 1, 9, 1500);
    say(hero, -60, 60, 0x64, 4);
    marks(npc(2), 10, -30, 5, 1, 9, 1500);
    go(npc(2), 3, pic(2, 32), 3, 0, 150);
    say(npc(2), -60, -60, 0x65, 14);
    go(npc(0), 3, pic(2, 48), 1, 0, 150);
    say(npc(0), -60, 60, 0x66, 5);
    delay(1500);
    go(hero, 3, pic(2, 8), 0, 0, 150);
    say(hero, -60, 60, 0x67, 4);
    marks(npc(2), 10, -30, 4, 1, 9, 1500);
    go(npc(2), 0, pic(2, 32), 3, 1, 150);
    setvisualpage(v::page);
    setfillstyle(1, 0);
    bar(20, 20, 620, 330);
    put(hero, 2, 11);
    put(npc(0), 2, 51);
    put(npc(1), 2, 27);
    put(npc(2), 2, 33);
    mark(npc(2), 10, -30, 5, 1, 9);
    txtput(0x68, 260, 80, 14, 1);
    setvisualpage(1 - v::page);
    delay(1500);
    for (int i = 0; i < 2; i++) {
        bar(260, 80, 520, 100);
        txtput(i + 105, 260, 80, 14, 1);
        delay(1500);
    }
    setvisualpage(v::page);
    pagecopy(0, 0, 0, 1);
    setvisualpage(1 - v::page);
    marks(npc(2), 10, -30, 5, 1, 9, 1500);
    say(npc(2), -60, -60, 0x6B, 14);
    marks(npc(0), 20, -30, 1, 1, 9, 1500);
    say(npc(0), -30, 60, 0x6C, 5);
    colorp(16, 120, 0, 8);
    super_smov(600, 30, 40, 320, 0, 10, 200, v::bigptr1, 0, 0, 1, 10, 0);
    colorp(16, 100, 0, 8);
    go(npc(0), 0, pic(2, 48), 1, 2, 150);
    say(npc(0), -60, 60, 0x6E, 5);
    delay(1500);
    say(npc(2), -60, -60, 0x6F, 14);
    movelll(0, 1);
    opentxt(1, 0);
    colorp(16, 0, 0, 0);
}

i16 opdoor_g() {
    v::daitay = 1;
    v::aa = 432;
    mra1(44);
    opentxt(1, 2);
    mfmk({59, 49, 0, 0});
    openpt(0, 5, v::bigptr0);
    for (int i = 0; i < 3; i++) scroll(1, 0, -1);
    pagecopy(0, 0, 0, 0);
    movesss(0, 1, 0);
    go(npc(1), 9, pic(2, 24), 2, 0, 150);
    go(npc(1), 5, pic(2, 24), 2, 3, 150);
    go(npc(1), 0, pic(2, 24), 2, 0, 150);
    marks(npc(1), 20, -30, 5, 1, 9, 1500);
    putbbm(v::x, v::y - 120, v::puter[1] + 32400, 0);
    putbbm(v::x, v::y - 90, v::puter[1] + 33000, 0);
    putbbm(v::x, v::y - 120, v::puter[1] + 32400, 1);
    putbbm(v::x, v::y - 90, v::puter[1] + 33000, 1);
    v::puter[0][208] = 54;
    v::puter[7][208] = 11;
    v::puter[0][240] = 55;
    go(npc(1), 0, pic(2, 24), 2, 1, 150);
    say(npc(1), -60, -60, 0x73, 11);
    go(npc(1), 0, pic(5, 0), 2, 5, 150);
    say(npc(1), -60, -60, 0x74, 11);
    mark(hero, 10, -30, 6, 1, 8);
    marks(npc(1), 20, -30, 7, 1, 9, 1500);
    mark(hero, 10, -30, 0, 3, 8);
    marks(npc(1), 20, -30, 9, 1, 9, 1500);
    go(npc(1), 0, pic(5, 1), 2, 5, 150);
    say(npc(1), -60, -60, 0x75, 11);
    movelll(0, 0);
    go(hero, 13, pic(2, v::daitay * 8), 0, 0, 150);
    opentxt(1, 0);
    hero = {320, 180};
    v::aa = 2227;
    return 45;
}

void updance() {
    v::walk_pd = 255;
    v::pd_a = 0;
    v::pd_b = 0;
    v::lovepd = 0;
    v::ftcheck = 1;
    v::aa = v::xy;
    v::lunix[0] = 58;
    v::lunix[1] = (int)(v::progress - 18) / 2 + 4;
}

i16 gtodream() {
    mra1(59);
    opentxt(1, 2);
    mfmk({61, 125, 126, 127, 0});
    openpt(0, 5, v::bigptr0);
    opmohobbm(72, v::bigptr0 + 1512, 0);
    opmohobbm(72, v::bigptr0 + 2268, 1);
    for (int i = 0; i < 2; i++) scroll(1, 0, -1);
    pagecopy(0, 0, 0, 0);
    colors_s(2);
    u8 nothing = 0;  // 원본은 저장된 배경 없이 부른다
    markpop(320, 120, v::puter[6] + 8626, &nothing);
    sp_imag(320, 120, 8022 + v::puter[6], v::puter[6] + 8626, v::bak0(8), 0, 0);
    super_smov(300, 30, 300, 150, 0, 4, 100, v::bigptr0 + 32000, 0, 0, 1, 0, 0);
    colorp(16, 0, 0, 2);
    setfillstyle(0, 1);
    bar(0, 0, 639, 349);
    p_imag(320, 180, pic(2, 27), msk(2, 27), 0);
    p_imag(320, 120, pic(5, 1), msk(5, 1), 0);
    colorp(16, 100, 0, 2);
    for (int i = 0; i < 5; i++) {
        speak_w(240, 40, 0, 0, i + 119, 1, 2);
        delay(v::mdaly * 1200);
        setfillstyle(0, 1);
        bar(200, 0, 600, 119);
    }
    talkpop(320, 150, 4, 1, v::bak0(9));
    for (int i = 0; i < 2; i++) {
        speak_w(250, 240, 0, 0, i + 124, 11, 2);
        delay(v::mdaly * 1200);
        setfillstyle(0, 1);
        bar(100, 210, 600, 290);
    }
    colorp(16, 0, 0, 2);
    pagecopy(0, 0, 0, 1);
    movesss(0, 1, 0);
    go(npc(1), 5, pic(2, 24), 2, 0, 0);
    go(npc(1), 5, pic(2, 24), 2, 3, 0);
    go(npc(1), 0, pic(5, 0), 2, 5, 0);
    go(npc(2), 13, pic(2, 32), 3, 2, 0);
    go(npc(2), 0, pic(2, 32), 3, 0, 0);
    colorp(16, 100, 0, 2);
    delay(1200);
    go(npc(1), 0, pic(2, 24), 2, 1, 0);
    marks(npc(1), 0, -30, 5, 1, 9, 1500);
    say(npc(1), -60, -60, 0x6D, 11);
    say(npc(0), -20, 60, 0x7E, 5);
    marks(npc(1), 0, -30, 5, 1, 9, 1500);
    say(npc(1), -60, -60, 0x7F, 11);
    say(hero, -30, 60, 0x80, 4);
    marks(npc(1), 0, -30, 5, 1, 9, 1500);
    say(npc(1), -60, -60, 0x81, 11);
    say(npc(1), -60, -60, 0x82, 11);
    gpin(2, 79);
    movelll(0, 0);
    opentxt(1, 0);
    v::aa = here();
    return 59;
}

