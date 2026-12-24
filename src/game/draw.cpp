#include <cstdlib>

#include "game.h"

static u8* pagePixels(int page) { return M.vram + (page & 1) * PAGE_PIXELS; }

// 마스크가 1인 곳은 배경을 남기고 그림을 겹친다. 그리기 영역(toxs~toyz)을 바이트 단위로 자른다.
// 왼쪽에서 잘릴 때 줄 끝을 넘겨 읽는 것까지 원본과 같다
void newputo(i16 x, i16 y, const u8* img, const u8* mask, i16 rows) {
    int w = rd16(img) / 8 + 1, mw = mask[0] ? mask[0] : w;
    int n = mw, imgBack = w, maskBack = mw, left = x, ax = x;
    if (rows >= 0 && x < v::toxs) {
        n = mw - (v::toxs - x) / 8;
        imgBack = maskBack = n;
        ax = abs(x), left = v::toxs;
    } else if (rows >= 0 && x + mw * 8 >= v::toxz) n = mw - (x + mw * 8 - v::toxz) / 8 - 1;
    int shift = left % 8 ? ax % 8 : 0;
    int maskRows = rows > 0 ? rows : mask[1], imgRows = rows > 0 ? rows : rd16(img + 2) + 1;
    int top = y < v::toys ? v::toys - y : 0, count = left % 8 ? maskRows : (imgRows > maskRows ? imgRows : maskRows);
    if (n < 0) return;
    for (int r = top; r < count && y + r < v::toyz; r++) {
        u8* dst = pagePixels(v::wpage) + (y + r) * SCREEN_W + left / 8 * 8;
        const u8 *im = img + r * w * 4 + w + 4 - imgBack, *mk = mask + r * mw + mw + 2 - maskBack;
        u8 px[1200];
        memcpy(px, dst, size_t(n + 1) * 8);
        bool pic = r < imgRows;
        int bytes = pic || left % 8 ? w : n;
        for (int i = 0; i < bytes && i <= n; i++)
            for (int b = 0; b < 8; b++) {
                u8& p = px[i * 8 + shift + b];
                if (!(mk[i] >> (7 - b) & 1)) p = 0;
                if (pic)
                    p |= (im[i] >> (7 - b) & 1) << 3 | (im[i + w] >> (7 - b) & 1) << 2 | (im[i + w * 2] >> (7 - b) & 1) << 1 |
                         (im[i + w * 3] >> (7 - b) & 1);
            }
        if (bytes == w && w < n)
            for (int b = 0; b < 8; b++)
                if (!(mk[w] >> (7 - b) & 1)) px[w * 8 + shift + b] = 0;
        memcpy(dst, px, size_t(n + 1) * 8);
    }
}

// 마스크가 0인 곳을 한 색으로 칠한다
void putmark(i16 x, i16 y, const u8* mask, i16 color) {
    if (x % 8 < 0) return;  // 원본은 왼쪽으로 벗어나면 비트 이동이 넘쳐 아무것도 그리지 않는다
    int full = mask[0], n = full;
    if (x + n * 8 > v::toxz) n = u8(n - (x + n * 8 - v::toxz) / 8);
    // 잘리면 줄 간격도 함께 줄어드는 것이 원본 동작이다
    for (int r = 0; r < mask[1] && y + r < v::toyz; r++) {
        while (y + r < 5) r++;
        u8* dst = pagePixels(v::wpage) + (y + r) * SCREEN_W + x;
        const u8* m = mask + 2 + n * r;
        for (int i = 0; i < n * 8; i++)
            if (!(m[i >> 3] >> (7 - (i & 7)) & 1)) dst[i] = color & 15;
    }
}

// 그리기 영역으로 잘라서 저장
void cgetimage(i16 x1, i16 y1, i16 x2, i16 y2, u8* dst) {
    if ((x2 + 1 - x1) % 8) x2 += 8 - (x2 + 1 - x1) % 8;
    if (x1 > x2 || y1 > y2) return;
    if (x1 < v::toxs) {
        if (x2 < v::toxs) return;
        x1 = v::toxs;
    } else if (x2 > v::toxz) {
        if (x1 > v::toxz) return;
        x2 = v::toxz;
    }
    if (y1 < v::toys) {
        if (y2 < v::toys) return;
        y1 = v::toys;
    } else if (y2 > v::toyz) {
        if (y1 >= v::toyz) return;
        y2 = v::toyz;
    }
    getimage(x1, y1, x2, y2, dst);
}

void cputimage(i16 x, i16 y, u8* img, i8 op) {
    i16 w = i16(rd16(img)), h = i16(rd16(img + 2));
    auto put = [&](int o, int n) { img[o] = u8(n % 256), img[o + 1] = u8(n / 256); };
    if (x < v::toxs) {
        if (x + w < v::toxs) return;
        x = v::toxs;
    }
    if (x + w > v::toxz) {
        if (x > v::toxz) return;
        put(0, v::toxz - x);
    }
    if (y < v::toys) {
        if (y + h < v::toys) return;
        y = v::toys;
    }
    if (y + h > v::toyz) {
        if (y >= v::toyz) return;
        put(2, v::toyz - y);
    }
    putimage(x, y, img, op);
    put(0, w), put(2, h);
}

// 플레인 4장이 이어진 줄(80바이트 간격)을 화면에 옮긴다
static void blitPlanes(u16 addr, const u8* src, int gap, int bytes) {
    u8* d = vramAt(addr);
    for (int i = 0; i < bytes * 8; i++) {
        int b = i >> 3, s = 7 - (i & 7);
        d[i] = u8((src[b] >> s & 1) | (src[b + gap] >> s & 1) << 1 | (src[b + gap * 2] >> s & 1) << 2 | (src[b + gap * 3] >> s & 1) << 3);
    }
}

void spmove(const u8* src, i16 from, i16 bytes, i16 dst, u16 rows, i8 page) {
    for (u16 r = 0; r < rows; r++) blitPlanes(u16(page * 0x8000 + dst + r * 80), src + from + r * 320, 80, bytes);
}

void putbbm(i16 x, i16 y, const u8* tile, i8 page) {
    for (int r = 0; r < 30; r++) blitPlanes(u16(page * 0x8000 + x / 8 + (y + r) * 80), tile + r * 5, 150, 5);
}

// 맵이 밀릴 때 가장자리 타일의 일부만 그린다
void putbbm1(i16 x, i16 y, const u8* tile, u8 rowEnd, u8 cols, u8 row, u8 right, i8 page) {
    for (int r = row; r < rowEnd; r++) blitPlanes(u16(page * 0x8000 + x / 8 + (y + r) * 80), tile + 5 - right + r * 5, 150, cols);
}

// 비트 순서를 뒤집는다. 비트 0이 두 번 들어가고 비트 7이 빠지는 것이 원본 동작이다(뒤집은 그림이 한 픽셀 밀린다)
u8 bitf(u8 v) {
    u8 r = v & 1;
    for (int i = 0; i < 7; i++) r = u8(r << 1 | (v >> i & 1));
    return r;
}

// 좌우로 뒤집어 그린다. inPlace면 그리지 않고 원본 그림을 뒤집어 둔다
void imag_b(i16 x, i16 y, u8* img, u8* mask, i16, i8 inPlace) {
    int w = rd16(img) + 1, rows = rd16(img + 2), rest = w % 8, partial = rest != 0, bytes = w / 8 + partial;
    if (w / 8 == 0) bytes = 1, partial = 0, rest = -8;
    else rest = 8 - rest;
    u8 pic[4 + 400] = {img[0], img[1], 0, 0}, msk[2 + 100] = {mask[0], 1};
    if (partial) pic[0] = u8(pic[0] + rest);
    for (int r = 0; r <= rows; r++) {
        for (int k = 0; k < 4; k++)
            for (int i = 0; i < bytes; i++) pic[4 + k * bytes + i] = bitf(img[4 + r * 4 * bytes + k * bytes + bytes - 1 - i]);
        for (int i = 0; i < bytes; i++) msk[2 + i] = bitf(mask[2 + r * bytes + bytes - 1 - i]);
        if (inPlace == 1) memcpy(img + 4 + r * 4 * bytes, pic + 4, size_t(bytes) * 4), memcpy(mask + 2 + r * bytes, msk + 2, size_t(bytes));
        else newputo(i16((1 - partial) * 8 + x - rest - 1), i16(y + r), pic, msk, 1);
    }
}

void p_imag(i16 x, i16 y, u8* img, u8* mask, i16 flip) {
    if (flip) imag_b(x, y, img, mask, 0, 0);
    else newputo(x, y, img, mask, 0);
}

// 두 페이지 모두에서 배경을 되돌린다
void no_pimage(i16 x, i16 y, const u8* img) {
    msetactivepage(v::page);
    putimage(x, y, img, COPY_PUT);
    setvisualpage(v::page);
    msetactivepage(1 - v::page);
    putimage(x, y, img, COPY_PUT);
    setvisualpage(1 - v::page);
}

// 창 그림자: 한 픽셀씩 엇갈려 검게 한다
void inz(i16 x1, i16 y1, i16 x2, i8 y2, i16 page) {
    int bytes = u8((x2 - x1) / 8 + 1), rows = u8(y2 - i8(y1) + 1), l = x1 % 8, r = 7 - x2 % 8;
    for (int j = 0; j < rows; j++) {
        while (y1 + j < 5) j++;
        u8* d = vramAt(u16(page * 0x8000 + (y1 + j) * 80 + x1 / 8));
        u8 pat = (y1 + j) % 2 ? 0x55 : 0xAA;
        auto clear = [&](int at, u8 m) {
            for (int b = 0; b < 8; b++)
                if (m >> (7 - b) & 1) d[at * 8 + b] = 0;
        };
        for (int i = 0; i < bytes; i++) {
            if (i < bytes - 1) clear(i, u8(pat >> l)), clear(i + 1, u8(pat << (8 - l)));
            else if (x1 % 8 < x2 % 8) clear(i, u8(u8(pat >> (r + l) << (r + l)) >> l));
            else clear(i, u8(pat >> l)), clear(i + 1, u8((pat << (8 - l)) >> r << r));
        }
    }
}

void fimg(i16 n, i16 x, i16 y, i8 set) {
    FP p = v::puter[set] + n * SPR;
    newputo(x, y, p, p + SPR_MASK, 0);
}

// 전투 인물. 제자리에 있으면 그림자를 깔고, 체력이 0이면 쓰러진 그림(8)으로 바꾼다
void fimg_1(i16 x, i16 y, i16 pic, i16 msk, i8 who, i8 flip) {
    int up = 0, rx = 0x18, ry = 4, dy = v::ftr[who][2] - 2;
    if (v::OP(who)[6] == 1) up = 7, rx = 0x10, ry = 2, dy = 0x25;
    setcolor(0);
    if (v::fitxy[who].x == x && v::fitxy[who].y == y && who < 5) {
        if (v::sexs(who, 0).cur == 0) pic = msk = 8;
        setfillstyle(1, 0);
        fillellipse(i16(x + 0x1E), i16(y + dy), i16(rx), i16(ry));
        y = i16(y - up);
    }
    p_imag(x, y, v::ftr[who] + pic * 0x524, v::mkfr[who] + msk * 0x14A, flip);
}

void msetactivepage(i8 page) { setactivepage(page), v::wpage = page; }

// page의 화면을 반대쪽 페이지로 복사한다
void pagecopy(i16 from, i16 to, i16 extra, i8 page) {
    memmove(vramAt(u16((1 - page) * 0x8000 + to)), vramAt(u16(page * 0x8000 + from)), size_t(u16(extra + 28000)) * 8);
}

void pagemove(i16 from, i16 to, i16 rows, i8 page, i16 bytes) {
    for (int r = 0; r <= rows; r++)
        memcpy(vramAt(u16((1 - page) * 0x8000 + to + r * 80 + 0x965)), vramAt(u16(page * 0x8000 + from + r * 80 + 0x965)), size_t(bytes) * 8);
}

// 보이는 14×10칸을 숨은 페이지에 그린다
void dito1() {
    // 원본처럼 부호 없이 비교한다. 왼쪽·위로 맵을 벗어난 자리면 아무것도 그리지 않는다
    // (0열·0행이면 원본은 끝나지 않으므로 음수에서 멈춘다)
    for (v::mx = v::a + 13; v::mx >= 0 && u16(v::mx) >= u16(v::a); v::mx--)
        for (v::my = v::b + 9; v::my >= 0 && u16(v::my) >= u16(v::b); v::my--)
            putbbm((v::mx - v::a) * 40 + 40, (v::my - v::b) * 30 + 30, v::puter[1] + v::puter[0][v::d * v::my + v::mx] * 600, 1);
}

void barcopy() {
    setfillstyle(1, 0);
    bar(0, 0, 639, 349);
    pagecopy(0, 0, 0, 0);
}

// ── 팔레트 ──
void colorl(i16 n, i16 percent, i16 pal) {
    auto level = [&](const i8* c, int i) {
        i16 r = i16(i16(c[pal * 16 + i] * percent) / 100);
        return u8(r < 64 ? r : 63);
    };
    for (int i = 0; i < n; i++) dacSet(u8(i), level(v::rc, i), level(v::gc, i), level(v::bc, i));
    v::pasen = percent;
}

// 지금 밝기에서 percent까지 step + 1씩 옮긴다
void colorp(i8 n, i16 percent, i16 pal, i16 step) {
    step++;
    int k = v::pasen;
    if (k > percent)
        for (; k >= percent; k -= step) colorl(n, i16(k), pal), delay(v::cordy);
    else
        for (; k <= percent; k += step) colorl(n, i16(k), pal), delay(v::cordy);
}

void colore() {
    v::rc[8] = v::gc[8] = v::bc[8] = 30;
    v::rc[10] = 10, v::gc[10] = 26, v::bc[10] = 10;
}

// 팔레트 1을 0번의 색으로 다시 짜서 화면을 한 계열로 물들인다
void colors_s(i8 mode) {
    constexpr u8 _ = 0xFF;  // 그대로 둔다
    static const u8 map[5][14] = {{},
                                  {5, 2, 3, 5, 5, 11, 3, 3, 2, 3, 11, 11, 5, 11},
                                  {4, _, _, 4, _, 12, 9, 9, 9, 9, _, 12, 12, 12},
                                  {1, 0, 8, 8, 8, 8, 0, 8, 0, 0, 1, 1, 8, 1},
                                  {11, 7, 5, 5, 5, 11, 7, 5, 7, 7, 11, 11, 5, 11}};
    if (mode == 0) return colorl(16, 100, 0);
    if (mode < 0 || mode > 4) return;
    for (i8* c : {v::rc, v::gc, v::bc})
        for (int i = 1; i <= 14; i++)
            if (u8 from = map[mode][i - 1]; from != _) c[16 + i] = c[from];
    v::gc[27] = v::gc[30];  // 모드 2에서 초록만 달라진다
    colorl(16, 100, 1);
}

// 두 페이지에 그림을 그리고 뒤의 배경을 save에 남긴다. again이면 먼저 지운다
void sp_imag(i16 x, i16 y, u8* img, u8* mask, u8* save, i8 flip, i8 again) {
    msetactivepage(v::page);
    if (again == 1) cputimage(x, y, save, 0);
    cgetimage(x, y, i16(rd16(img) + x), i16(img[2] + y), save);
    p_imag(x, y, img, mask, flip);
    setvisualpage(v::page);
    msetactivepage(1 - v::page);
    if (again == 1) cputimage(x, y, save, 0);
    p_imag(x, y, img, mask, 0);
    setvisualpage(1 - v::page);
}

// 인물의 얼굴 (LAN.0). 언제나 페이지 0에 그린다
void lanput(i16 x, i16 y, i16 who) {
    FP f = tcFopen("lan.0", "rb");
    tcFseek(f, i16(who * 0xAB2), 0);
    for (int r = 0; r < 68; r++) {
        u8 *d = vramAt(u16(x / 8 + y * 80 + r * 80)), row[10];
        for (int k = 0; k < 4; k++) {
            tcFread(row, 1, 10, f);
            for (int i = 0; i < 80; i++) d[i] = u8((d[i] & ~(1 << k)) | (row[i >> 3] >> (7 - (i & 7)) & 1) << k);
        }
    }
    tcFclose(f);
}
