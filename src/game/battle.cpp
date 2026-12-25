// 전투의 진행: 차례 정하기, 명령 고르기, 끝맺음 (MFKFT)
#include <cstdlib>

#include "game.h"

static const u8& boss = ds<u8>(0x41E);  // 달아날 수 없는 전투
static u16 cur(int who, int k) { return u16(v::sexs(who, k).cur); }
static bool alive(int who) { return v::sexs(who, 0).cur > 0; }

// 배경부터 다시 그린다. 원본은 적(동료의 38번 기술을 적에게 쓸 때)이어도 아군의 배경 저장 칸을 넘어가 엉뚱한
// 메모리를 그린다. 여기서는 적의 배경을 쓴다
void fp_fimg(i16 who, i8 pose, i16 flip) {
    if (who > 4) putimage(v::fitxy[who].x, v::fitxy[who].y, v::bigptr4 + v::motsize[who - 5], COPY_PUT);
    else putimage(v::fitxy[who].x, v::fitxy[who].y - 7, v::bak[0] + who * 0x66E, COPY_PUT);
    fimg_1(v::fitxy[who].x, v::fitxy[who].y, pose, pose, i8(who), i8(flip));
}

// 숨은 면을 보여 준 채 창을 지운다
static void clearWindows() {
    setvisualpage(v::page);
    pagecopy(0, 0, 0, v::page);
    setvisualpage(1 - v::page);
}

void mok2(i16 x, i16 y, i16 who) {
    clearWindows();
    v::mok = 0, v::key = 0;
    v::x = 0xC7, v::y = 0x11D;
    HPMP1(x, y, i8(who), 4);
    moput_1();
}

// 전투가 끝난 인물의 상태를 되돌린다. 독(13)은 남는다
void opsup_s(i16 who) {
    u8* o = v::OP(who);
    for (int i = 12; i < 20; i++)
        if (i != 13) o[i] = 0;
    for (int k = 2; k < 8; k++) v::sexs(who, k).cur = v::sexs(who, k).max;
    o[3] = 0, o[6] = 0, o[2] = 50;
}

void opsup() {
    for (i16 i = 0; i < 5; i++) opsup_s(i);
}

// 달아나기. 0~4면 아군 모두가 물러나고, 적이면 그 적만 사라진다
void overrun(i16 who) {
    if (who >= 5) {
        v::xyluni[0] += u16(v::sexs(who, 8).max);  // 원본대로 달아난 적의 돈도 얻는다
        v::sexs(who, 0) = {0, 0};
        msetactivepage(1 - v::page);
        putimage(v::fitxy[who].x, v::fitxy[who].y, v::bigptr4 + v::motsize[who - 5], COPY_PUT);
        setvisualpage(1 - v::page);
        pagecopy(0, 0, 0, 0);
        return;
    }
    for (int i = 0; i < 5; i++)
        if (alive(i)) imag_b(0, 0, v::ftr[i] + 0x524, v::mkfr[i] + 0x14A, 0, 1);
    for (int step = 0; step < 4; step++) {
        const i8 page = i8(1 - step % 2);
        msetactivepage(page);
        for (int i = 0; i < 5; i++) {
            if (!alive(i)) continue;
            Point& p = v::fitxy[i];
            u8* save = v::bak[0] + i * 0x66E;
            putimage(step ? p.x - 10 : p.x, p.y - 7, save, COPY_PUT);
            getimage(p.x, p.y - 7, p.x + rd16(v::ftr[i]), p.y + rd16(v::ftr[i] + 2) + 3, save);
            p.x += 10;
            fimg_1(p.x, p.y, 1, 1, i8(i), 0);
        }
        setvisualpage(page);
    }
}

// 걸려 있는 상태를 머리 위에 띄운다. wait가 1이면 잠깐 보이고 지운다
void ophaha(i16 who, i16 wait) {
    if (!alive(who)) return;
    const u8* o = v::OP(who);
    const i16 x = v::fitxy[who].x, y = v::fitxy[who].y < 31 ? i16(0) : i16(v::fitxy[who].y - 30);
    bool any = false;
    auto show = [&](bool on, int dx, int dy, i16 mark) {
        if (on) talkpop(i16(x + dx), i16(y + dy), mark, 0, v::bigptr0), any = true;
    };
    show(o[13] == 1 || o[14] == 1 || o[18] == 1 || o[19] == 1, 0, 0, 7);
    show(o[12] == 1, 0, 15, 0);
    show(o[15] == 1, 20, 15, 5);
    show(o[16] == 1, 20, 0, 6);
    show(o[17] == 1, 40, 0, 11);
    if (any && wait == 1) delay(800), pagecopy(0, 0, 0, 1);
}

// 상태가 이상한 인물을 다시 그린다. 잠은 열에 셋꼴로 깬다
void opspimg() {
    i16 color = 4;
    setvisualpage(1);
    for (i16 i = 0; i < 11; i++) {
        u8* o = v::OP(i);
        bool ill = false;
        for (int k = 12; k < 20; k++) ill |= o[k] == 1;
        if (!alive(i) || !ill) continue;
        i8 pose = 6;
        if (o[12] == 1) {
            pose = 8;
            if (tcRand() % 10 < 3) o[12] = 0, pose = 0, color = 0;
        }
        if (i > 4) putmark(v::fitxy[i].x, v::fitxy[i].y, v::mkfr[i], color), putimage(v::fitxy[i].x, v::fitxy[i].y, v::ftr[i], OR_PUT);
        else fp_fimg(i, pose, 0);
    }
    setvisualpage(0);
    pagecopy(0, 0, 0, 0);
}

// 한 바퀴가 끝날 때 독과 출혈로 깎이고 저절로 회복한다
void sexsdelete(i16 who) {
    const u8* o = v::OP(who);
    i16 change = 0;
    i8 color = 3;
    if (o[13] == 1) change = -5, sexscc(who, 0, -5), sexscc(who, 4, -5);
    if (o[19] == 1) {
        change = i16(-(u16(v::sexs(who, 0).max) / 10));
        sexscc(who, 0, change);
        sexscc(who, 1, i16(u16(-v::sexs(who, 1).max) / 10));  // 원본은 음수를 부호 없이 나눠, 마력이 오히려 찬다
    }
    if (o[19] == 2) change = i16(u16(v::sexs(who, 0).max) >> 3), sexscc(who, 0, change), color = 14;
    if (change) ss123(v::fitxy[who].x, v::fitxy[who].y + 20, u16(abs(change)), 1, color, 4, 2);
}

// 2 전멸, 3 승리, 그 밖에는 계속
i16 sexsop() {
    u8 marked[12] = {};
    int left = 0;
    bool fell = false;
    for (i16 i = 0; i < 5; i++) {
        if (!v::sexs(i, 0).cur) continue;
        marked[i] = 1;
        sexsdelete(i);
        if (v::sexs(i, 0).cur) left++;
        else fell = true;
    }
    if (fell) endnopops(1, marked);  // 원본은 아군인데도 적의 자리를 지운다
    if (!left) return 2;
    left = 0, fell = false;
    for (i16 i = 5; i < 11; i++) {
        if (!alive(i)) continue;
        marked[i] = 1;
        sexsdelete(i);
        if (alive(i)) left++;
        else fell = true;
    }
    dlkey(10);
    pagecopy(0, 0, 0, 1);
    if (fell) endnopops(1, marked + 5);
    return left ? 0 : 3;
}

// 이겼다. 경험치와 돈, 물건을 얻고 레벨을 올린다
void endknchi() {
    u16 exp = 0, drops[6], n = 0;
    soundput(13, 1, 100);
    for (int i = 5; i < 11; i++) {
        if (v::sexs(i, 0).max <= 0) continue;
        v::xyluni[0] += u16(v::sexs(i, 8).max);
        exp += cur(i, 8);
        drops[n++] = v::SB(i)[0];
    }
    if (!n) return delay(500);
    const u16 item = drops[tcRand() % n];
    u16 count = 0;
    msetactivepage(v::page);
    for (i16 i = 0; i < 5; i++)
        if (alive(i)) count++, fp_fimg(i, 7, 0);
    msetactivepage(1 - v::page);
    for (i16 i = 1; i < 5; i++) setvisualpage(i), delay(400);  // 만세
    exp = u16(exp / count + 1);
    if (gCheat.exp10) exp = u16(std::min<int>(exp * 10, 0xFFFF));
    if (gCheat.gold10) v::xyluni[0] = u16(std::min<int>(v::xyluni[0] * 10, 0xFFFF));
    sexwintxt(320, 30, 0x195, exp, 800, 0x1A3, 0, 0);
    sexwintxt(320, 30, 0x196, v::xyluni[0], 800, 0x1A2, 0, 0);
    if (gCheat.gold10) v::moneys = i16(std::min<int>(u16(v::moneys) + v::xyluni[0], 0xFFFF));
    else moneysup(i16(v::xyluni[0]));
    if (item && (tcRand() % 100 < 15 || boss == 1)) sexwintxt(320, 30, 0x29, 0, 800, 0, i16(item + 99), 0), bagload(item, 1);
    for (i16 i = 0; i < 5; i++) {
        if (!alive(i)) continue;
        Stat& level = v::sexs(i, 10);  // max는 다음 레벨까지, cur는 모은 경험치
        if (gCheat.exp10) level.cur = i16(std::min<int>(u16(level.cur) + exp, 0xFFFF));
        else level.cur += i16(exp);
        while (u16(level.cur) >= u16(level.max) && v::OP(i)[4] != 98) playsong(1, v::bigptr3), knkngi(i);
    }
}

// 레벨이 오른다. 상승치는 LBR0(인물 × 100레벨 × 21바이트)
void knkngi(i16 who) {
    u8* o = v::OP(who);
    fp_fimg(who, 7, 0);
    sexwintxt(320, 30, v::sexs(who, 9).cur, 0, 800, 0, 0x197, 0);
    v::sexs(who, 10).cur -= v::sexs(who, 10).max;
    FP f = tcFopen("lbr0", "rb");
    tcFseek(f, i16(o[7] * 0x834 + o[4] * 21), 0);
    i16 gain = 0;
    for (i16 k = 0; k < 9; k++) {
        gain = tcGetw(f);
        Stat& s = v::sexs(who, k);
        s.max += gain;
        if (k > 1) s.cur = i16(s.max + gain);
        fp_fimg(who, i8((k & 1) * 7), 0);
        if (k < 8) sexwintxt(320, 30, i16(k + 0x198), u16(gain), 800, 0x1A3, 0, 0);
    }
    v::sexs(who, 10).max = tcGetw(f);
    const u16 learned = u16(tcFgetc(f));
    if (learned) {
        fp_fimg(who, 7, 0);
        sexwintxt(320, 30, 0x1A1, u16(gain), 800, 0, i16(learned + 255), 0);
        gpin(who, u8(learned));
    }
    o[4]++;
    tcFclose(f);
}

// 전투 한 판의 상태. 명령을 고르는 함수들이 함께 쓴다
namespace {
constexpr i16 WX = 0x118, WY = 0xAA;  // 인물 창
struct Battle {
    struct { i16 skill; u16 target; } act[11] = {};
    u16 orderBuf[12] = {};
    u16* const order = orderBuf + 1;  // 순서를 바꾸면 원본은 order[-1]을 읽는다. 그 값은 늘 0이다
    u16 used[12] = {};                // 이번 바퀴에 순서를 바꾼 인물
    i8 picks[7] = {};                 // picks[0]은 원본이 넘어 읽는 자리(0)
    int done = 0;                     // 1이면 명령을 정했다

    void sortBySpeed();
    void command(int& turn);
    bool swapTurn(int& turn, i16 who);
    void useItem(i16 who);
};

// 민첩이 높은 순서. 독이나 저주에 걸리면 맨 뒤로
void Battle::sortBySpeed() {
    u16 rank[11];
    for (int i = 0; i < 11; i++) {
        rank[i] = 11;
        for (int k = 0; k < 11; k++) rank[i] -= cur(k, 4) <= cur(i, 4);
    }
    for (int i = 1; i < 11; i++)
        for (int k = 0; k < i; k++)
            if (rank[i] == rank[k]) rank[i]++;
    for (int i = 0; i < 11; i++) {
        if (v::OP(i)[13] != 1 && v::OP(i)[14] != 1) continue;
        for (int k = 0; k < 11; k++) rank[k] -= rank[k] > rank[i];
        rank[i] = 10;
    }
    for (int r = 0; r < 11; r++)
        for (int i = 0; i < 11; i++)
            if (rank[i] == r) {
                order[r] = u16(i);
                break;
            }
}

// 도구를 골라 쓸 상대를 정한다
void Battle::useItem(i16 who) {
    for (;;) {
        sbwins(who);
        const i16 slot = sobyret(u16(v::big_wx), v::big_wy, 0, u16(v::soby_x + 32), v::soby_y, who);
        if (slot < 0) return mok2(WX, WY, who);
        act[who].target = u16(v::gcho);
        const i16 item = slot < 50 ? v::BAG[slot * 2] : v::SB(who)[slot - 50];
        act[who].skill = bigss(item, 0, 0, 0, 1);
        done = who_p(v::big_wx, v::big_wy, act[who].skill);
        if (done) {
            act[who].target = u16(v::gcho);
            return;
        }
    }
}

// 뒤에 움직일 동료와 차례를 바꾼다. 바꾸었으면 true
bool Battle::swapTurn(int& turn, i16 who) {
    const i16 X = 0x136, Y = 0xF0;
    window_p(X - 16, Y - 30, X + 80, Y + 80);
    txtput(0x1C8, X, Y - 20, 3, 1);
    if (used[who]) txtput(0x1CA, X, Y, 11, 0), dlkey(u16(battleNo));  // 원본은 시간을 빠뜨려 스택에 남은 전투 번호가 쓰인다
    else {
        int n = 0;
        for (int i = turn + 1; i < 11; i++)
            if (order[i] < 5 && !used[order[i]] && v::sexs(order[i], 0).cur) {
                txtput(v::sexs(order[i], 9).cur, X, i16(n * 20 + Y), 11, 0);
                picks[++n] = i8(i);
            }
        if (!n) {
            txtput(0x1C9, X, Y, 11, 0);
            dlkey(u16(battleNo));
            HPMP1(WX, WY, i8(who), 4);
            v::x = 0xC7, v::y = 0x11D;
            v::mok = 0, v::key = 0;
            moput_1();
        } else {
            v::x = X, v::y = Y;
            v::mok = 0, v::key = 0;
            moput_1();
            const WaitFor waiting({Waiting::Order, X, Y, i16(n), 80});
            while (v::mok < 2) {
                moput();
                if (v::mok == 2 || v::key == v::nokey) break;
                for (int k = 0; k < n; k++) {
                    const int top = k * 20 + Y;
                    if (v::x < X || v::x >= X + 80 || v::y < top || v::y >= top + 20 || (v::mok != 1 && v::key != v::keyss)) continue;
                    const int to = picks[k + 1];
                    for (int i = turn + 1; i <= to; i++) order[i - 1] = order[i];
                    order[to] = u16(who);
                    used[picks[k]] = 1, used[to] = 1;  // 원본대로 인물이 아니라 순서의 번호로 적는다
                    turn--;
                    v::key = 0, v::mok = 3;
                    done = 1;
                    return true;
                }
            }
            v::mok = 0, v::key = 0;
        }
    }
    v::mok = 0, v::key = 0;
    clearWindows();
    HPMP1(WX, WY, i8(who), 4);
    v::x = 0xCC, v::y = 0x122;
    moput_1();
    return false;
}

// 아군의 명령을 받는다: 공격, 기술, 순서, 도구, 달아나기. 취소는 방어
void Battle::command(int& turn) {
    const i16 who = i16(order[turn]);
    const WaitFor waiting({Waiting::Command, who});
    auto confirmed = [] { return v::mok == 1 || v::key == v::keyss; };
    done = 0;
    HPMP1(WX, WY, i8(who), 4);
    v::x = 0xCC, v::y = 0x122;
    v::mok = 0, v::key = 0;
    moput_1();
    while (done != 1) {
        moput();
        if (v::mok == 2 || v::key == v::nokey) break;
        for (int c = 0; c < 2; c++)
            for (int r = 0; r < 2; r++) {
                const int left = c * 0xB3 + 0xCC, top = r * 20 + 0x11F, what = c * 2 + r;
                if (v::mok == 2) done = 1;
                if (v::x < left || v::x >= c * 200 + 0x11C || v::y < top || v::y >= top + 20 || !confirmed()) continue;
                auto label = [&](i8 color) { txtput(i16(what + 0x1BC), i16(left), i16(top), color, 1); };
                putimage(v::x, v::y, v::bak[1], COPY_PUT);
                label(11);
                if (what == 0) {  // 공격
                    act[who].skill = i16(v::OP(who)[10] + 1);
                    v::mok = 0, v::key = 0;
                    v::gcho = 1;
                    done = who_p(0xCC, 0x122, act[who].skill);
                    if (done) act[who].target = u16(v::gcho);
                    else label(4), moput_1();
                } else if (what == 1) {  // 기술
                    v::sobys = u8(bigwin_1(3, who));
                    pagecopy(0, 0, 0, 1);
                    if (i8(v::sobys) < 0) {
                        mok2(WX, WY, who);
                        continue;
                    }
                    act[who].skill = v::GP(who)[v::sobys];
                    done = who_p(0xCC, 0x122, act[who].skill);
                    label(4);
                    if (done) act[who].target = u16(v::gcho);
                    else moput_1(), v::mok = 0, v::key = 0;
                } else if (what == 3) useItem(who);
                else if (swapTurn(turn, who)) break;
            }
        if (v::x >= 0x11C && v::x < 0x17B && v::y >= 0x129 && v::y < 0x13D && confirmed()) {  // 달아나기
            putimage(v::x, v::y, v::bak[1], COPY_PUT);
            txtput(0x1C0, 0x134, 0x129, 11, 1);
            act[order[turn]].skill = 0;
            v::sexs(order[turn], 12).max = 1;
            opsd(800);
            v::key = 0, v::mok = 0;
            break;
        }
    }
    const i16 now = i16(order[turn]);
    msetactivepage(v::page);
    fp_fimg(now, 2, 0);
    msetactivepage(1 - v::page);
    clearWindows();
    if (v::mok == 2 || v::key == v::nokey) act[now].skill = 0, v::sexs(now, 12).max = 2, v::mok = 0, v::key = 0;
}
}  // namespace

// 승부가 날 때까지. 1 달아남, 2 전멸, 3 승리
i16 fight_pop() {
    Battle b;
    auto& act = b.act;
    int result = 0, mode = 0;  // mode: 0 직접, 1 자동, 2 달아나기
    soundput(0, -1, 70);
    for (int round = 0; !result; round++) {
        if (round == 0) {
            HPMP1(WX, WY, 0, 5);
            mode = v::gcho;
            clearWindows();
            if (mode == 2) {
                if (succss_p(0) == 1 && !boss) {
                    result = 1;
                    break;
                }
                mode = 0;
                speak_w(160, 30, 0, 0, 0x34, 11, 1);
            }
        }
        b.sortBySpeed();
        for (int i = 0; i < 11; i++) b.used[i] = 0;
        for (int turn = 0; turn < 11; turn++) {  // 할 일을 정한다
            const int who = b.order[turn];
            const u8* o = v::OP(who);
            if (!alive(who) || o[18] == 1) continue;
            if (who >= 5 || mode == 1 || o[16] == 1 || o[17] == 1 || o[12] == 1) {
                v::sexs(who, 12).max = ft_ai(i8(who), i8(o[9]));
                act[who] = {v::gcho, u16(i8(v::sobys))};
            } else if (mode == 0) b.command(turn);
        }
        for (int turn = 0; turn < 11; turn++) {  // 차례대로 움직인다
            const i16 who = i16(b.order[turn]);
            const u8* o = v::OP(who);
            auto& a = act[who];
            ophaha(who, 1);
            // 대상이 쓰러졌으면 그쪽의 첫 사람으로 바꾼다. 아군끼리는 쓰러진 사람도 대상이 된다
            if (a.target >= 5) {
                if (v::sexs(a.target, 0).cur <= 0)
                    for (u16 i = 5; i < 11; i++)
                        if (alive(i)) { a.target = i; break; }
            } else if ((who > 4 && !alive(a.target)) || (v::sexs(a.target, 0).max <= 0 && who < 5)) {
                for (u16 i = 0; i < 5; i++)
                    if (alive(i)) { a.target = i; break; }
            }
            i16& stance = v::sexs(who, 12).max;  // 1 달아나기, 2 방어
            if (stance == 1) {
                stance = succss_p(who);
                if (stance == 1 && !boss) {
                    if (who < 5) {
                        result = 1;
                        break;
                    }
                    v::sexs(who, 0).cur = 0;
                    overrun(who);
                } else a.skill = 0;
            }
            const bool numb = o[14] == 1 && tcRand() % 100 > 20;
            if (v::sexs(who, 0).cur && a.skill && o[12] != 1 && o[18] != 1 && !numb) {
                tcSrand(u16(tcTime()));
                if (moho_pp(a.skill, who, i16(a.target)) == 1) {
                    hp_kill(who, i16(a.target), i8(v::lunisex), v::gcho, i8(v::sobys), i8(v::killed));
                    opspimg();
                }
            }
            int fallen = 0, foe = 5;
            for (int i = 0; i < 5; i++)
                if (!alive(i)) act[i].skill = 0, fallen++;
            if (fallen == 5) {
                result = 2;
                break;
            }
            while (foe < 11 && !alive(foe)) foe++;
            if (foe == 11) {
                result = 3;
                break;
            }
            if (mode == 1 && who < 5) {  // 아무 키나 누르면 자동을 멈춘다
                const WaitFor waiting({Waiting::Auto});
                v::key = 0, v::mok = 0;
                if (v::mouins) v::mok = mous();
                if (kbhit()) v::key = biosKey();
                if (v::mok > 0 || i16(v::key) > 0) mode = 0;
            }
        }
        for (int i = 0; i < 11; i++) v::sexs(i, 12).max = 0;
        for (int i = 1; i < 6; i++) b.picks[i] = 0;
        const i16 end = sexsop();
        if (end == 2 || end == 3) result = end;
    }
    if (result == 1) overrun(0);
    else if (result == 3) endknchi();
    v::key = 0;
    return i16(result);
}

// 전투 한 판. n은 편성 번호, mode가 1이면 져도 이야기가 이어진다. 1 달아남(이나 이어지는 패배), 2 패배, 3 승리
bool gSkipFight;  // 개발용: 싸우지 않고 이긴 것으로 한다 (--nofight)
i16 fight(i16 n, i16 mode) {
    u8& met = ds<u8>(0x8BF);  // 255번 편성을 이긴 적이 있다
    if (met && n == 255) n = 256;
    const u8 walker = v::daitaybk;
    v::ftcheck = 1;
    i16 r = 1;
    if (gSkipFight) v::ftcheck = 2;
    else {
        load_fight(n);
        v::xyluni[0] = 0;
        gCheat.scripted = mode == 1;
        r = fight_pop();
        gCheat.scripted = false;
        if (r == 3 && !met && n == 255) {
            sexwintxt(320, 30, 0x1A1, 0, 1000, 0, 0x14C, 0);
            gpin(2, 0x4D);
            met = 1;
        }
    }
    colorp(16, 0, 0, 2);
    msetactivepage(v::page);
    cleardevice();
    msetactivepage(1 - v::page);
    stopsong();
    if (!gSkipFight) opsup();
    v::ftcheck = 2;
    v::fttxt = 0;
    v::exitss = 0;
    openpt(0, 2, v::bigptr2);
    v::x = 320, v::y = 180;
    setvisualpage(1 - v::page);
    if (r == 2) {
        if (mode == 1) r = 1;
        else if (boss == 1) gameover(1);
    }
    v::daitaybk = walker;
    return r;
}
