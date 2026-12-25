// 이벤트 3 (MFKDLM6 등)
#include <cmath>

#include "stage.h"

void lato() {
    covdlm(0x5);
    bagload(43, 1);
}

i16 help_fala() {
    mra1(31);
    cast(0) = {320, 180};
    mfmk({45, 44, 40, 41, 0, 0, 0, 0});
    openpt(0, 5, v::bigptr0);
    opentxt(1, 2);
    int at = 4000;
    for (int i = 0; i < 5; i++) {
        at += opmohobbm(i + 119, v::bigptr0 + at, i);
    }
    cast(2) = {v::sxy[0].x, 30};
    for (int j = 0; j < 7; j++) {
        v::aa = v::a;
        v::bb = v::b;
        v::b--;
        msetactivepage(v::page);
        movepage1(j <= 3);
        if (j == 3) go(cast(2), 0, pic(5, 0), 2, 5, 100);
        msetactivepage(1 - v::page);
    }
    v::sxy[2].y += 90;
    v::sxy[0].y += 90;
    cast(1) = {v::sxy[0].x, v::sxy[0].y};
    pagecopy(0, 0, 0, 0);
    wipe(cast(0), 0);
    go(cast(0), 4, pic(2, 8), 0, 3, 100);
    go(cast(0), 0, pic(2, 8), 0, 0, 100);
    keep(cast(1), 1);
    go(cast(1), 3, pic(2, 48), 1, 2, 100);
    go(cast(1), 0, pic(2, 48), 1, 0, 100);
    delay(v::mdaly * 500);
    say(cast(2), -60, -40, 0xC, 14);
    delay(v::mdaly * 200);
    say(cast(2), -60, -60, 0xD, 14);
    delay(v::mdaly * 200);
    say(cast(2), -60, -60, 0xE, 14);
    delay(v::mdaly * 200);
    go(cast(1), 3, pic(2, 48), 1, 0, 100);
    delay(v::mdaly * 200);
    say(cast(1), -60, -80, 0xF, 5);
    delay(v::mdaly * 200);
    go(cast(1), 3, pic(2, 48), 1, 0, 200);
    delay(v::mdaly * 200);
    colorp(100, 130, 0, 8);
    watershow();
    // 원본은 마지막 인자(음성)를 빠뜨렸다. 스택에 남은 값이 쓰이지만 소리는 나지 않는다
    m_sada(v::sxy[1].x + 20, 30, v::mohg[3], v::mohk[3], v::mohg[4], v::mohk[4], v::bigptr1 + 45000, pic(2, 51), msk(2, 51), v::sxy[1].x,
           v::sxy[1].y, 1, 0);
    say(cast(1), -30, -40, 0x10, 5);
    go(cast(1), 5, pic(2, 48), 1, 7, 100);
    delay(v::mdaly * 200);
    mark(cast(1), 10, -30, 7, 1, 10);
    say(cast(2), -60, -60, 0x11, 14);
    delay(v::mdaly * 200);
    say(cast(2), -60, -60, 0x12, 14);
    delay(v::mdaly * 200);
    say(cast(1), -60, -40, 0x13, 5);
    delay(v::mdaly * 200);
    marks(cast(0), 10, -30, 5, 1, 10, 1200);
    speak_w(v::sxy[0].x - 40, v::y - 40, 0, 0, 0x14, 4, 1);
    go(cast(0), 3, pic(2, 8), 0, 0, 200);
    go(cast(0), 4, pic(2, 8), 0, 2, 200);
    go(cast(0), 3, pic(2, 8), 0, 0, 200);
    say(cast(1), -120, -40, 0x15, 5);
    say(cast(2), -60, -60, 0x16, 5);
    for (int k = 0; k < 6; k++) {
        go(cast(0), 3, pic(2, 8), 0, 0, 200);
        pshow(k);
        m_sada(v::sxy[0].x + 20, 0, v::mohg[3], v::mohk[3], v::mohg[4], v::mohk[4], v::bigptr1 + 45000, pic(2, 11), msk(2, 11), v::sxy[0].x,
               v::sxy[0].y, 1, 0);
    }
    cast(11) = {v::sxy[0].x + 40, v::sxy[0].y};
    getimage(v::sxy[0].x + 40, v::sxy[0].y, v::sxy[0].x + 79, v::sxy[0].y + 39, v::bak0(3));
    go(cast(0), 0, pic(5, 2), 0, 5, 100);
    go(cast(11), 0, pic(5, 3), 3, 5, 100);
    delay(v::mdaly * 200);
    colors_s(2);
    colorp(16, 140, 1, 10);
    pomwater();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    setvisualpage(1 - v::page);
    go(cast(0), 0, pic(2, 8), 0, 0, 100);
    no_pimage(v::sxy[0].x + 40, v::sxy[0].y, v::bak0(3));
    delay(v::mdaly * 200);
    go(cast(2), 0, pic(5, 1), 2, 5, 100);
    say(cast(2), -60, -60, 0x17, 14);
    say(cast(2), -40, -60, 0x18, 14);
    say(cast(0), -40, 60, 0x19, 4);
    colorp(16, 0, 0, 0);
    return sicks();
}

i16 sicks() {
    openwalk(38);
    mfmk({33, 34, 0, 0, 0, 0, 0, 0});
    openpt(0, 5, v::bigptr0 + 36288);
    cast(0) = {320, 180};
    v::a = 14;
    v::b = 5;
    dito1();
    pagecopy(0, 0, 0, 1);
    msetactivepage(1 - v::page);
    cast(10) = {v::x, v::sxy[0].y + 30};
    cast(11) = {v::sxy[0].x - 80, v::sxy[0].y + 60};
    cgetimage(v::sxy[0].x, v::sxy[0].y, v::sxy[0].x + 39, v::sxy[0].y + 29, v::bak0(0));
    cgetimage(v::sxy[10].x, v::sxy[10].y, v::sxy[10].x + 39, v::sxy[10].y + 29, v::bak0(9));
    cgetimage(v::sxy[11].x, v::sxy[11].y, v::sxy[11].x + 39, v::sxy[11].y + 29, v::bak0(10));
    go(cast(0), 0, pic(2, 48), 0, 3, 100);
    go(cast(10), 0, pic(2, 8), 9, 0, 100);
    go(cast(11), 0, pic(3, 0), 10, 0, 100);
    luni(4, pic(3, v::p_luni[4] * 8));
    pagecopy(0, 0, 0, 0);
    cast(5) = {360, 180};
    colorp(16, 100, 0, 0);
    mark(cast(0), 10, -30, 5, 0, 6);
    mark(cast(11), 10, -30, 5, 0, 8);
    delay(v::mdaly * 1200);
    say(cast(5), -60, -60, 0x1A, 14);
    go(cast(0), 0, pic(2, 48), 0, 1, 100);
    say(cast(0), -60, -60, 0x1B, 5);
    go(cast(10), 0, pic(2, 8), 9, 3, 100);
    mark(cast(10), 40, -20, 5, 2, 7);
    delay(v::mdaly * 1200);
    mark(cast(10), 40, -20, 0, 3, 7);
    say(cast(10), -60, 60, 0x1C, 4);
    mark(cast(0), 10, -30, 3, 0, 6);
    say(cast(0), -30, -60, 0x1D, 5);
    say(cast(10), -60, 60, 0x1E, 4);
    delay(v::mdaly * 200);
    go(cast(11), 3, pic(3, 0), 10, 3, 100);
    say(cast(11), -60, 60, 0x1F, 11);
    go(cast(10), 5, pic(2, 8), 9, 1, 200);
    mark(cast(10), 40, -20, 5, 2, 7);
    delay(v::mdaly * 1200);
    mark(cast(10), 40, -20, 0, 3, 7);
    say(cast(10), -60, 60, 0x20, 4);
    delay(v::mdaly * 800);
    go(cast(0), 3, pic(2, 48), 0, 1, 100);
    say(cast(0), -30, -60, 0x21, 5);
    mark(cast(0), 10, -30, 5, 0, 6);
    delay(v::mdaly * 1200);
    mark(cast(0), 10, -30, 0, 3, 6);
    go(cast(0), 3, pic(2, 48), 0, 1, 100);
    say(cast(0), -30, -60, 0x22, 5);
    mark(cast(0), 10, -30, 9, 0, 6);
    say(cast(0), -30, -60, 0x23, 5);
    mark(cast(10), 40, -20, 5, 2, 7);
    delay(v::mdaly * 1200);
    mark(cast(10), 40, -20, 0, 3, 7);
    say(cast(10), -60, 60, 0x24, 4);
    go(cast(10), 0, pic(2, 8), 9, 0, 200);
    say(cast(10), -60, 60, 0x25, 4);
    mark(cast(0), 10, -30, 5, 0, 6);
    delay(v::mdaly * 800);
    mark(cast(0), 10, -30, 0, 3, 6);
    say(cast(0), -30, -60, 0x26, 5);
    say(cast(10), 60, -20, 0x27, 4);
    say(cast(10), 60, -20, 0x28, 4);
    go(cast(0), 0, pic(5, 0), 0, 5, 100);
    delay(v::mdaly * 800);
    say(cast(10), 60, -20, 0x29, 4);
    go(cast(0), 0, pic(5, 1), 0, 5, 100);
    say(cast(11), -60, 60, 0x2A, 11);
    go(cast(0), 0, pic(2, 48), 0, 2, 100);
    go(cast(10), 0, pic(2, 8), 9, 2, 100);
    delay(v::mdaly * 800);
    say(cast(11), -180, -60, 0x2B, 11);
    say(cast(11), -180, -60, 0x2C, 11);
    delay(v::mdaly * 200);
    mark(cast(0), 10, -30, 8, 0, 6);
    say(cast(0), -30, -60, 0x2D, 5);
    delay(v::mdaly * 200);
    say(cast(11), -180, -60, 0x2E, 11);
    go(cast(11), 8, pic(3, 0), 10, 1, 200);
    go(cast(11), 22, pic(3, 0), 10, 2, 200);
    no_pimage(v::sxy[11].x, v::sxy[11].y, v::bak0(10));
    go(cast(0), 5, pic(2, 48), 0, 0, 100);
    go(cast(0), 0, pic(2, 48), 0, 3, 100);
    delay(v::mdaly * 200);
    say(cast(0), -30, -80, 0x2F, 5);
    delay(v::mdaly * 200);
    say(cast(10), -60, 60, 0x30, 4);
    go(cast(10), 8, pic(2, 8), 9, 0, 200);
    no_pimage(v::sxy[10].x, v::sxy[10].y, v::bak0(9));
    no_pimage(v::sxy[0].x, v::sxy[0].y, v::bak0(0));
    cast(0) = {320, 180};
    cgetimage(320, 180, 359, 209, v::bak0(0));
    go(cast(0), 0, pic(2, v::daitay * 8), 0, 1, 100);
    opentxt(1, 0);
    xys();
    v::aa = v::xy;
    return 38;
}

// 물방울 여섯을 (330, 160) 둘레에 놓는다. 각도를 라디안으로 쓰므로 고르게 놓이지 않는다. 원본 그대로다
static void drops(int turn) {
    constexpr double R = 75, WIDE = 1.829;  // 화면 비율에 맞춘 가로 늘임
    const int w = (v::mohg[0][0] + 1) / 2, h = (v::mohg[0][2] + 1) / 2;
    for (int i = 0; i < 6; i++) {
        const double t = i * 45.0 + turn;
        i16 x = i16(i16(std::cos(t) * R) * WIDE), y = i16(std::sin(t) * R);
        npc(i + 2) = {x + 330 + (x < 0 ? -w : w), y + 160 + (y < 0 ? -h : h)};
    }
}
static void showDrops() {
    for (int j = 0; j < 2; j++) {
        msetactivepage(v::page - j);
        for (int i = 0; i < 6; i++) p_imag(v::lunix[i + 2], v::luniy[i + 2], v::mohg[0], v::mohk[0], 0);
        setvisualpage(v::page - j);
    }
}

void watershow() {
    drops(0);
    for (int i = 0; i < 6; i++) {
        const Who p = npc(i + 2);
        getimage(p.x, p.y, p.x + v::mohg[0][0], p.y + v::mohg[0][2], v::bigptr1 + i * 6000);
        putmark(p.x, p.y, v::mohk[0], 15);
    }
    delay(v::mdaly * 200);
    showDrops();
}

void pshow(i16 n) {
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 2; j++) {
            msetactivepage(v::page - j);
            cputimage(v::lunix[i + 2], v::luniy[i + 2], v::bigptr1 + i * 6000, 0);
            setvisualpage(v::page - j);
        }
    drops((n + 1) % 3 * 15);
    for (int i = 0; i < 6; i++) {
        const Who p = npc(i + 2);
        cgetimage(p.x, p.y, p.x + v::mohg[0][0], p.y + v::mohg[0][2], v::bigptr1 + i * 6000);
    }
    showDrops();
}

void pomwater() {
    for (int i = 0; i < 6; i++) cputimage(v::lunix[i + 2], v::luniy[i + 2], v::bigptr1 + i * 6000, 0);
    pagecopy(0, 0, 0, 0);
    for (int i = 0; i < 6; i++) {
        cgetimage(v::lunix[i + 2] - 10, v::luniy[i + 2] - 5, v::lunix[i + 2] + v::mohg[1][0] - 10, v::luniy[i + 2] + v::mohg[1][2] - 5,
                  v::bigptr1 + i * 6000);
        p_imag(v::lunix[i + 2] - 10, v::luniy[i + 2] - 5, v::mohg[1], v::mohk[1], 0);
    }
    setvisualpage(v::page);
    delay(v::mdaly * 200);
    msetactivepage(1 - v::page);
    for (int i = 0; i < 6; i++) p_imag(v::lunix[i + 2] - 15, v::luniy[i + 2] - 10, v::mohg[2], v::mohk[2], 0);
    setvisualpage(1 - v::page);
    delay(v::mdaly * 200);
    colorp(16, 100, 0, 10);
    msetactivepage(v::page);
    for (int i = 0; i < 6; i++) cputimage(v::lunix[i + 2] - 10, v::luniy[i + 2] - 5, v::bigptr1 + i * 6000, 0);
    setvisualpage(v::page);
}

i16 gtofare() {
    covdlm(0x6);
    covdlm(0x7);
    fight(25, 0);
    covdlm(0x8);
    v::aa = 2143;
    return 60;
}

i16 gtoss() {
    covdlm(0x9);
    return v::lunix[0];
}

i16 mfkgo2() {
    v::daitay = 1;
    for (int i = 11; i < 18; i++) covdlm(i);
    v::aa = 2099;
    return 33;
}

i16 holykng() {
    v::daitay = 1;
    for (int i = 18; i < 23; i++) covdlm(i);
    v::aa = 356;
    return 101;
}

i16 falis_0() {
    v::daitay = 1;
    covdlm(0x17);
    covdlm(0x18);
    v::aa = 2079;
    return 145;
}

void mdragon_0() {
    v::daitay = 1;
    covdlm(0x19);
    covdlm(0x1A);
    v::aa = v::a;
    v::bb = v::b;
    v::walk_pd = 0;
}

i16 mdragon_1() {
    v::daitay = 1;
    covdlm(0x1B);
    v::aa = 1047;
    return 124;
}

void mdragon_2() {
    v::daitay = 1;
    covdlm(0x1C);
    covdlm(0x1D);
    v::aa = v::a;
    v::bb = v::b;
    v::walk_pd = 0;
}

i16 yoba() {
    v::daitay = 1;
    covdlm(0x1E);
    covdlm(0x1F);
    v::aa = 306;
    return 89;
}

i16 sonik_0() {
    v::daitay = 1;
    covdlm(0x20);
    v::daitay = 4;
    v::aa = 1889;
    return 125;
}

i16 sonik_1() {
    mra1(v::opwt);
    return i16(walk_0(v::opwt));
}

i16 sonik_2() {
    covdlm(0x21);
    covdlm(0x22);
    v::aa = 2000;
    return 125;
}

i16 sonik_3() {
    covdlm(0x23);
    covdlm(0x24);
    covdlm(0x25);
    v::gofaxy = 12384;
    v::aa = 1716;
    return 125;
}

void outmor() {
    v::daitay = 1;
    for (int i = 38; i < 43; i++) covdlm(i);
    v::daitay = 2;
}

i16 bigft_0() {
    v::daitay = 2;
    covdlm(0x2B);
    return 144;
}

i16 bigft_1() {
    covdlm(0x2C);
    covdlm(0x2D);
    return 144;
}

i16 bigft_2() {
    for (int i = 46; i < 51; i++) covdlm(i);
    v::aa = 333;
    return 144;
}

void s_story() {
    v::daitay = 2;
    covdlm(0x33);
    covdlm(0x34);
}

i16 tomotach() {
    covdlm(0x35);
    v::aa = 2223;
    return 3;
}

i16 kokoro() {
    v::daitay = 2;
    covdlm(0x36);
    covdlm(0x37);
    v::aa = 2375;
    return 155;
}

void anglhs() {
    v::daitay = 2;
    covdlm(0x38);
    covdlm(0x39);
}

i16 newfrd() {
    for (int i = 58; i < 63; i++) covdlm(i);
    v::aa = 1360;
    return 163;
}

void endft() {
    v::daitay = 2;
    const int left = 12 - v::a;  // 12열까지 걸어간다
    for (int i = 0; i < abs(left); i++) pagemoves(left > 0 ? 3 : 2, 1);
    pagecopy(0, 0, 0, 0);
    covdlm(0x3F);
}

void endlove() {
    v::daitay = 2;
    if (v::progress < 45) {
        covdlm(0x40);
        return;
    }
    for (int i = 65; i < 76; i++) covdlm(i);
    covdlm(0x57);
    covdlm(0x58);
    // 원본은 마지막 화면에서 끝없이 멈춘다. 여기서는 키를 누르면 게임을 끝낸다
    keyFlush();
    const WaitFor waiting({Waiting::Key});
    biosKey();
    gHost->over(true);
    throw Quit{};
}

