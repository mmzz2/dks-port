// 이야기의 진행. 이야기마다의 연출은 원본 함수 이름대로 story_*.cpp에 있다
#include "game.h"

struct Entry { u16 seg, off; const char* name; i16 (*run)(); };
template <auto F>
static i16 any() {
    if constexpr (std::is_void_v<decltype(F())>) return F(), i16(0);
    else return i16(F());
}
#define GO(seg, off, fn) {seg, off, #fn, any<fn>}
static const Entry entries[] = {
#include "stories.inc"
};

// 원본의 함수 포인터 표에 적힌 이야기를 실행한다
i16 callGame(FP go) {
    const WaitFor waiting({Waiting::None});
    const u16 seg = u16(go.seg - LOAD_SEG);
    for (const Entry& e : entries)
        if (e.seg == seg && e.off == go.off) return e.run();
    return unported("이야기", seg, go.off);
}

// 지금 이야기 단계에서 이 맵이 달라지는 점 (LBR2)
void walksex() {
    v::walk_pd = 0, v::pd_a = 0, v::pd_b = 0, v::lovepd = 0;
    FP f = tcFopen("lbr2", "rb");
    tcFseek(f, v::progress * 10, 0);
    if (u8(tcFgetc(f)) == v::opwt) v::walk_pd = u8(tcFgetc(f)), v::pd_a = i8(tcFgetc(f)), v::pd_b = i8(tcFgetc(f)), v::lovepd = i8(tcFgetc(f));
    struct {
        u8 from, exits, gkan, cells, unused;
        u8 to[13], at[18], set[9][3];
    } m;
    static_assert(sizeof m == 63);
    tcFseek(f, i16((v::opwt - 1) * 63 + 2500), 0);
    u8 raw[63];
    tcFread(raw, 63, 1, f);
    memcpy(&m, raw, 63);
    if (m.from < v::progress) {
        for (int i = 0; i < 8; i++)
            if (m.exits && m.to[i]) v::exits[i] = m.to[i];
        for (int i = 0; i < 5; i++)
            if (m.gkan && m.to[i + 8]) v::gkan[i] = m.to[i + 8];
        for (int i = 0; i < 9; i++) {
            const u16 at = rd16(m.at + i * 2);
            if (m.cells && at) v::puter[0][at] = m.set[i][0], v::puter[7][at] = m.set[i][1], v::puter[8][at] = m.set[i][2];
        }
    }
    tcFclose(f);
    // 이야기가 끝날 때까지 지나갈 수 없는 곳
    if ((v::opwt == 0x22 && v::progress < 26) || (v::opwt == 0x65 && v::progress < 27)) v::pd_b = 19;
    else if (v::opwt == 0x90 && v::progress < 28) v::pd_b = 15;
    else {
        if (v::opwt == 0x90 && v::progress > 39) v::xyluni[0] = v::xyluni[1] = v::xyluni[2] = 20000;
        return;
    }
    v::lovepd = 13;
    v::walk_pd = 4;
}

static void turnBack(i16 msg, i16 step) {
    pagecopy(0, 0, 0, 0);
    speak_w(v::x - 40, v::y - 80, 0, 0, msg, 3, 1);
    v::progress--;
    v::a = v::aa, v::b = v::bb + step;
}
void walklove() { turnBack(0x2E9, -1); }
void walkking() { turnBack(0x678, 1); }

// 다섯 인물이 한꺼번에: 0 위를 보고 서기, 1 눈 감기, 2 정해진 방향 보기
void ffp(i16 how) {
    static const i8 face[5] = {1, 3, 1, 2, 0};
    for (int i = 0; i < 5; i++) {
        if (v::sexs(i, 0).max <= 0) continue;
        Point& p = v::sxy[i];
        const u8 pic = v::OP(i)[7];
        if (how == 0) fimg(pic * 8 + 2, p.x, p.y, 2);
        else if (how == 1) fimg(pic, p.x, p.y, 5);
        else if (how == 2) walk_up(&p.x, &p.y, 0, v::puter[2] + pic * SPR * 8, v::bak0(i), face[i], 0);
    }
}

// 두 그림을 번갈아 보인다
void kaoss(i16 x, i16 y, u8* one, u8* two, u8* save, i8 times, i16 ms) {
    ms = i16(v::mdaly * ms);
    auto put = [&](i8 pg, u8* img) {
        msetactivepage(pg);
        putimage(x, y, save, COPY_PUT);
        p_imag(x, y, img, img + SPR_MASK, 0);
    };
    put(v::page, one);
    setvisualpage(v::page);
    put(1 - v::page, two);
    delay(u16(ms));
    setvisualpage(1 - v::page);
    for (int i = 0; i < times; i++) {
        delay(u16(ms)), setvisualpage(v::page);
        delay(u16(ms)), setvisualpage(1 - v::page);
    }
}

// 물건이나 마법으로 일어나는 이야기: 맵 35의 제단에서 셋째 인물이 마법을 배운다
void mosoitem() {
    if ((v::xy != 0xBD && v::xy != 0xBE) || v::opwt != 0x23 || v::sexs(2, 0).max <= 0) return;
    u8 &first = ds<u8>(0x8BB), &second = ds<u8>(0x8BC);
    const u8 level = v::OP(2)[4];
    auto back = [] { v::b += 2, v::bb = v::b, xys(); };
    if (first == 0 && level > 14) back(), v::aa = v::xy, covdlm(0x54), first = 1;
    else if (second == 0 && level > 19) back(), v::aa = v::xy, covdlm(0x55), second = 1;
    else if (first == 0) back(), covdlm(0x53);
}

void bkjump() {
    if (v::opwt != 0x26 || v::progress != 24 || v::xy != 0x1A5) return;
    v::daitay = 1;
    static const i16 faces[6] = {0x44, 0x38, 0x45, 0x46, 0x3A, 0x3B};
    memcpy(v::sexs_p + 8, faces, sizeof faces);
    openpt(0, 5, v::bigptr0);
    opmohobbm(0x48, v::bigptr0 + 20000, 0);
    opentxt(1, 2);
    for (int i = 0; i < 3; i++) {
        v::aa = v::a, v::bb = v::b;
        if (i < 2) v::b++;
        else v::a--;
        msetactivepage(v::page);
        movepage1(0);
        msetactivepage(1 - v::page);
    }
    pagecopy(0, 0, 0, 0);
    covdlm(10);
    v::lunisss = 3;
    v::x = 320, v::y = 180;
    xys();
    v::aa = v::xy;
    v::progress++;
    openwalk(0x26);
}
