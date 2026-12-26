#include "game.h"

static u16 messageRange(i16 msg, u16& end) {
    tcFseek(v::fpidx, u16(msg << 1), 0);
    u16 from = u16(tcGetw(v::fpidx));
    end = u16(tcGetw(v::fpidx));
    tcFseek(v::fpm, u16(from << 1), 0);
    return from;
}

std::vector<u8> gGlyphs;
std::atomic<bool> gNewGlyphs{false};

static void putglyph(i16 glyph, int col, i16 y, i8 color, i8 shadow) {
    tcFseek(v::fpfont, u16(glyph * 30), 0);
    u8* bits = v::fxt + 2;
    tcFread(bits, 30, 1, v::fpfont);
    if (gNewGlyphs && glyph >= 0 && size_t(glyph) * 30 + 30 <= gGlyphs.size()) memcpy(bits, gGlyphs.data() + glyph * 30, 30);
    u16 rows[15];
    for (int r = 0; r < 15; r++) rows[r] = u16(bits[r * 2] << 8 | bits[r * 2 + 1]);
    gHost->glyph(glyph, col * 8 - 1, y, rows, false);
    if (shadow)  // 흰 글자를 먼저 찍고, 왼쪽으로 한 픽셀 옮겨 본래 색을 덮는다
        for (int r = 0; r < 15; r++)
            for (int k = 0; k < 2; k++) vgaWrite(u16(y * 80 + col + r * 80 + k), bits[r * 2 + k]);
    for (int n = 0; n < 30; n++)
        for (int b = 0; b < 8; b++)
            if (bits[n] >> (7 - b) & 1) putpixel(i16(col * 8 + b + (n & 1) * 8 - 1), i16(n / 2 + y), color);
    gHost->glyph(glyph, col * 8 - 1, y, rows, true);
}

// 원본에 없는 글. 글꼴 번호로 적고 -1은 빈칸
void putglyphs(std::initializer_list<i16> glyphs, i16 x, i16 y, i8 color) {
    int col = x / 8;
    for (i16 g : glyphs) {
        if (g >= 0) putglyph(g, col, y, color, 1);
        col += 2;
    }
}

// 메시지 한 개. 글자 코드 0은 줄 바꿈, 1은 빈칸, 10은 주인공 이름, 11부터 글꼴 번호 + 10
void txtput(i16 msg, i16 x, i16 y, i8 color, i8 shadow) {
    u16 end;
    int name = 0, col = x / 8;
    for (u16 i = messageRange(msg, end); i < end; i++) {
        u16 c = u16(tcGetw(v::fpm));
        if (c == 0) {
            y += 20, col = x / 8;
            continue;
        }
        if (c != 1) {
            if (c < 10) continue;
            i16 glyph = i16(c - 10);
            if (c == 10) glyph = v::mstname[name], name = (name + 1) & 3;
            if (glyph < 0) continue;
            putglyph(glyph, col, y, color, shadow);
        }
        col += 2;
    }
}

void window_p(i16 x1, i16 y1, i16 x2, i16 y2) {
    inz(x1 - 1, y1 + 3, x2 + 18, i8(y2 + 17), 0);
    setcolor(15);
    setfillstyle(1, 0);
    bar(x1 - 11, y1 - 7, x2 + 10, y2 + 10);
    putimage(x1 - 10, y1 - 7, v::ssf(0x1C0), OR_PUT);
    putimage(x1 - 10, y2 - 3, v::ssf(0x26C), OR_PUT);
    putimage(x2 - 12, y1 - 7, v::ssf(0x318), OR_PUT);
    putimage(x2 - 12, y2 - 3, v::ssf(0x3C4), OR_PUT);
    auto h = [&](int in, int y) { line(i16(x1 + in), i16(y), i16(x2 - in), i16(y)); };
    auto w = [&](int x, int top, int bottom) { line(i16(x), i16(y1 + top), i16(x), i16(y2 - bottom)); };
    setcolor(11);
    h(0, y1 - 6), h(10, y1 - 1), h(0, y2 + 4), h(10, y2 + 9);
    w(x1 - 3, 0, 0), w(x1 - 2, 0, 0), w(x1 - 8, 5, 2), w(x1 - 9, 5, 2);
    w(x2 + 7, 0, 0), w(x2 + 8, 0, 0), w(x2 + 2, 5, 2), w(x2 + 1, 5, 2);
    setcolor(5);
    h(5, y1 - 7), h(10, y1 - 2), h(5, y2 + 5), h(10, y2 + 10);
    w(x1 - 1, 0, 0), w(x1 - 10, 5, 5), w(x2 + 9, 0, 0);
    setcolor(7);
    h(13, y1 - 5), h(5, y1), h(3, y2 + 3), h(3, y2 + 8);
    w(x1 - 1, 5, 5), w(x1 - 7, 3, 3), w(x2, 5, 5), w(x2 + 6, 3, 3);
}

// 글에 맞는 창을 열고 메시지를 보여 준다. mode 0은 잠시, 1은 글 길이만큼 또는 키까지, 2는 그대로 둔다
void speak_w(i16 x, i16 y, i16, i16, i16 msg, i16 color, i8 mode) {
    i16 oldX = v::x, oldY = v::y;
    u16 end, from;
    u8 row = 1, width[4] = {0, 1, 1, 1};
    v::mok = 0;
    from = messageRange(msg, end);
    for (u16 i = from; i < end; i++) {
        i16 c = tcGetw(v::fpm);
        if (end - 1 != i && c == 0) row++;
        else if (row >= 1 && row <= 3) width[row]++;
    }
    // 셋째 줄이 가장 길어도 둘째 줄이 첫 줄보다 길 때만 반영하는 것이 원본 동작이다
    u8 w = width[1];
    if (w < width[2]) {
        w = width[2];
        if (w < width[3]) w = width[3];
    }
    window_p(x - 16, y - 10, w * 16 + x, row * 20 + y);
    txtput(msg, x, y, i8(color), 1);
    if (mode < 2) {
        if (mode == 0) delay(u16(i8(color) == 3 ? v::mdaly * 850 : 700));
        if (mode == 1) dlkey(u16((u16(end - from) >> 1) + 50));
        setvisualpage(v::page);
        pagecopy(0, 0, 0, v::page);
        setvisualpage(1 - v::page);
        get();
    }
    v::x = oldX, v::y = oldY;
}

// 말풍선(balloon 0~2)과 그 안의 표시. 3이면 지운다
void talkpop(i16 x, i16 y, i16 mark, i16 balloon, u8* save) {
    if (balloon >= 3) return putimage(x, y, save, COPY_PUT);
    getimage(x, y, x + 39, y + 29, save);
    msetactivepage(1 - v::page);
    p_imag(x, y, v::ssf(u16(balloon * SPR + 0x552)), v::ssf(u16(balloon * SPR + 0x7AE)), 0);
    p_imag(x + 6, y + 4, v::ssf(u16(mark * 0x16E + 0xE2E)), v::ssf(u16(mark * 0x16E + 0xF52)), 0);
    setvisualpage(1 - v::page);
}

void talkpops(i16 x, i16 y, i8 mark, i8 balloon, u8* save, i16 ms) {
    talkpop(x, y, mark, balloon, save);
    delay(u16(v::mdaly * ms));
    talkpop(x, y, 0, 3, save);
}

// 표시를 네 가지 색으로 깜빡인다. save가 비어 있지 않으면 두 페이지의 배경을 되돌린다
void markpop(i16 x, i16 y, const u8* mask, u8* save) {
    if (*save) putimage(x, y, save, COPY_PUT);
    for (i16 c : {3, 11, 15, 0}) putmark(x, y, mask, c), delay(u16(v::mdaly * 150));
    if (*save) {
        putimage(x, y, save, COPY_PUT);
        msetactivepage(v::page);
        putimage(x, y, save, COPY_PUT);
        msetactivepage(1 - v::page);
    }
}

// ── 입력 ──
void get() { keyFlush(); }

// 마우스를 읽고, 단추를 뗄 때까지 기다린다
i8 mous() {
    i16 x = 0, y = 0, b = 0;
    if (!mouseRead(x, y, b)) return 0;
    i16* m = reinterpret_cast<i16*>(ds<FP>(0x3158).p());
    m[0] = v::x = x, m[1] = v::y = y, m[2] = b;
    for (i16 held = b; held;) mouseRead(x, y, held);
    return i8(b);
}

void samuxy(i16 x, i16 y) { gHost->mouseMove(x, y); }

// 키나 단추를 누르거나 ticks(1/18.2초)가 지나면 돌아온다
void dlkey(u16 ticks) {
    const WaitFor waiting({Waiting::Text});
    i16 oldX = v::x, oldY = v::y;
    u16 passed = 0;
    get();
    u16 start = u16(biosTicks());
    while (passed < ticks) {
        passed = u16(u16(biosTicks()) - start);
        if (v::mouins) v::mok = mous();
        if (kbhit() || v::mok) {
            get();
            break;
        }
    }
    v::key = 0, v::mok = 0;
    v::x = oldX, v::y = oldY;
}
