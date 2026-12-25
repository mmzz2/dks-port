// 전투의 판정: 적과 자동 전투의 행동 고르기, 피해와 효과 (MFKAI)
#include <cstdlib>

#include "game.h"

// 행동 하나의 요약(LBR6에서 뽑아 EXE에 넣어 둔 표). 번호는 1부터
struct Spell { i8 kind, cures, hp, mp; };
static const Spell& spell(int n) { return ds<Spell>(u16(0x114C + n * 4)); }
// 공격 속성(행)이 상대의 체질(열)에 먹히는 정도(%)
static i16 affinity(i16 nature, int target) { return ds<i16>(u16(0x420 + nature * 0x16 + v::OP(target)[5] * 2)); }
static i16& rans = ds<i16>(0x32FC);  // 행동을 고를 때마다 바뀌는 난수
static const u8& boss = ds<u8>(0x41E);     // 달아날 수 없는 전투
static u16 cur(int who, int k) { return u16(v::sexs(who, k).cur); }

i16 succss_p(i16 who) { return tcRand() % 100 <= i16(cur(who, 4) / 20 + 100); }

i16 times() {
    u16 t = u16(biosTicks());
    if (t > 0x8000) t = u16(0xFFFF - t);
    return i16(t ? t : 1);
}

// first 이상 last 미만에서 살아 있는 하나. 원본의 목록은 여섯 칸이라, 혼란에 걸려 열한 명 가운데 고를 때
// 일곱 이상 살아 있으면 스택을 덮어써 게임이 죽는다. 여기서는 넉넉하게 잡는다
i16 sai(i16 first, i16 last, i16) {
    i16 alive[11] = {}, n = 0;
    for (; first < last; first++)
        if (v::sexs(first, 0).cur > 0) alive[n++] = first;
    return n ? alive[rans % n] : i16(0);  // 원본은 아무도 없으면 0으로 나누고 죽는다
}

// who가 익힌 것 가운데 종류가 kind(와 cures)인 하나의 칸. 없으면 -1
i16 gpai(i16 who, i16 kind, i16 cures) {
    i8 found[20];
    int n = 0;
    for (int i = 0; i < 20; i++) {
        const int id = v::GP(who)[i];
        if (id && spell(id - 1).kind == kind && (!cures || spell(id - 1).cures == cures)) found[n++] = i8(i);
    }
    return n < 1 ? i16(-1) : i16(found[tcRand() % rans % n]);
}

// 공격할 때 쓸 기술의 번호. 마땅한 것이 없으면 기본 공격
u16 fightai(i16 who) {
    const int first = who < 5 ? 5 : 0, last = who < 5 ? 11 : 5;
    int foes = 0;
    for (int i = first; i < last; i++) foes += v::sexs(i, 0).cur != 0;
    const int dice = tcRand() % (foes < 2 ? 10 : 6);
    // 원본은 번호에서 1을 빼지 않아 다음 기술의 비용을 본다
    auto afford = [&](int slot) {
        const Spell& s = spell(v::GP(who)[slot]);
        return (unhurt(who) || cur(who, 0) >= u16(s.hp)) && (freeMagic(who) || cur(who, 1) >= u16(s.mp));
    };
    int slot = dice < 4 ? gpai(who, 1, 0) : -1;
    if (slot >= 0 && afford(slot)) return v::GP(who)[slot];
    slot = gpai(who, 0, 0);
    if (slot > 0 && afford(slot)) return v::GP(who)[slot];
    return u16(v::OP(who)[10] + 1);
}

// 자동으로 움직이는 who의 행동. type은 성격(0~10). gcho에 기술, sobys에 대상을 남긴다. 1이면 달아난다.
// 원본에는 회복, 방해, 동료 돕기를 성격별 확률로 고르는 표가 있지만, 번호를 늘리는 것을 빠뜨려 늘 첫 칸(공격)이 나온다
i16 ft_ai(i8 who, i8 type) {
    static const i8 attack[11] = {100, 90, 80, 0, 20, 5, 20, 10, 20, 20, 10};
    const i16 r = tcRand();
    rans = i16(r % times() + rans);
    if (rans < 0) rans = i16(-rans);
    if (rans == 0) rans = 1;
    int us = 0, usEnd = 5, them = 5, themEnd = 11;
    if (who >= 5) us = 5, usEnd = 11, them = 0, themEnd = 5;
    if (!boss) {  // 다섯 가지가 모두 밀리면 달아난다: 사람 수, 체력, 마법력, 공격 대 방어, 기분
        auto sum = [](int first, int last, auto value) {
            u16 t = 0;
            for (int i = first; i < last; i++) t += u16(value(i));
            return t;
        };
        int behind = 0;
        auto weigh = [&](auto mine, auto theirs) { behind += sum(us, usEnd, mine) < sum(them, themEnd, theirs); };
        auto same = [&](auto value) { weigh(value, value); };
        same([](int i) { return cur(i, 0) != 0; });
        same([](int i) { return cur(i, 0); });
        same([](int i) { return cur(i, 1) ? cur(i, 7) : 0; });
        weigh([](int i) { return cur(i, 2); }, [](int i) { return cur(i, 3); });
        same([](int i) { return v::OP(i)[2]; });
        if (behind == 5) return v::gcho = 0, i16(1);
    }
    for (u16 left = 100; attack[type] <= u16(tcRand()) % u16(left + 1);) {
        if (!attack[type]) break;  // 원본은 여기서 멈춘다. 이런 성격의 적은 없다
        left -= u16(attack[type]);
    }
    const u8* o = v::OP(who);
    if (o[17] == 1) us = them = 0, usEnd = themEnd = 11;  // 혼란: 아무나
    bool heal = false;
    if (cur(who, 0) < u16(v::sexs(who, 0).max) / 3) {  // 위태로우면 한 번에 쓰러뜨릴 상대를 찾고, 없으면 회복한다
        for (int i = them; i < themEnd; i++)
            if (u16(cur(who, 2) - cur(i, 3)) > cur(i, 0)) return v::gcho = i16(fightai(who)), v::sobys = u8(i), i16(0);
        heal = o[16] != 1 && o[17] != 1;
    }
    const i16 slot = heal ? gpai(who, -1, 0) : i16(-1);
    if (slot >= 0) {
        v::gcho = v::GP(who)[slot];
        bool hurt = cur(who, 0) < u16(v::sexs(who, 0).max);
        for (int i = us; i < usEnd && !hurt; i++) hurt = cur(i, 0) < u16(v::sexs(i, 0).max);
        if (hurt) v::sobys = u8(who);
        return 0;
    }
    v::gcho = i16(fightai(who));
    if (type < 8) v::sobys = u8(sai(them, themEnd, 0));
    else if (type == 8) {
        for (int i = them; i < themEnd; i++)
            if (v::OP(i)[9] == 1 && cur(i, 0)) return v::sobys = u8(i), i16(0);
        const i16 unused = i16(tcRand() % 8 - 1);
        v::sobys = u8(sai(them, themEnd, unused));
    } else if (type == 9) {  // 잘 먹히는 상대부터. 원본은 첫 바퀴에서 쓰러졌는지 보지 않는다
        for (int least : {70, 50, 20})
            for (int i = them; i < themEnd; i++)
                if (affinity(o[5], i) > least && (least == 70 || cur(i, 0))) return v::sobys = u8(i), i16(0);
        if (o[9] != 2) return 1;
    }
    return 0;
}

// 효과의 크기를 인물 옆에 띄운다
static void showAmount(i16 x, i16 y, i16 amount, i8 color) { ss123(x, y, u16(abs(amount)), 1, color, 4, 2); }

// 두 면에 인물을 다시 그린다
static void redraw(i16 who, i8 pose) {
    fp_fimg(who, pose, 0);
    msetactivepage(1);
    fp_fimg(who, pose, 0);
    msetactivepage(0);
}

// 공격이나 마법, 물건의 효과를 target에게 적용하고 체력의 변화를 돌려준다.
// kind 0 힘, 1 마법, 2 이상 둘 다. effect는 what이 고르는 능력이나 상태의 변화이고, 음수면 해로운 것이다
i16 killai(i16 who, i16 target, i16 hp, i16 effect, i16 kind, i16 nature, i16 what) {
    u8* o = v::OP(target);
    Stat& life = v::sexs(target, 0);
    const bool attack = hp < 0;
    int hit = 1;
    v::gcho = 0;
    tcSrand(u16(tcTime()));
    if (hp > 0) {
        if (kind < 4) hp += i16(cur(who, 7) >> 3);
    } else if (hp < 0) {
        if (o[12] == 1) {  // 맞으면 잠이 깬다
            o[12] = 0;
            msetactivepage(v::page);
            if (target > 4) fimg_1(v::fitxy[target].x, v::fitxy[target].y, 0, 0, i8(target), 0);
            else fp_fimg(target, 0, 0);
            msetactivepage(0);
        }
        i16 power = i16(-hp);
        i32 guard = 0;
        const int open = 1 - o[3];  // 마법이 통하지 않는 몸이면 0
        const i32 magic = cur(who, 7) / 6 + cur(who, 7);
        if (kind == 0) power = i16(-(u16(cur(who, 2) + power))), guard = cur(target, 3);
        else if (kind == 1) power = i16(i16(-(magic + power)) * open), guard = i32(cur(target, 7)) * open;
        else if (kind > 1) {
            i32 extra = (magic - cur(target, 7)) * open;
            if (extra < 0) extra = 0;
            power = i16(power + i16(-(power + cur(who, 2) + extra)));  // 기술 자체의 위력은 상쇄된다
            guard = cur(target, 3);
        }
        tcRand(), tcRand();  // 운을 재지만 결과는 쓰지 않는다
        i32 edge = cur(who, 4) / 10 - cur(target, 4) / 10 + cur(who, 5) / 10 - cur(target, 5) / 10 + v::OP(who)[2] - o[2];
        if (edge < -100) edge = -100;
        if (edge > 100) edge = 100;
        power = i16(power + guard);
        if (power > 0) power = 0;
        if (edge >= 0) {
            const i32 luck = tcRand() % (edge + 100);
            power -= i16(tcRand() % (edge + 1));
            if (luck < 5) hit = 0;
            else if (luck > 95) power = i16(power * 2);
        } else {
            hit = 0;
            const i32 chance = edge + 100 < 65 ? 65 : edge + 100;
            if (tcRand() % 100 < chance) hit = tcRand() % 200 < 5 ? 0 : 1;
            const int dice = tcRand() % 10;
            const i16 rest = i16(tcRand() % i16(-edge) + power);
            if (dice <= 5) power += i16(dice);
            else power = rest < 0 ? rest : i16(0);
        }
        power = i16(power * hit);
        if (power > 0) power = 0;
        const i32 dealt = i32(affinity(nature, target)) * power / 100;
        hp = i16(dealt);
        if (hp > 0) hp = i16(dealt / 3);  // 체질에 맞는 공격은 오히려 회복시킨다
    }
    if (life.cur || (what == 17 && effect > 0)) {
        if (hp > 0) hp = sexscc(target, 0, hp);
        else if (hp < 0) {
            if (v::sexs(target, 12).max == 2) hp /= 2;  // 방어
            if (nature == 2 && o[6] == 1) hp = 0;
            if (gCheat.hit10 && ally(who) && !ally(target)) hp = i16(std::max<int>(hp * 10, -30000));
            sexscc(target, 0, hp);
        }
    }
    i8 color = 11;
    if (effect < 0) {
        color = 1;
        if (hit == 1) hit = affinity(nature, target) > tcRand() % 80;
        else hit = tcRand() % 100 < 10;
        if (o[0] == 1) hit = 0;
        if (target == 0 && what == 14) hit = 0;
        if (what == 20 && unhurt(target)) hit = 0;
    }
    // 해로운 효과는 두 사람의 마법력만큼 덜하다. 공격이면 원본이 음수를 부호 없이 나눠 큰 수가 되는 것도 그대로 둔다
    auto weaken = [&](u16 by) {
        const i32 mine = u16(v::sexs(who, 7).max * (attack ? -1 : 1)) / by, theirs = u16(v::sexs(target, 7).max) / by;
        effect = i16((effect + mine + theirs) * hit);
    };
    if (what < 8) {
        if (effect < 0) weaken(30);
        else if (effect == 0) what = -1;
        if (what >= 0) sexscc(target, what, effect);
    } else if (what == 8) {  // 기분
        if (effect > 0) {
            o[2] += u8(effect);
            if (o[2] > 100) o[2] = 100;
            if (o[2] > 80) o[16] = 1;
        } else weaken(100), o[2] += u8(effect);
    } else if (what < 16) {  // 12~18: 잠, 독, 저주, 침묵, 흥분, 혼란, 마비
        o[what + 3] = effect > 0 ? 0 : u8(hit);
        if (what == 11) sexscc(target, 4, i16(effect * 8 * hit));
    } else if (what == 16) o[19] = effect > 0 ? 0 : u8(hit);
    else if (what == 17) {  // 모든 능력
        if (effect > 0 || hit > 0)
            for (int k = 2; k < 8; k++) {
                i16& s = v::sexs(target, k).cur;
                s = s > 0 && s + effect >= 0 ? i16(s + effect) : i16(0);
            }
    } else if (what == 18) {  // 저절로 회복
        if (effect > 0) o[19] = 2;
        else if (o[19] == 2) o[19] = u8(2 - hit * 2);
    } else if (what == 19) o[3] = effect > 0 ? 0 : u8(hit);
    else if (what == 20) {  // 되살리기와 즉사
        if (effect > 0 && life.cur <= 0) {
            life.cur = i16(u16(life.max) / 3);
            if (v::ftcheck == 1) redraw(target, 6);
        } else if (effect < 0 && u16(life.cur) <= 250 && !unhurt(target)) {
            effect = life.cur;
            life.cur = i16(life.cur * (1 - hit));
        }
    } else if (what == 21) {  // 체력 빼앗기
        if (hp < 0) {
            Stat& mine = v::sexs(who, 0);
            if (gCheat.hit10 && ally(who)) mine.cur = i16(std::max<int>(mine.cur, std::min<int>(mine.max, mine.cur - hp * hit)));  // 넘치면 죽은 것이 된다
            else mine.cur -= i16(hp * hit);
            v::gcho = hp, effect = 0;
            showAmount(v::fitxy[who].x, v::fitxy[who].y + 20, hp, 11);
        }
    } else if (what == 22) {  // 마력 빼앗기. 원본대로 0보다 작아질 수 있다
        if (effect < 0 && hit > 0) {
            v::sexs(target, 1).cur += effect;
            showAmount(v::fitxy[who].x, v::fitxy[who].y + 20, effect, 11);
            v::sexs(who, 1).cur -= effect;
            v::gcho = effect;
        }
    } else if (what == 23) o[6] = 1, redraw(target, 0);
    if ((hit > 0 || effect > 0) && effect != 0 && abs(effect) != 1)
        showAmount(v::fitxy[target].x + (target < 5 ? -30 : 30), v::fitxy[target].y + 30, effect, color);
    if (hp < 0) {  // 맞으면 약이 오른다
        if (o[2] + 1 <= 100) o[2]++;
        if (o[2] > 90) o[16] = 1;
    }
    return hp;
}

// 쓰러진 인물을 치운다. enemies 0은 아군(누운 그림), 1은 적. marked는 이번에 맞은 사람 표시
void endnopops(i16 enemies, const u8* marked) {
    bool any = false;
    if (enemies == 0) {
        setvisualpage(v::page);
        msetactivepage(1 - v::page);
        for (i16 i = 0; i < 5; i++)
            if (!cur(i, 0) && marked[i]) fp_fimg(i, 8, 0), any = true, opsup_s(i);
    } else {
        auto fallen = [&](int i) { return marked[i - 5] && !cur(i, 0); };
        msetactivepage(v::page);
        for (int i = 5; i < 11; i++)
            if (fallen(i)) putmark(v::fitxy[i].x, v::fitxy[i].y, v::mkfr[i], 0), any = true;
        setvisualpage(v::page);
        if (any) {
            msetactivepage(1 - v::page);
            for (int i = 5; i < 11; i++)
                if (fallen(i)) putimage(v::fitxy[i].x, v::fitxy[i].y, v::bigptr4 + v::motsize[i - 5], COPY_PUT);
        }
    }
    setvisualpage(1 - v::page);
    msetactivepage(1 - v::page);
    if (any) pagecopy(0, 0, 0, 1 - v::page);
}

// 기술의 효과를 대상(all이면 그쪽 모두)에게 적용하고 피해를 숫자로 보인다. 빗나가면 MISS
void hp_kill(i16 who, i16 target, i16 kind, i16 nature, i16 all, i16 what) {
    u8 marked[11] = {};
    i16 dealt[6] = {}, amount = 0, effect = 0;
    marked[who] = 1;
    int first = target, last = target + 1;
    if (all) first = target > 4 ? 5 : 0, last = target > 4 ? 11 : 5;
    const int side = target > 4 ? 20 : -20;
    for (int i = first; i < last; i++)
        if (cur(i, 0) || (v::sexs(i, 0).max && who < 5 && target < 5)) {
            amount = v::sexs_p[0], effect = v::sexs_p[1];
            dealt[i - first] = killai(who, i16(i), amount, effect, kind, nature, what);
            marked[i] = 1;
        }
    setvisualpage(1 - v::page);
    i8 color = 12;
    for (int i = first; i < last; i++) {
        if (!marked[i]) continue;
        const i16 n = dealt[i - first], x = i16(v::fitxy[i].x + side), y = i16(v::fitxy[i].y + 15);
        if (n < 0) color = 3;
        if (n == 0 && (amount < 0 || effect < 0)) putmark(x + 1, y + 1, v::ssf(0x25E8), 0), putmark(x, y, v::ssf(0x25E8), 3);
        else showAmount(x, y, n, color);
    }
    dlkey(12);
    pagecopy(0, 0, 0, 1);
    endnopops(0, marked);
    endnopops(1, marked + 5);
}

// 기술을 쓸 상대를 화살표로 고른다. gcho에 남기고 1, 그만두면 0. 회복이면 아군부터 보이고 Enter로 편을 바꾼다
i16 who_p(i16 backX, i16 backY, i16 n) {
    const WaitFor waiting({Waiting::Target});
    get();
    bool enemies = spell(n - 1).kind >= 0;
    int at = enemies ? 5 : 0;
    auto there = [&](int i) { return (enemies ? v::sexs(i, 0).cur : v::sexs(i, 0).max) != 0; };
    for (int k = 0; k < 6; k++)
        if ((enemies ? v::sexs(at + k, 0).cur : v::sexs(at + k, 0).max) > 0) {
            at += k;
            break;
        }
    auto point = [](int i) {
        const i16 x = i16(v::fitxy[i].x + 40), y = i16(v::fitxy[i].y + 20);
        getimage(x, y, x + 31, y + 15, v::bak[1]);
        p_imag(x, y, v::ssf(0x470), v::ssf(0x524), 0);
    };
    auto unpoint = [](int i) { putimage(v::fitxy[i].x + 40, v::fitxy[i].y + 20, v::bak[1], COPY_PUT); };
    setvisualpage(v::page);
    msetactivepage(v::page);
    point(at);
    v::mok = 0, v::key = 0;
    while (v::key != v::nokey) {
        const int old = at;
        gWaiting.x = i16(at);
        v::x = 150, v::y = 150;
        if (v::mouins) samuxy(v::x, v::y);
        v::px = v::x, v::py = v::y;
        if (v::mouins) v::mok = mous();
        if (kbhit()) {
            opsd(300);
            v::key = biosKey();
            if (v::key == 0x1C0D) enemies = !enemies, at = enemies ? 5 : 0, v::key = 0;
            if (v::key == 0x4800) v::y -= 20;
            else if (v::key == 0x5000) v::y += 20;
            else if (v::key == 0x4B00) v::x -= 16;
            else if (v::key == 0x4D00) v::x += 16;
            get();
        }
        const int first = enemies ? 5 : 0, last = enemies ? 10 : 4;
        if (v::y > v::py || v::x > v::px) {
            do at = at >= last ? first : at + 1;
            while (!there(at));
        } else if (v::y < v::py || v::x < v::px) {
            do at = at <= first ? last : at - 1;
            while (!there(at));
        }
        if (i16 tx, ty; gHost->tap(tx, ty)) {  // 누른 인물을 가리키고, 이미 가리키고 있으면 고른다
            int best = -1, dist = 1 << 30;
            for (int i = 0; i < 11; i++) {
                if ((i < 5 ? v::sexs(i, 0).max : v::sexs(i, 0).cur) <= 0) continue;
                const int w = i < 5 ? 56 : rd16(v::ftr[i]), h = i < 5 ? 58 : rd16(v::ftr[i] + 2);
                const int dx = tx - v::fitxy[i].x - w / 2, dy = ty - v::fitxy[i].y - h / 2, d = dx * dx + dy * dy;
                if (abs(dx) < w / 2 + 24 && abs(dy) < h / 2 + 20 && d < dist) best = i, dist = d;
            }
            if (best == at) v::mok = 1;
            else if (best >= 0) at = best, enemies = at >= 5;
        }
        if (at != old) unpoint(old), point(at);
        if (v::mok == 1 || v::key == v::keyss) {
            v::gcho = i16(at);
            unpoint(at);
            pagecopy(0, 0, 0, v::page);
            setvisualpage(1 - v::page);
            msetactivepage(1 - v::page);
            opsd(800);
            return 1;
        }
        if (v::mok == 2 || v::key == v::nokey) {
            unpoint(at);
            setvisualpage(1 - v::page);
            msetactivepage(1 - v::page);
            v::x = backX, v::y = backY;
            v::key = 0, v::mok = 0;
            opsd(100);
            return 0;
        }
    }
    return 0;
}
