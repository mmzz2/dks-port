// 필드 메뉴: 상태, 장비, 마법, 소지품, 설정 (MFKWIN, MFKHPMP)
#include <cstdio>

#include "game.h"

// 돈이나 개수를 보여 주는 작은 창. label은 앞의 글, unit은 뒤의 글, name은 숫자 대신 보일 글
void sexwintxt(i16 x, i16 y, i16 label, u16 num, u16 ms, i16 unit, i16 name, i16 keep) {
    if (name == 0 && unit == 0) speak_w(x, y, 0, 0, label, 14, 2);
    else window_p(x - 16, y - 10, x + 180, y + 20), txtput(label, x, y, 14, 1);
    if (name == 0) {
        ss123(x + 64, y, num, 1, 11, 4, 1);
        if (unit) txtput(unit, x + 160, y, 14, 1);
    } else txtput(name, x + 80, y, 3, 1);
    if (keep != 1) {
        delay(ms);
        setvisualpage(1);
        pagecopy(0, 0, 0, 1);
        setvisualpage(0);
    }
}

static i16 nameOf(int who) { return v::sexs(who, 9).max; }
static i16 titleOf(int who) { return v::sexs(who, 9).cur; }
static void status(i16 x, i16 y, int who, int k, int digits) { ss123(x, y, u16(v::sexs(who, k).cur), 1, 3, i8(digits), 1); }

// 살아 있는 일행의 이름
void name_p(i16 x, i16 y) {
    for (int i = 0; i <= v::mes; i++) {
        const int who = v::tsf[i8(i)];
        if (v::sexs(who, 0).max) txtput(nameOf(who), x, y, 5, 1), y += 20;
    }
}

// 일행 한 명을 고른다. 1부터, 취소는 0
i16 namewins(i16 x, i16 y, i16 title) {
    speak_w(x, y - 50, 0, 0, title, 12, 2);
    window_p(x - 8, y - 5, x + 88, v::mes * 20 + y + 20);
    name_p(x, y);
    return yasno(x, y, v::mes + 1, 80, 0, 0, 0, 0, 0, 0);
}

void HPMP1(i16 x, i16 y, i8 who, i8 mode) {
    const u8* op = v::OP(who);
    if (mode == 0) {
        for (int i = 0; i < 5; i++) {
            if (!v::sexs(i, 0).max) continue;
            txtput(titleOf(i), x, y - 20, 5, 1);
            txtput(nameOf(i), x + 32, y + 40, 9, 0);
            txtput(13, x, y, 9, 0), txtput(14, x, y + 20, 9, 0);
            status(x + 64, y + 20, who, 0, 3), status(x + 64, y + 40, who, 1, 3);  // 원본은 i 대신 who를 쓴다
            ss123(x + 80, y - 20, op[4] + 1, 1, 3, 2, 1);
            x += 120;
        }
    } else if (mode == 1) {
        window_p(x - 16, y - 10, x + 128, y + 60);
        txtput(titleOf(who), x, y, 11, 1);
        for (i16 i = 0; i < 2; i++) txtput(i + 15, x, i * 20 + y + 20, 11, 1), status(x + 64, i * 20 + y + 20, who, i + 2, 3);
    } else if (mode == 2) {
        window_p(x - 16, y - 10, x + 128, y + 20);
        txtput(30, x, y, 11, 1);
    } else if (mode == 3) {
        setfillstyle(1, 0);
        bar(x + 64, y + 20, x + 128, y + 60);
        for (i16 i = 0; i < 2; i++) status(x + 64, i * 20 + y + 20, who, i + 2, 3);
    } else if (mode == 4) {
        window_p(x - 128, y - 10, x - 48, y + 55);
        lanput(x - 128, y - 10, op[7]);
        window_p(x - 16, y - 10, x + 220, y + 60);
        txtput(nameOf(who), x, y, 3, 1);
        txtput(13, x, y + 20, 13, 1), txtput(14, x, y + 40, 13, 1);
        for (i16 i = 0; i < 2; i++) if (op[13 + i] == 1) txtput(i + 23, x + 68, y, 12, 1);
        for (i16 i = 0; i < 2; i++) if (op[16 + i] == 1) txtput(i + 25, x + 68, y, 12, 1);
        if (op[19] == 1) txtput(27, x + 68, y, 12, 1);
        for (i16 i = 0; i < 2; i++) ss123(x + 64, y + 20 + i * 20, u16(v::sexs(who, i).max), 1, 4, 3, 1);
        for (i16 i = 0; i < 2; i++) status(x + 144, y + 20 + i * 20, who, i, 3);
        ss123(x + 80, y, op[4] + 1, 1, 3, 2, 1);
    } else if (mode == 5) {
        window_p(x - 16, y - 10, x + 80, y + 60);
        for (i16 i = 0; i < 3; i++) txtput(i + 0x1CB, x, i * 20 + y, 4, 1);
        v::x = x + 5, v::y = y + 3;
        v::mok = 0, v::key = 0;
        const i16 r = i8(yasno(x, y, 3, 80, 0, 0, 0, 0, 0, 0) - 1);
        if (r < 0) v::gcho = 2, txtput(0x1CD, x, y + 40, 3, 1);
        else v::gcho = r, txtput(r + 0x1CB, x, r * 20 + y, 4, 1);
    }
}

void printsex(i16 x, i16 y, i16 who) {
    const i8 digits = who > 4 ? 4 : 3;
    setcolor(4);
    for (i16 i = 0; i < 8; i++) {
        const i16 top = i * 20 + y + 80;
        txtput(i + 13, x, top, 14, 0);
        ss123(x + 80, top, u16(v::sexs(who, i).max), 1, 4, digits, 1);
        ss123(x + 160, top, u16(v::sexs(who, i).cur), 1, 3, digits, 1);
    }
    txtput(v::OP(who)[5] + 0x38, x + 128, y + 240, 12, 0);
}

// 메뉴 "인물": 앞장설 인물을 바꾸거나 능력치를 본다
void tushs() {
    v::mok = 6, v::key = 0;
    sexwintxt(48, 300, 0x1A7, v::moneys, 0, 0, 0, 1);
    speak_w(48, 30, 0, 0, 10, 14, 2);
    const i16 what = i8(yasno(48, 30, 2, 32, 0, 0, 0, 0, 0, 0));
    if (what == 1) {
        const i16 r = i8(namewins(112, 100, 11));
        if (r > 0) (v::opwt == 1 && v::noFront == 2 ? v::daitaybk : v::daitay) = v::OP(v::tsf[r - 1])[7];
    } else if (what == 2) {
        while (const i16 r = i8(namewins(112, 100, 12))) {
            const int who = v::tsf[r - 1];
            window_p(312, 25, 576, 310);
            txtput(titleOf(who), 328, 90, 3, 1);
            lanput(392, 30, v::OP(who)[7]);
            printsex(328, 30, i16(who));
            txtput(21, 328, 270, 14, 0);
            txtput(nameOf(who), 392, 270, 3, 1);
            ss123(320, 50, v::OP(who)[4] + 1, 1, 1, 2, 1);
            if (v::OP(who)[13] == 1) txtput(23, 328, 70, 12, 1);
        }
    }
}

// ── 소지품과 장비 ──
static void count(i16 x, i16 y, u8 n) {
    char s[4];
    snprintf(s, sizeof s, "%d", n);
    setcolor(3);
    outtextxy(x, y + 5, s);
}
static i16 bagX(int i) { return i16(i / 15 * 120 + v::big_wx); }
static i16 bagY(int i) { return i16(i % 15 * 20 + v::big_wy); }

void big_win(i16 x, i16 y) {
    window_p(x - 16, y - 10, x + 400, y + 300);
    for (int i = 0; i < 45; i++) {
        if (!v::BAG[i * 2 + 1]) continue;
        const i16 px = i16(i / 15 * 120 + x), py = i16(i % 15 * 20 + y);
        bigss(v::BAG[i * 2], 0, 0, 0, -1);
        txtput(v::dtxt, px, py, 11, 0);
        count(px + 80, py, v::BAG[i * 2 + 1]);
    }
}

void sbwins(i16 who) {
    HPMP1(v::soby_px, v::soby_py, i8(who), 1);
    window_p(v::soby_x - 16, v::soby_y - 10, v::soby_x + 128, v::soby_y + 160);
    for (i16 i = 0; i < 8; i++) {
        if (i < 4) txtput(i + 0x1B8, v::soby_x, i * 20 + v::soby_y, 3, 1);
        if (v::SB(who)[i]) bigss(v::SB(who)[i], 0, 0, 0, -1), txtput(v::dtxt, v::soby_x + 48, i * 20 + v::soby_y, 11, 0);
    }
    HPMP1(v::soby_x, v::soby_y + 190, i8(who), 2);
    big_win(v::big_wx, v::big_wy);
}

void sobywin() {
    i16 r = i8(namewins(40, 100, 29));
    if (r <= 0) return;
    sbwins(v::tsf[--r]);
    bigwin_1(2, r);  // 원본은 인물 번호 대신 메뉴의 줄 번호를 넘긴다
}

// 소지품(0~44)이나 장비(50~57)를 고른다. 취소는 -1, kind가 2면 취소할 수 없다
i16 sobyret(u16 x, i16 y, i16 kind, u16 gearX, i16 gearY, i16 who) {
    const WaitFor waiting({Waiting::Bag, i16(x), y, 15, 80, i16(gearX), gearY, 8, 80});
    i16 r = -1;
    v::x = x, v::y = y - 10;
    v::key = 0, v::mok = 0;
    moput_1();
    auto hit = [](u16 left, u16 top) {
        return left <= v::x && v::x < u16(left + 80) && top <= v::y && v::y < u16(top + 20) && (v::mok == 1 || v::key == v::keyss);
    };
    while (r < 0) {
        moput();
        if ((v::mok == 2 || v::key == v::nokey) && kind != 2) break;
        for (int i = 0; i < 45; i++) {
            const u16 left = u16(i / 15 * 120 + x), top = u16(i % 15 * 20 + y);
            if (hit(left, top) && v::BAG[i * 2]) r = i16(i), txtput(v::BAG[i * 2] + 99, left, top, 11, 0);
        }
        if (i16(gearX) > 0)
            for (int i = 0; i < 8; i++)
                if (hit(gearX, u16(i * 20 + gearY)) && v::SB(who)[i]) {
                    r = i16(i + 50);
                    break;
                }
    }
    putimage(v::x, v::y, v::bak[1], COPY_PUT);
    if (kind > 0) pagecopy(0, 0, 0, 1);
    v::x = 320, v::y = 180;
    v::mok = 0, v::key = 0;
    return r;
}

// what 1 소지품 하나(번호를 돌려주고 칸은 gcho에), 2 장비 바꾸기, 3 마법 하나(칸을 돌려준다). 취소는 -1
i16 bigwin_1(i16 what, i16 arg) {
    if (what == 1) {
        big_win(v::big_wx, v::big_wy);
        const i16 slot = sobyret(v::big_wx, v::big_wy, arg, 0, 0, 0);
        if (slot < 0) return -1;
        v::gcho = slot;
        return v::BAG[slot * 2];
    }
    if (what == 2) {
        i16 r;
        while ((r = sobyret(v::big_wx, v::big_wy, 0, v::soby_x + 32, v::soby_y, arg)) >= 0) {
            if (r >= 50) {
                soby(i8(arg), i8(r - 50), 0, 0);
                continue;
            }
            bigss(v::BAG[r * 2], arg, 0, 0, 0);
            const bool fits = i8(v::sobys) != -1;
            if (fits) soby(i8(arg), i8(v::sobys), r, 1);
            bar(30, 310, 160, 330);
            txtput(fits ? v::notice : i16(0x1C4), 30, 310, 3, 1);
            opsd(fits ? 800 : 100);
        }
        return r;
    }
    if (what != 3) return what;
    const WaitFor waiting({Waiting::Spells, v::moho_x, v::moho_y, 10, 96});
    v::mok = 0, v::key = 0;
    v::x = v::moho_x, v::y = v::moho_y;
    window_p(v::moho_x - 16, v::moho_y - 30, v::moho_x + 192, v::moho_y + 200);
    txtput(0x1BD, v::moho_x + 64, v::moho_y - 20, 2, 1);
    const u8* spells = v::GP(arg);
    for (int i = 0; i < 20; i++) {
        if (!spells[i]) continue;
        i16 kind = i16(moho_p(spells[i], arg, 1));
        if (kind == 2) kind = 3;
        txtput(v::dtxt, i / 10 * 96 + v::moho_x, i % 10 * 20 + v::moho_y, i8(kind + 11), 0);
    }
    moput_1();
    while (v::key != v::nokey) {
        moput();
        if (v::mok == 2 || v::key == v::nokey) return -1;
        for (int i = 0; i < 20; i++) {
            const u16 left = u16(i / 10 * 96 + v::moho_x), top = u16(i % 10 * 20 + v::moho_y);
            if (left > v::x || top > v::y || u16(left + 96) <= v::x || u16(top + 20) <= v::y) continue;
            if ((v::mok != 1 && v::key != v::keyss) || !spells[i]) continue;
            if (v::ftcheck) return i16(i);
            const u16 kind = moho_p(spells[i], arg, 1);
            if (kind < 2) return putimage(v::x, v::y, v::bak[1], COPY_PUT), i16(i);
            v::mok = 0, v::key = 0;
        }
    }
    return i16(v::key);
}

// 장비를 바꾸거나(on 1, bag 칸의 물건) 벗는다(on 0). 벗은 것은 소지품으로 돌아간다
void soby(i8 who, i8 part, u16 bag, i8 on) {
    u8* gear = v::SB(who);
    if (on == 1 && v::sobys == 3)  // 장신구는 빈자리에
        for (int i = 3; i < 8; i++)
            if (!gear[i]) {
                part = i8(i);
                break;
            }
    setfillstyle(v::cr0, v::cr1);
    const u8 old = gear[part];
    if (old) {
        u16 i = 0;
        while (i < 46 && (v::BAG[i * 2] != old || v::BAG[i * 2 + 1] > 98)) i++;
        if (i < 45) {
            bar(bagX(i) + 80, bagY(i), bagX(i) + 120, bagY(i) + 20);
            count(bagX(i) + 80, bagY(i), ++v::BAG[i * 2 + 1]);
        } else {
            i = 0;
            while (i < 61 && v::BAG[i * 2 + 1]) i++;
            if (i > 44) return void(v::notice = 0x1C5);
            v::BAG[i * 2 + 1] = 1, v::BAG[i * 2] = old;
            bar(bagX(i), bagY(i), bagX(i) + 120, bagY(i) + 20);
            bigss(old, 0, 0, 0, -1);
            txtput(v::dtxt, bagX(i), bagY(i), 11, 0);
            count(bagX(i) + 80, bagY(i), 1);
        }
    }
    const i16 top = part * 20 + v::soby_y;
    if (on == 1) {
        u8* item = v::BAG + bag * 2;
        setfillstyle(v::cr0, v::cr1);
        bar(v::soby_x + 32, top, v::soby_x + 120, top + 19);
        bigss(item[0], 0, 0, 0, -1);
        txtput(v::dtxt, v::soby_x + 48, top, 11, 0);
        gear[part] = item[0];
        if (old) bigss(old, who, 0, 2, 0);
        bigss(item[0], who, 0, 1, 0);
        const i16 x = bagX(bag), y = bagY(bag);
        if (--item[1] == 0) {
            item[0] = 0;
            setfillstyle(v::cr0, v::cr1);
            bar(x - 1, y, x + 119, y + 19);
        } else bar(x + 80, y, x + 119, y + 19), count(x + 80, y, item[1]);
        v::notice = 0x1C6;
    } else if (on == 0) {
        bar(v::soby_x + 32, top, v::soby_x + 120, top + 19);
        bigss(old, who, 0, 2, 0);
        gear[part] = 0;
    }
    HPMP1(v::soby_px, v::soby_py, who, 3);
    v::notice = 0x1C6;
}

// 물건 정보(LBR5, 28바이트). mode 0은 who가 쓸 수 있는지(쓸 수 있으면 1, 자리는 sobys)와 op 1 더하기, 2 빼기.
// 1·3은 사는 값, 2는 파는 값, 4는 쓰면 없어지는지, 5는 버릴 수 없는지
i16 bigss(i16 item, i16 who, i16, i16 op, i16 mode) {
    i16 r = 0;
    v::sobys = 0xFF;
    v::dtxt = item + 99;
    FP f = v::fgl = tcFopen("lbr5", "rb");
    if (mode == 0) {
        tcFseek(f, i16(item * 28), 0);
        const i16 forWho = tcGetw(f);
        if (forWho == -1) return tcFclose(f), i16(0);  // 원본은 파일을 닫지 않는다
        u8* o = v::OP(who);
        const u8 job = o[7];
        r = forWho == 0 || (forWho > 0 && forWho < 9 && job + 1 == forWho) || (forWho == 9 && job < 3) || (forWho == 10 && (job < 3 || job == 5)) ||
            (forWho == 11 && job > 4) || (forWho == 12 && job < 2) || (forWho == 13 && job > 5);
        if (r == 1) {
            v::sobys = u8(tcGetw(f));
            if (op == 1 || op == 2) {
                for (int k = 1; k < 8; k++) {
                    const i16 d = i16(tcGetw(f) * (op == 1 ? 1 : -1));
                    v::sexs(who, k).max += d, v::sexs(who, k).cur += d;
                }
                const i16 speed = tcGetw(f), weapon = tcGetw(f), nature = tcGetw(f);
                o[2] = u8(op == 1 ? speed : -speed);
                if (weapon > 0) o[10] = op == 1 ? u8(weapon) : 0;
                if (nature > 0) o[5] = op == 1 ? u8(nature) : o[1];
            }
        }
    } else if (mode >= 1 && mode <= 3) {
        tcFseek(f, i16(item * 28 + (mode == 2 ? 24 : 26)), 0);
        r = v::gcho = tcGetw(f);
    } else if (mode == 4 || mode == 5) r = i8(ds<u8>(u16(0xFD4 + (item - 1) * 2 + mode - 4)));
    tcFclose(f);
    return r;
}

i16 sbcheck(i16 who, u16 item) {
    for (int i = 0; i < 8; i++)
        if (v::SB(who)[i] == item) return 0;
    return -1;
}

// ── 메뉴 ──
// 마법을 고른다. 칸을 돌려주고 인물은 gcho에. 취소는 -1
i16 gilnswin() {
    i16 r = i8(namewins(40, 100, 0x25));
    if (r < 1) return -1;
    const i16 who = v::tsf[r - 1];
    if (v::sexs(who, 0).cur < 1) return sexwintxt(40, 220, titleOf(who), 0, 800, 0, 0x35, 0), i16(-1);
    putimage(v::x, v::y, v::bak[1], COPY_PUT);
    r = i8(bigwin_1(3, who));
    v::gcho = who;
    return r;
}

// 소지품을 고른다. 쓸 물건의 번호나 -1
i16 dogmomo() {
    const i16 item = bigwin_1(1, 1), slot = v::gcho;
    if (item < 0) return item;
    speak_w(320, 100, 0, 0, 31, 11, 2);
    const i16 r = yasno(320, 100, 3, 32, 0, 0, 0, 0, 0, 0);
    if (r == 2) {  // 버리기. 원본은 확인의 답을 보지 않는다
        sexwintxt(320, 50, 0x1D3, 0, 0, 0, item + 99, 1);
        checkyasno(320, 100);
        if (bigss(item, 0, 0, 0, 5) == 0) v::BAG[slot * 2] = 0, v::BAG[slot * 2 + 1] = 0;
    } else if (r != 0) return item;
    return -1;
}

// 필드에서 마법(who의 n)이나 물건(who -1, n은 번호 + 128)을 쓴다. 1이면 맵을 떠난다
i16 gilnswinpop(i16 who, i16 n) {
    i16 picked = 1, away = 0;
    const i16* info = v::sexs_p;  // [1] 마력, [2] 종류, [3] 메시지나 기능, [4]와 [5] 효과
    if (i16(moho_p(n, who, 2)) < 1) pagecopy(0, 0, 0, 1);
    else {
        if (info[2] == 0) {
            const i16 r = namewins(40, 100, 32);
            picked = r - 1;
            if (who < 0) who = 0;
            if (picked >= 0) {
                const i8* head = v::rc + 16;
                const bool all = head[7] == 1;
                const i16 first = all ? 0 : v::tsf[r - 1], last = all ? 4 : v::tsf[r - 1];
                for (i16 i = first; i <= last; i++)
                    if (v::sexs(i, 0).max) killai(who, i, info[4], info[5], head[2], head[4], head[5]);
                colors_s(4);
                delay(1200);
                colorp(16, 100, 0, 0);
                speak_w(40, 280, 0, 0, info[3], 11, 1);
            }
        } else if (info[2] == 1) speak_w(40, 100, 0, 0, info[3], 11, 1);
        else if (info[2] == 2) switch (info[3]) {
            case 0: mapop(80, 30); break;
            case 1: away = superjump(); break;
            case 2: ftanin(); break;
            case 3: mosoitem(); break;
            case 4: bkjump(); break;
            case 5: sleeplifeup(1); break;
        }
        if (away == 1) sexscc(who, 1, info[1]);
        else if (n > 128 && bigss(n - 128, 0, 0, 0, 4) == 1) bagload(n - 128, -1);
    }
    if (picked == -1) pagecopy(0, 0, 0, 1);
    return away;
}

// 필드 메뉴. 맵을 떠나야 하면 음수를 돌려주고, 할 일은 mok로 알린다
i16 win_s(i16 x, i16 y) {
    i16 r = 0, slot = 0;
    v::toxs = 0, v::toys = 0, v::toxz = 639, v::toyz = 349;
    v::key = 0, v::mok = 0;
    int n = 0;
    for (int i = 0; i < 5; i++)
        if (v::sexs(i, 0).max) v::tsf[n++] = i8(i);
    v::mes = u8(n - 1);
    v::x = x, v::y = y;
    msetactivepage(1 - v::page);
    pagecopy(0, 0, 0, 1 - v::page);
    speak_w(x, y, 0, 0, 8, 14, 2);
    const i16 pick = i8(yasno(x, y, 8, 64, 0, 0, 0, 0, 0, 0));
    switch (pick) {
        case 1: v::mok = 4; break;
        case 2: tushs(); break;
        case 3: sobywin(); break;
        case 4: slot = gilnswin(); break;
        case 5: slot = dogmomo(); break;
        case 6: v::key = 0, v::mok = 5; break;
        case 7: r = dosreset(x + 100, y + 80); break;
    }
    if (pick < 6 || pick == 8) pagecopy(0, 0, 0, v::page);
    if (pick == 4 && slot >= 0) r = gilnswinpop(v::gcho, v::GP(v::gcho)[slot]);
    else if (pick == 5 && slot >= 0) r = gilnswinpop(-1, slot + 128);
    else if (pick == 8) saveload(v::progress, 3);
    v::x = 320, v::y = 180;
    v::px = 320, v::py = 180;
    v::key = 0;
    if (v::mok < 3) v::mok = 0;
    opsd(800);
    if (v::mouins) samuxy(v::x, v::y);
    return r;
}

// 저장, 불러오기, 음악, 효과음, 끝내기, 속도
i16 dosreset(i16 x, i16 y) {
    speak_w(x, y, 0, 0, 0x1AE, 12, 2);
    const i16 what = yasno(x, y, 6, 64, 0, 0, 0, 0, 0, 0);
    if (what < 3 || what == 5) pagecopy(0, 0, 0, 1);
    if (what == 1) return saveloadwin(0, 40, 50, 0), i16(0);
    if (what == 2) return saveloadwin(1, 40, 50, 0);
    if (what == 5) return v::mok = 7, i16(-1);
    if (what == 3 || what == 4) {
        speak_w(x + 60, y, 0, 0, 0x1AF, 11, 2);
        const i16 on = yasno(x + 60, y, 2, 32, 0, 0, 0, 0, 0, 0);
        if (on == 1 || on == 2) {
            (what == 3 ? v::mucop : v::vocop) = on == 1;
            if (what == 3) v::mok = on == 1 ? 9 : 8;
        }
    } else if (what == 6) {
        static const i16 speed[4][2] = {{1, 2}, {1, 1}, {2, 1}, {3, 1}};
        speak_w(x + 60, y, 0, 0, 0x36, 11, 2);
        const i16 k = yasno(x + 60, y, 4, 32, 0, 0, 0, 0, 0, 0);
        if (k >= 1 && k <= 4) v::mdaly = speed[k - 1][0], v::sdaly = speed[k - 1][1];
    } else return 0;
    pagecopy(0, 0, 0, 1);
    return 0;
}
