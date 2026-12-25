#include "game.h"

// ── 커서 ──
static void cursor() {
    getimage(v::x, v::y, v::x + 30, v::y + 21, v::bak[1]);
    p_imag(v::x, v::y, v::puter[6], v::puter[6] + 0x166, 0);
}

// 마우스와 방향키로 커서를 옮긴다
Waiting gWaiting;

void a_men() {
    if (v::mouins) v::mok = mous();
    if (!kbhit()) return;
    v::key = biosKey();
    if (v::key == 0x4800) v::y -= 20;
    else if (v::key == 0x5000) v::y += 20;
    else if (v::key == 0x4B00) v::x -= 16;
    else if (v::key == 0x4D00) v::x += 16;
    get();
    if (v::mouins) samuxy(v::x, v::y);
}

void moput() {
    v::px = v::x, v::py = v::y;
    a_men();
    if (v::x > 0x243 || v::y > 0x140) {  // 부호 없는 비교라 왼쪽 밖으로 나가도 오른쪽 끝으로 간다
        if (v::x > 0x243) v::x = 0x244;
        if (v::y > 0x140) v::y = 0x140;
        if (v::mouins) samuxy(v::x, v::y);
    }
    if (v::px != v::x || v::py != v::y) putimage(v::px, v::py, v::bak[1], COPY_PUT), cursor();
}

void moput_1() {
    if (v::mouins) samuxy(v::x, v::y);
    cursor();
}

static void cursorOff() {
    putimage(v::x, v::y, v::bak[1], COPY_PUT);
    v::mok = 0, v::key = 0;
    v::x = 320, v::y = 180;
}

// 20픽셀 간격의 줄 가운데 하나를 고른다. 고른 줄은 1부터, 취소는 0(must면 취소할 수 없다).
// 둘째 묶음(x2 > 0)의 줄은 base2부터 센다
i16 yasno(i16 x, i16 y, i16 rows, i16 w, i16 must, i16 x2, i16 y2, i16 rows2, i16 w2, i16 base2) {
    const WaitFor waiting({Waiting::List, x, y, rows, w, x2, y2, rows2, w2});
    i16 r = -1;
    v::x = x, v::y = y - 10;
    v::mok = 0, v::key = 0;
    moput_1();
    auto hit = [](u16 x, u16 y, i16 w, int row) {
        u16 top = u16(row * 20 + y);
        return x <= v::x && top <= v::y && v::x < u16(x + w) && v::y < u16(top + 20) && (v::mok == 1 || v::key == v::keyss);
    };
    while (r < 0) {
        moput();
        if ((v::mok == 2 || v::key == v::nokey) && !must) {
            v::key = 0, v::mok = 0;
            r = 0;
            break;
        }
        for (int i = 0; i < rows; i++)
            if (hit(x, y, w, i)) {
                r = i16(i + 1);
                break;
            }
        if (x2 > 0)
            for (int i = 0; i < rows2; i++)
                if (hit(x2, y2, w2, i)) {
                    r = i16(i + base2);
                    break;
                }
    }
    cursorOff();
    opsd(800);
    return r;
}

// PC 스피커 소리. 원본은 123일 때만 소리를 내는데 아무도 그렇게 부르지 않는다
void opsd(i16 n) {
    if (n == 123) delay(100);
}

void keyspeed() {}  // 키 반복 속도를 최대로 하는 BIOS 호출

// 원본은 컴퓨터 속도를 재서 연출 지연을 정한다. 이식판은 충분히 빠른 컴퓨터에서 나오는 값으로 고정한다
void speedtest() {
    v::mdaly = 2, v::cordy = 7, v::movdy = 0, v::sdly = 1;
}

// 숫자를 그림 글자로 찍는다. fixed면 앞자리의 0도 자리를 차지한다
void ss123(i16 x, i16 y, u16 num, i8 fixed, i8 color, i8 digits, i8 shadow) {
    u16 d[5] = {u16(num / 10000), u16(num / 1000 % 10), u16(num / 100 % 10), u16(num / 10 % 10), u16(num % 10)};
    bool started = false;
    setfillstyle(1, 0);
    for (int i = 4 - digits; i < 5; i++) {
        if (started || d[i] || i == 4) {
            FP glyph = v::ssf(u16(d[i] * 0x20 + 0x224A));
            if (shadow < 2) bar(x, y, x + 15, y + 20);
            u16 rows[15];
            for (int r = 0; r < 15; r++) rows[r] = u16(~(glyph[2 + r * 2] << 8 | glyph[3 + r * 2]));
            gHost->glyph(14 + d[i], x, y, rows, false);  // 글꼴의 숫자는 14번부터다
            if (shadow == 2) putmark(x + 1, y, glyph, 0);
            putmark(x, y, glyph, color);
            gHost->glyph(14 + d[i], x, y, rows, true);
            started = true;
            if (fixed == 0) x += 16;
        }
        if (fixed == 1) x += 16;
    }
}

// ── 시작 화면 ──
void hwpmak() {
    v::key = 0, v::mok = 0;
    barcopy();
    colorp(16, 0, 1, 2);
    bigcomi(0x68, v::bigptr0);
    const u8* logo = v::bigptr0;
    putimage(320 - i16(rd16(logo)) / 2, 175 - i16(rd16(logo + 2)) / 2, logo, COPY_PUT);
    colorp(16, 100, 1, 0);
    dlkey(50);
    colorp(16, 0, 1, 0);
    barcopy();
    v::mok = 0, v::key = 0;
}

// 제목 화면. 두 겹의 배경이 서로 반대로 돌고 말 탄 기사가 달린다. 아무 키나 누르거나 50장이 지나면 끝
void mfknew() {
    const int left = 0x68, top = 0x11, at = left / 8 + top * 80;
    hwpmak();
    int in0 = 0, in2 = 0;
    for (int i = 0; i < 17; i++) {
        if (i == 0) bigcomi(0, v::bigptr1);
        else if (i < 5) {
            i16 size = bigcomi(i, v::bigptr0 + in0);
            v::puter[i - 1] = v::bigptr0 + in0;
            in0 += size;
        } else {
            i16 size = bigcomi(i, v::bigptr2 + in2);
            (i < 13 ? v::ftr[i - 5] : v::mkfr[i - 13]) = v::bigptr2 + in2;
            in2 += size;
        }
    }
    bigcomi(0x4A, v::bigptr4);
    putmark(0x100, 0x122, v::bigptr4, 14);
    soundput(7, 1, 70);
    setvisualpage(0);
    v::mok = 0, v::key = 0;
    int upper = 0, upperN = 54, upper2 = 54, upper2N = 1;  // 위쪽 그림: 시작 열과 너비 두 토막
    int lower = 79, lowerN = 1, lower2N = 79, dim = 0;
    i8 page = 1;
    const FP sky = v::bigptr1, ground = v::bigptr1 + 320;
    for (int n = 0; n != 50; n++) {
        msetactivepage(page);
        spmove(sky, i16(upper), i16(upperN), at, 152, page);
        spmove(sky, i16(upper2), i16(upper2N), i16(at + upperN), 152, page);
        putmark(left, top, v::puter[0], 0);
        putmark(left + 160, top, v::puter[1], 0);
        putmark(left + 320, top, v::puter[2], 0);
        putmark(left, top + 117, v::puter[3], 0);
        spmove(ground, i16(lower), i16(lowerN), 0x38E0, 101, page);
        spmove(ground, 0, i16(lower2N), i16(0x38E0 + lowerN), 101, page);
        p_imag(left + 308, top + 250, v::mkfr[2], v::mkfr[3], 0);
        int k = n % 2 * 2 + 4;
        p_imag(left + 308, top + 200, v::ftr[k], v::ftr[k + 1], 0);
        if (n == 0) colorp(16, 100, 1, 1), putmark(0x100, 0x122, v::bigptr4, 14);
        setvisualpage(page);
        delay(v::movdy + 20);
        if (v::mouins) v::mok = mous();
        if (kbhit()) v::migi = v::key = biosKey();
        if (v::mok || v::key) break;
        upper++, upper2++;
        if (upper + 53 >= 79) {
            upperN--, upper2N++, upper2 = 0;
            if (upper >= 79) upper = 0, upperN = 54, upper2N = 1;
        }
        if (upper2 >= 80) upper2 = 0;
        lower--, lowerN++, lower2N--;
        if (lower < 0) lower = 79, lowerN = 1, lower2N = 79;
        if (dim < 2) {  // 색 1~7의 초록과 파랑을 오르내린다
            for (int i = 1; i < 8; i++) v::gc[16 + i] += dim ? 1 : -1, v::bc[16 + i] += dim ? 1 : -1;
            colorl(16, 100, 1);
        }
        if (v::gc[17] == 5) dim = 1;
        if (v::bc[23] == 0x44) dim = 0;
        page = i8(1 - page);
    }
    colorp(16, 0, 1, 1);
    msetactivepage(1);
    cleardevice();
    stopsong();
    msetactivepage(0);
    setvisualpage(0);
}

// 설명서의 색을 묻는 화면. 세 번 고르게 하지만 이 실행 파일은 답을 보지 않고 항상 통과시킨다
i16 mimacheck() {
    static const u8 spots[6] = {0x22, 0x05, 0x41, 0x2E, 0x68, 0x05}, colors[6] = {3, 6, 9, 1, 11, 14};
    barcopy();
    v::mok = 0, v::key = 0;
    int at = 0;
    for (int i = 0; i < 2; i++) {
        i16 size = bigcomi(0x48 + i, v::bigptr4 + at);
        v::ftr[i] = v::bigptr4 + at;
        at += size;
    }
    putmark(150, 40, v::ftr[1], 5);
    putimage(200, 170, v::ftr[0], COPY_PUT);
    txtput(0x1D5, 112, 90, 5, 1);
    txtput(0x17A, 176, 270, 3, 1);
    for (int i = 0; i < 6; i++) setfillstyle(1, colors[i]), bar(400, i * 20 + 140, 460, i * 20 + 160);
    for (int i = 0; i < 3; i++) {
        tcSrand(u16(tcTime()));
        i16 page = tcRand() % 99;
        i16 answer = saveload(page, 4);
        openbd(0);
        setfillstyle(1, 0);
        bar(192, 90, 224, 110);
        bar(245, 130, 285, 160);
        ss123(176, 90, page / 3 + 1, 1, 11, 2, 1);
        fimg(0, 245, 130, 3);
        colorp(16, 100, 0, 2);
        yasno(400, 140, 6, 60, 1, 0, 0, 0, 0, 0);
        talkpops(245, 100, 1, 0, v::bak[0], 1200);
        setfillstyle(1, colors[answer]);
        floodfill(spots[i * 2] + 200, spots[i * 2 + 1] + 170, 12);
        colorp(16, 0, 0, 2);
    }
    barcopy();
    return 1;
}

void hajiman() {
    v::key = 0, v::mok = 0;
    covdlm(0x56);
    for (int i = 0; i < 10; i++) {
        delay(600);
        setvisualpage(1);
        delay(600);
        setvisualpage(0);
        if (v::mouins) v::mok = mous();
        if (kbhit()) v::key = biosKey();
        if (v::mok || v::key) break;
    }
    colorp(16, 0, 1, 2);
    v::mok = 0, v::key = 0;
}

// 저장이 있으면 처음부터(1)인지 이어하기(2)인지 묻는다. 없으면 -1
i16 newgamecheck() {
    get();
    barcopy();
    i16 r = saveload(0, 2);
    if (r != -1) {
        txtput(2, 280, 260, 11, 1);
        txtput(3, 280, 280, 12, 1);
        colorp(16, 100, 0, 2);
        r = yasno(280, 260, 2, 80, 1, 0, 0, 0, 0, 0);
        if (r == 2) saveloadwin(1, 40, 50, 1);
        colorp(16, 0, 0, 2);
    }
    return r;
}

// ── 저장과 불러오기 ──
struct Field {
    u16 at, size, count;
};
static const Field saved[] = {{0x910, 2, 130}, {0xC2A, 1, 100}, {0xD06, 1, 40}, {0xD5E, 1, 90}, {0xB4C, 1, 100},
                              {0x404, 1, 20}, {0x716, 1, 256}, {0x308C, 2, 15}, {0x8B8, 1, 10}, {0xDBA, 2, 4},
                              {0x905, 1, 5}, {0x38E, 1, 2}, {0x512, 2, 256}};

// 앱이 꺼질 때를 위한 저장. 원본의 저장과 같은 값을 따로 담는다
template <class F>
static void eachSaved(F f) {
    f(&v::daitay, 1), f(&v::daitaybk, 1), f(&v::mes, 1);
    for (u16 at : {0x384, 0x386, 0xC28, 0x90C, 0x31FC, 0x3280}) f(&ds<u8>(at), 2);  // mdaly, sdaly, moneys, gofaxy, keyss, nokey
    for (const Field& s : saved) f(&ds<u8>(s.at), s.size * s.count);
}
static u32 checksum(const u8* p, size_t n) {
    u32 h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}
std::vector<u8> stateSave() {
    const u16 cell = u16(v::b * v::d + v::a + v::d * 5 + 7);
    std::vector<u8> d = {'D', 'K', 'S', '1', u8(cell), u8(cell >> 8)};
    eachSaved([&](const void* p, int n) { d.insert(d.end(), static_cast<const u8*>(p), static_cast<const u8*>(p) + n); });
    const u32 h = checksum(d.data(), d.size());
    for (int i = 0; i < 4; i++) d.push_back(u8(h >> i * 8));
    return d;
}
bool stateLoad(const std::vector<u8>& d) {
    size_t size = 10;
    eachSaved([&](void*, int n) { size += size_t(n); });
    if (d.size() != size || memcmp(d.data(), "DKS1", 4)) return false;
    const u32 h = checksum(d.data(), size - 4);
    for (int i = 0; i < 4; i++)
        if (d[size - 4 + i] != u8(h >> i * 8)) return false;
    const u8* p = d.data() + 6;
    eachSaved([&](void* to, int n) { memcpy(to, p, size_t(n)), p += n; });
    v::aa = i16(rd16(&d[4]));
    ds<u8>(0x731) = 2;  // 불러오기(saveload)도 그렇게 한다
    return true;
}

std::vector<u8> blankSaves(std::vector<u8> d) {
    std::fill(d.begin(), d.begin() + std::min<size_t>(d.size(), 7510), u8(0));  // 그 뒤는 힌트와 암호표다
    return d;
}

// LBR3. mode 0 저장, 1 불러오기, 2 저장 칸 목록(비었으면 -1), 3 다음에 할 일을 일러 주는 말, 4 암호 문제, 5 인물 그림 여섯
i16 saveload(i16 slot, i16 mode) {
    FP f = tcFopen("lbr3", "rb+");
    if (mode == 0) {
        tcFseek(f, i16(slot * 2), 0);
        tcFputc(v::daitay, f), tcFputc(v::progress, f);
        tcFseek(f, i16(slot * 1500 + 10), 0);
        tcFputc(v::daitay, f), tcFputc(v::daitaybk, f), tcFputc(v::mes, f);
        for (i16 w : {v::mdaly, v::moneys, v::gofaxy, v::aa, i16(v::keyss), i16(v::nokey)}) tcPutw(w, f);
        for (const Field& s : saved) tcFwrite(&ds<u8>(s.at), s.size, s.count, f);
        tcPutw(v::mdaly, f), tcPutw(v::sdaly, f);
    } else if (mode == 1) {
        tcFseek(f, i16(slot * 1500 + 10), 0);
        v::daitay = u8(tcFgetc(f)), v::daitaybk = u8(tcFgetc(f)), v::mes = u8(tcFgetc(f));
        v::mdaly = tcGetw(f), v::moneys = tcGetw(f), v::gofaxy = tcGetw(f), v::aa = tcGetw(f);
        v::keyss = u16(tcGetw(f)), v::nokey = u16(tcGetw(f));
        for (const Field& s : saved) tcFread(&ds<u8>(s.at), s.size, s.count, f);
        v::mdaly = tcGetw(f), v::sdaly = tcGetw(f);
        ds<u8>(0x731) = 2;
    } else if (mode == 2) {
        tcFread(v::saves, 1, 10, f);
        int i = 0;
        while (i < 5 && !v::saves[i * 2 + 1]) i++;
        if (i == 5) slot = -1;
    } else if (mode == 3) {
        i16 hint[17] = {};
        tcFseek(f, slot * 32 + 7510, 0);
        tcFread(reinterpret_cast<u8*>(hint), 2, 16, f);
        tcFclose(f);
        opentxt(1, 2);
        for (int i = 0; i < 16 && hint[i]; i += 2) {
            if (i == 0 || hint[i - 2] != hint[i]) window_p(80, 79, 160, 146), lanput(80, 80, hint[i] - 1);
            speak_w(48, 180, 0, 0, hint[i + 1], 12, 2);
            dlkey(30);
            pagemove(0x294F, 0x294F, 150, 1, 80);
        }
        pagecopy(0, 0, 0, 1);
        opentxt(1, 0);
        return slot;
    } else if (mode == 4) {
        tcFseek(f, i16(slot * 4 + 0x2396), 0);
        v::sexs_p[0] = tcGetw(f);
        slot = tcGetw(f);
    } else if (mode == 5) {
        tcFseek(f, i16(slot * 12 + 0x2526), 0);
        tcFread(reinterpret_cast<u8*>(v::sexs_p), 2, 6, f);
    }
    tcFclose(f);
    return slot;
}

// 제목 줄에 적는 묶음 번호의 자리. x는 창 안의 왼쪽
static i16 bankX(i16 x, int i) { return i16(x + 136 + i * 24); }

// load 1 불러오기, 0 저장. 마쳤으면 -1, 그만두면 1
i16 saveloadwin(i16 load, i16 x, i16 y, i16 must) {
    int banks = 1;
    const int before = gHost->bank(-1, banks);  // 원본에는 다섯 칸 한 묶음뿐이다
    if (saveload(0, 2) == -1 && load == 1 && banks == 1) {
        speak_w(400, 200, 0, 0, 0x1D0, 11, 1);
        delay(800);
        return 1;
    }
    const FP save = v::bak[0] + 0x2124;
    i16 slot;
again:
    window_p(x - 16, y - 30, x + 248, y + 200);
    txtput(0x1AD - load, x, y - 20, i8(4 - load), 0);
    for (int i = 0, now = gHost->bank(-1, banks); banks > 1 && i < banks; i++) putglyphs({i16(15 + i)}, bankX(x, i), y - 20, i == now ? 14 : 8);
    for (int i = 0; i < 5; i++) {
        i16 top = i16(i * 40 + y);
        if (!v::saves[i * 2 + 1]) {
            txtput(0x1CF, x + 136, top + 10, 5, 1);
            continue;
        }
        txtput(i16(i + 0x1B3), x, top + 10, i8(load + 11), 1);
        fimg(v::saves[i * 2] * 8, x + 80, top + 5, 2);
        txtput(0x1CE, x + 136, top + 10, 5, 1);
        ss123(x + 184, top + 10, u16(i8(v::saves[i * 2 + 1])), 1, 11, 2, 1);
    }
    for (;;) {
        slot = saveloadspop(x + 80, y + 10, load, must);
        if (slot < -1) {  // 다른 묶음
            gHost->bank(-2 - slot, banks);
            saveload(0, 2);
            goto again;
        }
        if (slot == -1 && must != 1) {
            gHost->bank(before, banks);
            pagecopy(0, 0, 0, 1);
            return 1;
        }
        i16 top = i16(slot * 40 + y - 20);
        talkpop(x + 80, top, 2 - load, 0, save);
        i16 r = checkyasno(500, 200);
        if (r == 1 && must != 1) break;
        if (r == 2 || r == 0) talkpop(x + 80, top, 0, 3, save), pagemove(0x2F15, 0x2F15, 80, 1, 14);
        if (r == 1) break;
    }
    i16 keep = v::aa;
    if (load == 0) v::aa = v::xy;
    saveload(slot, load);
    if (load == 0) {
        speak_w(460, 180, 0, 0, 0x1C3, 11, 2);
        delay(800);
        v::aa = keep;
    } else v::mok = 10;
    pagecopy(0, 0, 0, 1);
    return -1;
}

// 저장 다섯 칸 가운데 하나를 고른다. 취소는 -1, 묶음 n으로 바꾸려면 -2 - n
i16 saveloadspop(i16 x, i16 y, i16 load, i16 must) {
    const WaitFor waiting({Waiting::List, x, y, 5});  // 너비 0: 방향키 한 번에 한 칸(40픽셀)씩
    v::x = x, v::y = y;
    i16 slot = 0;
    int banks = 1;
    const int bank = gHost->bank(-1, banks);
    // 제목 줄의 번호를 눌렀으면 그 묶음
    auto turned = [&](int px, int py) {
        for (int i = 0; i < banks; i++)
            if (py >= y - 40 && py < y - 10 && px >= bankX(x - 80, i) - 4 && px < bankX(x - 80, i) + 20) return i;
        return bank;
    };
    v::mok = 0, v::key = 0;
    moput_1();
    while (load >= 0) {
        v::px = v::x, v::py = v::y;
        a_men();
        if (banks > 1) {
            int to = bank;
            if (v::key == 0x4B00) to = (bank + banks - 1) % banks;
            else if (v::key == 0x4D00) to = (bank + 1) % banks;
            else if (v::mok == 1 && int(v::y) < y - 10) to = turned(v::x, v::y), v::mok = 0;
            if (to != bank) {
                v::x = v::px, v::y = v::py;
                cursorOff();
                return i16(-2 - to);
            }
        }
        v::x = v::px;
        if (v::y > v::py && slot < 4) v::y = v::py + 40, slot++;
        else if (v::y < v::py && slot > 0) v::y = v::py - 40, slot--;
        else v::y = v::py;
        if (i16 tx, ty; gHost->tap(tx, ty)) {  // 누른 칸으로 가고, 이미 거기면 고른다
            if (const int to = turned(tx, ty); to != bank) {
                v::x = v::px, v::y = v::py;
                cursorOff();
                return i16(-2 - to);
            }
            if (ty >= y - 10 && ty < y + 190) {
                const i16 to = i16((ty - y + 10) / 40);
                if (to == slot) v::mok = 1;
                slot = to, v::y = u16(y + to * 40);
            }
        }
        if (v::mouins) samuxy(v::x, v::y);
        if (v::py != v::y) putimage(v::px, v::py, v::bak[1], COPY_PUT), cursor();
        if ((v::mok == 2 || v::key == v::nokey) && must != 1) {
            slot = -1;
            break;
        }
        if ((v::mok == 1 || v::key == v::keyss) && (load == 0 || (load == 1 && v::saves[slot * 2 + 1]))) break;
    }
    cursorOff();
    return slot;
}

i16 checkyasno(i16 x, i16 y) {
    speak_w(x, y, 0, 0, 0x1B0, 14, 2);
    return yasno(x, y, 2, 32, 0, 0, 0, 0, 0, 0);
}

// 전투 편성: 적 여섯과 그다음 바이트(배경)
i16 ftpopsexe(i16 n) {
    FP f = tcFopen("lbr1", "rb");
    tcFseek(f, i16(n * 8), 0);
    tcFread(v::gol, 7, 1, f);
    i16 last = tcFgetc(f);
    tcFclose(f);
    return last;
}
