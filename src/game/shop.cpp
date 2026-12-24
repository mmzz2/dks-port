// 상점, 여관, 보물 상자, 맵의 장치 (MFKBIB, MFKGKN)
#include "game.h"

void kos(i16 n) { v::bakos[n] = 0; }

void newko() {  // 처음 몇 상자에 든 것
    static const u16 first[] = {7, 2, 13, 20, 1, 13, 1, 200, 300, 2, 2, 2, 2};
    memcpy(v::bakos, first, sizeof first);
}

// 돈을 더한다. 원본의 넘침 검사는 듣지 않아서, 그냥 16비트로 돈다
void moneysup(i16 n) { v::moneys = i16(v::moneys + n); }

i16 bagair() {
    i16 n = 0;
    for (int i = 0; i < 45; i++) n += v::BAG[i * 2] == 0;
    return n;
}

// 물건 item을 n개 넣는다(음수면 뺀다). 자리가 없으면 1, 뺄 것이 없으면 -1
i16 bagload(u16 item, i16 n) {
    int i = 0;
    while (i < 45 && v::BAG[i * 2] != item) i++;
    if (i == 45) {
        for (i = 0; i < 45; i++)
            if (!v::BAG[i * 2] && n > 0) {
                v::BAG[i * 2] = u8(item), v::BAG[i * 2 + 1] = u8(n);
                break;
            }
    } else {
        u8* have = v::BAG + i * 2;
        if (have[1] + n < 101) {
            have[1] = u8(have[1] + n);
            if (!have[1]) have[0] = 0;
        } else n = i16(99 - have[1]), have[1] = 99;
    }
    if (i < 45) return 0;
    if (n < 0) return -1;
    i16 r = 2;
    if (bigss(i16(item), 0, 0, 0, 5) == 0) {
        speak_w(400, 20, 0, 0, 0x1D1, 11, 2);
        speak_w(400, 70, 0, 0, 0x1D2, 11, 2);
        r = yasno(400, 70, 2, 112, 1, 0, 0, 0, 0, 0);
    }
    if (r == 2) {  // 대신 버릴 물건을 고른다. 원본은 결과를 쓰지 않고 45칸 앞의 두 바이트를 덮는다
        i16 drop = 1;
        while (drop >= 0) {
            drop = bigwin_1(1, 2);
            i16 sure = 0;
            if (bigss(i16(item), 0, 0, 0, 5) == 0) {
                sexwintxt(400, 20, 0x1D3, 0, 0, 0, drop + 99, 1);
                sure = checkyasno(400, 70);
            }
            if (sure == 0 || sure == 2) drop = -1;
        }
        ds<u8>(u16(0xD5E + drop * 2)) = u8(item);
        ds<u8>(u16(0xD5F + drop * 2)) = u8(n);
    }
    return 1;
}

void sdchag() {
    for (int i = 0; i < 8; i++)
        if (u8 item = v::SB(0)[i]) bagload(item, 1);
}

i16 gpin(i16 who, u8 spell) {
    for (i16 i = 0; i < 20; i++)
        if (!v::GP(who)[i]) return v::GP(who)[i] = spell, i;
    return -1;
}

// 보물 상자
void bagpop(i16 i) {
    const u8 kind = v::ba[i], no = v::baNo[i];
    if (kind && kind < 3) {  // 뚜껑이 열린 그림으로 바꾼다
        vocpop(1);
        for (i16 pg = 0; pg < 2; pg++) {
            msetactivepage(i8(pg));
            putimage(320, 180, v::bak[0], COPY_PUT);
            p_imag(320, 180, v::ssf(0x1F56), v::ssf(0x21B2), 0);
            getimage(320, 180, 359, 209, v::bak[0]);
            fimg(v::daitay * 8 + v::vd + 1, 320, 180, 2);
        }
        msetactivepage(0);
    }
    const u16 what = v::bakos[no];
    if (!what) return speak_w(320, 100, 0, 0, 0x28, 14, 1);
    window_p(312, 95, 504, 140);
    txtput(0x29, 320, 100, 14, 1);
    if (kind < 2) txtput(i16(what + 99), 352, 100, 3, 1);
    else ss123(352, 100, what, 1, 11, 4, 1), txtput(0x189, 432, 100, 3, 1);
    const i16 keep = kind < 2 ? bigss(i16(what), 0, 0, 0, 5) : i16(0);
    if (keep == 1) bagload(what, 1), kos(no), dlkey(35);
    else if (keep == 0) {
        speak_w(50, 50, 0, 0, 0x181, 5, 2);
        speak_w(100, 100, 0, 0, 0x182, 5, 2);
        if (yasno(100, 100, 2, 32, 0, 0, 0, 0, 0, 0) == 1) {
            bool full = false;
            if (kind < 2) full = bagload(what, 1) == 1;
            else moneysup(i16(what));
            if (full) speak_w(200, 150, 0, 0, 0x183, 3, 2);
            else kos(no);
        }
    }
    pagecopy(0, 0, 0, 1);
}

// ── 맵의 장치 (LBR3의 표). gkans가 1이면 글, 2면 문이 열리고, 3이면 다른 곳으로 간다. 12는 이미 연 문 ──
i16 gknpop(i8 i) {
    const u8 no = v::gkan[i];
    u8& state = v::gkans[no - 1];
    if (!state || !no) return speak_w(120, 80, 0, 0, 0x28, 14, 1), i16(0);
    saveload(no - 1, 5);
    if (state == 1) speak_w(120, 80, 0, 0, v::sexs_p[0], 11, 1);
    else if (state == 2) {
        vocpop(3);
        gkandoor(no - 1);
        state = 12;
    } else if (state == 3) return gknexit(), i16(1);
    return 0;
}

// sexs_p: [0]과 [2]가 바꿀 칸, [1]과 [3]이 새 타일, [4]면 이야기가 넘어가고, [5]면 화면에도 그린다
void gkandoor(i16 no) {
    const i16* p = v::sexs_p;
    u8 *tile = v::puter[0], *wall = v::puter[7];
    if (p[0] > 0) tile[u16(p[0])] = u8(p[1]);
    if (p[2] > 0) tile[u16(p[2])] = u8(p[3]);
    wall[u16(p[2])] = 0;
    u8& w = wall[u16(p[0])];
    if (w < 10 || w == 18) w = 0;
    if (p[4] > 0) v::progress++, v::gkans[no] = 0;
    if (p[5] <= 0) return;
    for (int k = 0; k < 2; k++) {
        const u16 at = u16(p[k * 2]), cx = u16(at % v::d), cy = u16(at / v::d);
        if (cx <= u16(v::a + 13) && cx >= u16(v::a) && cy <= u16(v::b + 9) && cy >= u16(v::b))
            putbbm((cx - v::a) * 40 + 40, (cy - v::b) * 30 + 30, v::puter[1] + (k ? 0x708 : 0x4B0), 0);
    }
}

void gknexit() {
    colors_s(4);
    v::lunix[0] = v::sexs_p[0];
    v::aa = v::sexs_p[1];
}

// 이미 연 문을 맵에 반영한다
void insergkn() {
    for (int i = 0; i < 5; i++)
        if (v::gkan[i] && v::gkans[v::gkan[i] - 1] == 12) saveload(v::gkan[i] - 1, 5), gkandoor(v::gkan[i] - 1);
}

// ── 상점과 여관 ──
static void money(i16 x, i16 y, i16 label, u16 n, u16 ms = 0, i16 keep = 1) {
    opentxt(1, 0);
    sexwintxt(x, y, label, n, ms, 0, 0, keep);
}

// 물건 번호, 값, 깎아 주는지, 인사말은 맵 정보(LBR9)에서 온다
void bibmig(i16 shop) {
    const i16 X = 400, Y = 100, ROW = 20;
    struct { u8 item, qty; } cart[10];
    const u8* goods = &ds<u8>(u16(0x817 + shop * 10));
    const u16* price = &ds<u16>(u16(0x840 + shop * 20));
    opentxt(1, 1);
    speak_w(360, 40, 0, 0, 4, 14, 2);
    get();
    v::key = 0, v::mok = 0;
    const i16 what = i8(yasno(360, 40, 2, 80, 0, 0, 0, 0, 0, 0));
    pagecopy(0, 0, 0, 1);
    if (what == 1) {  // 사기
        u16 total = 0;
        int n = 0, kinds = 0;
        money(360, 30, 0x1A7, u16(v::moneys));
        opentxt(1, 1);
        speak_w(40, 40, 0, 0, ds<i16>(u16(0x890 + shop * 10)), 12, 2);
        window_p(X - 16, Y - 30, X + 160, Y + 160);
        txtput(7, X, Y - 20, 4, 1);
        while (kinds < 10 && goods[kinds]) kinds++;
        const i16 done = i16(kinds + 1), ask = 30 * 80 + 25, talk = 250 * 80 - 4;  // 창을 지울 화면 위치
        auto wipe = [](i16 at, i16 rows, i16 bytes) { pagemove(at, at, rows, 1, bytes); };
        auto showTotal = [&] { money(400, 300, 0x1A6, total), opentxt(1, 1); };
        i16 r = 0;
        do {
            r = i8(yasno(40, 40, done, 160, 0, X, Y, i16(n), 112, 20));
            if (r > 0 && r < 20 && r != done) {
                if (n == 8 || bagair() < n) {
                    if (n == 8) speak_w(40, 300, 0, 0, 3, 12, 2);
                    else speak_w(40, 300, 0, 0, 12, 3, 2);
                    dlkey(30);
                    wipe(talk, 60, 38);
                } else {
                    speak_w(40, 300, 0, 0, 8, 4, 2);
                    speak_w(272, 80, 0, 0, 9, 11, 2);
                    const u8 qty = u8(yasno(272, 80, 2, 48, 1, 0, 0, 0, 0, 0));  // 1은 한 개, 2는 열 개
                    const u32 cost = u32(i8(qty) - 1) * price[r - 1] * 9 + u16(price[r - 1] + total);
                    if (u16(v::moneys) < cost) {
                        wipe(ask, 80, 16), wipe(talk, 60, 22);
                        speak_w(40, 300, 0, 0, 11, 3, 2);
                        dlkey(30);
                        wipe(talk, 60, 20);
                        opsd(1200);
                    } else {
                        total = u16(cost);
                        cart[n] = {u8(r - 1), qty};
                        opentxt(1, 0);
                        txtput(goods[r - 1] + 99, X, i16(n * ROW + Y), 4, 1);
                        showTotal();
                        txtput(i8(qty) - 1, X + 80, i16(n * ROW + Y), 3, 1);
                        n++;
                        opsd(800);
                        wipe(ask, 80, 16), wipe(talk, 60, 22);
                    }
                }
            }
            if (r >= 20) {  // 담은 것을 뺀다
                const int k = r - 20;
                total = u16(total - (price[cart[k].item] * ((cart[k].qty - 1) * 9) + price[cart[k].item]));
                setfillstyle(1, 0);
                bar(X - 3, i16(k * ROW + Y), X + 160, Y + 160);
                for (int i = k; i < n - 1; i++) {
                    cart[i] = cart[i + 1];
                    opentxt(1, 1);
                    txtput(cart[i].qty - 1, X + 80, i16(i * ROW + Y), 3, 1);
                    opentxt(1, 0);
                    txtput(goods[cart[i].item] + 99, X, i16(i * ROW + Y), 4, 1);
                }
                n--;
                showTotal();
            } else if (r == 0) {
                speak_w(272, 80, 0, 0, 6, 11, 2);
                r = i8(yasno(272, 80, 2, 48, 1, 0, 0, 0, 0, 0));
                if (r == 0 || r == 2) break;
                wipe(ask, 80, 16);
            } else if (r == done) break;
        } while (r >= 0);
        pagecopy(0, 0, 0, 1);
        if (r == done) {  // 계산. 두 번까지 깎아 준다
            const u16 full = total;
            const u8* haggle = &ds<u8>(u16(0x3282 + shop * 5));
            auto talkTo = [](i16 msg, bool me) { speak_w(40, me ? 230 : 40, 0, 0, msg, me ? 12 : 11, 0); };
            int i = 0;
            for (; i < 3; i++) {
                showTotal();
                speak_w(80, 60, 0, 0, i16(i + 13), 3, 2);
                r = i8(yasno(80, 60, 3, 80, 0, 0, 0, 0, 0, 0));
                if (r != 3) {
                    talkTo(19, false);
                    break;
                }
                pagecopy(0, 0, 0, 1);
                if (!haggle[i]) {
                    i = 4;
                    talkTo(68, true);
                    break;
                }
                if (i == 0) talkTo(20, true), talkTo(21, false);
                talkTo(i16(22 + i * 2), true), talkTo(i16(23 + i * 2), false);
                if (i < 2) total = u16(u32(8 - i * 2) * full / 10);
            }
            if (r == 1 && i != 3) {
                moneysup(i16(-total));
                for (int k = 0; k < n; k++) bagload(goods[cart[k].item], i16((cart[k].qty - 1) * 9 + 1));
                money(360, 30, 0x1A7, u16(v::moneys), 800, 0);
            }
        }
    }
    if (what == 2) {  // 팔기
        const i16 x = 200, y = 30, ax = 40, ay = 280;
        for (;;) {
            opentxt(1, 0);
            big_win(x, y);
            window_p(x - 176, y - 10, x - 48, y + 20);
            ss123(x - 160, y, u16(v::moneys), 1, 11, 4, 1);
            txtput(0x1A2, x - 80, y, 14, 1);
            const i16 slot = sobyret(x, y, 0, 0, 0, 0);
            opentxt(1, 1);
            u8* have = &ds<u8>(u16(0xD5E + slot * 2));  // 취소(-1)도 그대로 읽는 것이 원본 동작이다
            if (bigss(have[0], 0, 0, 0, 5) != 0) {
                opentxt(1, 1);
                speak_w(x - 40, y + 100, 0, 0, 0x23, 11, 0);
                continue;
            }
            const i16 worth = bigss(have[0], 0, 0, 0, 2);
            money(40, 120, 0x1A8, u16(worth));
            opentxt(1, 1);
            speak_w(ax, ay - 50, 0, 0, 0x21, 14, 2);
            speak_w(ax, ay, 0, 0, 0x22, 11, 2);
            const i16 sure = yasno(ax, ay, 2, 32, 1, 0, 0, 0, 0, 0);
            pagecopy(0, 0, 0, 1);
            if (sure == 1) {
                if (--have[1] == 0) have[0] = 0;
                moneysup(worth);
            }
            money(x - 160, y, 0x1A7, u16(v::moneys));
            opentxt(1, 1);
            speak_w(ax, ay - 50, 0, 0, 0x24, 14, 2);
            speak_w(ax, ay, 0, 0, 0x25, 11, 2);
            const i16 more = yasno(ax, ay, 2, 32, 0, 0, 0, 0, 0, 0);
            pagecopy(0, 0, 0, 1);
            if (more != 2) break;
        }
    }
    opentxt(1, 0);
}

// 모두 회복한다
void sexsppp(i16 dark) {
    colorp(16, dark, 0, 0);
    for (int i = 0; i < 5; i++)
        if (v::sexs(i, 0).max > 0)
            for (int k = 0; k < 8; k++) v::sexs(i, k).cur = v::sexs(i, k).max;
    colorp(16, 100, 0, 0);
}

// 0 여관, 1 아무 데서나 야영
void sleeplifeup(i16 camp) {
    if (camp == 0) {
        sexwintxt(320, 50, 0x1A6, 30, 800, 0, 0, 0);
        sexwintxt(320, 90, 0x1A7, u16(v::moneys), 800, 0, 0, 0);
        if (u16(v::moneys) < 30) return speak_w(320, 100, 0, 0, 0x32, 3, 2);
        const i16 r = checkyasno(400, 150);
        pagecopy(0, 0, 0, 1);
        if (r == 1) sexsppp(0);  // 원본도 돈을 받지 않는다
        return;
    }
    colorp(16, 0, 0, 0);
    msetactivepage(1);
    setfillstyle(1, 0);
    bar(0, 0, 639, 349);
    putimage(v::x, v::y, v::ssf(0x238A), COPY_PUT);
    setvisualpage(1);
    colorl(16, 100, 0);
    dlkey(20);
    sexsppp(0);
    msetactivepage(0);
    setvisualpage(0);
    pagecopy(0, 0, 0, 0);
}

// 셋째 인물이 만드는 물건
void ftanin() {
    i16 msg = 0x33;
    bool made = false;
    if (v::sexs(2, 0).cur == 0) msg = 0x661;
    else if (v::sexs(2, 0).max == 0) msg = 0x660;
    else if (u16(v::sexs(2, 1).cur) > 29) made = true, msg = 0x65F;
    speak_w(200, 100, 0, 0, msg, 11, 1);
    if (made) bagload(0x22, 1);
    else sexscc(2, 1, 30);
}

// 가 본 마을로 날아간다. 날지 않으면 1
i16 superjump() {
    u8 town[20];
    i16 n = 0;
    for (int i = 0; i < 20; i++)
        if (v::shxy[i]) town[n++] = u8(i);
    if (!n) return speak_w(200, 100, 0, 0, 0x663, 11, 1), i16(1);
    speak_w(400, 20, 0, 0, 0x662, 11, 2);
    window_p(112, 15, 280, n * 20 + 20);
    for (i16 i = 0; i < n; i++) txtput(town[i] + 0x664, 120, i * 20 + 20, 12, 1);
    const i16 r = yasno(120, 20, n, 80, 0, 0, 0, 0, 0, 0);
    pagecopy(0, 0, 0, 1);
    if (r < 1) return 1;
    v::opwt = 1;
    v::aa = v::shpxy[town[r - 1]];
    v::mok = 10;
    if (v::noFront == 2) v::noFront = 0, v::gofaxy = 0x3060, v::daitay = v::daitaybk, v::daitaybk = 0;
    jumpup(0);
    v::exitss = 3;
    v::x = 320, v::y = 180;
    return -1;
}

// 세계 지도 그림
void mapop(i16 x, i16 y) {
    x = i16(x * 8) / 8;
    open_t(20, 0, i16(x / 8 + y * 80), 400, 316);
    if (v::opwt == 1) p_imag(v::a * 2 + x + 14, v::b * 2 + y + 10, v::ssf(0x470), v::ssf(0x524), 0);
    dlkey(150);
    pagecopy(0, 0, 0, 1);
}
