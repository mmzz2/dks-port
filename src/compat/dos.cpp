#include "dos.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

Machine M;
std::map<std::string, std::vector<u8>> gFiles;
Host* gHost;
bool gMute, gTraceOn;

void fatal(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char text[512];
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    throw Fatal{text};
}

// 비교용 해시. 지연과 페이지 전환 때는 그 순간 보이는 화면도 섞어, 중간 화면까지 비교한다
void traceEvent(u32 kind, u32 a, u32 b) {
    if (!gTraceOn) return;
    auto mix = [](u64 v) { M.trace = (M.trace ^ v) * 0x9E3779B97F4A7C15ull, M.trace ^= M.trace >> 29; };
    mix(u64(kind) << 56 | u64(a) << 24 | b);
    if (kind > 2) return;
    const u8* p = M.vram + (M.visiblePage & 1) * PAGE_PIXELS;
    for (int i = 0; i < SCREEN_W * SCREEN_H; i += 8) {
        u64 v;
        memcpy(&v, p + i, 8);
        mix(v);
    }
}

static std::string upper(std::string s) {
    for (char& c : s) c = char(toupper(u8(c)));
    return s;
}

bool loadGame(const std::string& dir, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(fs::u8path(dir), ec)) {
        if (!e.is_regular_file()) continue;
        std::ifstream in(e.path(), std::ios::binary);
        gFiles[upper(e.path().filename().u8string())].assign(std::istreambuf_iterator<char>(in), {});
    }
    auto it = gFiles.find("DKS.EXE");
    if (ec || it == gFiles.end()) return error = "원본 폴더에 DKS.EXE가 없습니다: " + dir, false;
    const auto& x = it->second;
    if (x.size() < 0x4400 + 249830 || x[0] != 'M' || x[1] != 'Z') return error = "지원하지 않는 DKS.EXE입니다", false;
    memset(&M, 0, sizeof M);
    u32 head = rd16(&x[8]) * 16u, size = (rd16(&x[4]) - 1) * 512u + rd16(&x[2]) - head;
    u8* image = M.mem + LOAD_SEG * 16;
    memcpy(image, &x[head], size);
    for (u32 i = 0, n = rd16(&x[6]), t = rd16(&x[24]); i < n; i++, t += 4) {
        u8* p = image + rd16(&x[t + 2]) * 16 + rd16(&x[t]);
        u16 v = u16(rd16(p) + LOAD_SEG);
        memcpy(p, &v, 2);
    }
    if (memcmp(&ds<char>(0x292), "ssf.0", 6)) return error = "지원하지 않는 판본의 DKS.EXE입니다", false;
    M.heapTop = HEAP_SEG;
    M.startTime = 757382400;
    M.seq[2] = 15, M.gc[8] = 0xFF;
    M.color = 15, M.fillColor = 15, M.fillStyle = 1;
    return true;
}

// ── 메모리와 파일 ──
FP tcMalloc(u16 size) {
    u16 paras = u16((size + 8 + 15) >> 4), seg = M.heapTop;
    if (seg + paras > HEAP_END) fatal("메모리 부족 (%u바이트)", size);
    M.heapTop += paras;
    return {seg, 8};
}

static FileState* file(FP f) { return f.seg == FILE_SEG && f.off < 400 && M.files[f.off / 20].open ? &M.files[f.off / 20] : nullptr; }

FP tcFopen(const char* name, const char* mode) {
    std::string key = upper(name);
    bool write = strpbrk(mode, "wa+") != nullptr;
    auto it = gFiles.find(key);
    if (it == gFiles.end()) {
        if (!write) return {};
        it = gFiles.emplace(key, std::vector<u8>()).first;
    }
    if (mode[0] == 'w') it->second.clear();
    for (int i = 0; i < 20; i++) {
        if (M.files[i].open) continue;
        FileState& s = M.files[i];
        snprintf(s.name, sizeof s.name, "%s", key.c_str());
        s.pos = mode[0] == 'a' ? u32(it->second.size()) : 0, s.open = true, s.write = write;
        FP f{FILE_SEG, u16(i * 20)};
        memset(f.p(), 0, 20);  // level이 0이면 getc/putc 매크로가 항상 함수를 부른다
        f.p()[4] = u8(i);
        return f;
    }
    return {};
}

void tcFclose(FP f) {
    auto* s = file(f);
    if (!s) return;
    s->open = false;
    if (s->write && !gMute) gHost->fileWritten(s->name);
}

u16 tcFread(u8* dst, u16 size, u16 n, FP f) {
    auto* s = file(f);
    if (!s || !size) return 0;
    auto& d = gFiles[s->name];
    u32 want = u32(size) * n, have = s->pos < d.size() ? u32(d.size()) - s->pos : 0, k = std::min(want, have);
    if (k) memcpy(dst, &d[s->pos], k);
    s->pos += k;
    return u16(k / size);
}

u16 tcFwrite(const u8* src, u16 size, u16 n, FP f) {
    auto* s = file(f);
    if (!s) return 0;
    auto& d = gFiles[s->name];
    u32 k = u32(size) * n;
    if (d.size() < s->pos + k) d.resize(s->pos + k);
    if (k) memcpy(&d[s->pos], src, k);
    s->pos += k;
    return n;
}

void tcFseek(FP f, i32 pos, i16 whence) {
    if (auto* s = file(f)) s->pos = u32(pos + (whence == 1 ? i32(s->pos) : whence == 2 ? i32(gFiles[s->name].size()) : 0));
}

i32 tcFilelength(FP f) {
    auto* s = file(f);
    return s ? i32(gFiles[s->name].size()) : -1;
}

i16 tcFgetc(FP f) {
    u8 c;
    memset(f.p(), 0, 2);
    return tcFread(&c, 1, 1, f) ? c : -1;
}

i16 tcFputc(i16 c, FP f) {
    u8 b = u8(c);
    memset(f.p(), 0, 2);
    return tcFwrite(&b, 1, 1, f) ? b : -1;
}

i16 tcGetw(FP f) {
    u8 b[2];
    return tcFread(b, 1, 2, f) == 2 ? i16(rd16(b)) : -1;
}

void tcPutw(i16 v, FP f) { tcFwrite(reinterpret_cast<u8*>(&v), 2, 1, f); }

// ── 시간, 난수, 입력 ──
void delay(u16 ms) {
    traceEvent(1, ms);
    M.us += ms * 1000u;
    gHost->wait(ms);
}

u32 biosTicks() {
    gHost->poll();
    return u32(M.us * 182065 / 10000000000ull);
}

u32 tcTime() { return M.startTime + u32(M.us / 1000000); }

void tcSrand(u16 seed) { ds<u32>(0x23A8) = seed; }  // 원본 rand의 상태 변수
i16 tcRand() {
    u32& s = ds<u32>(0x23A8);
    s = s * 0x015A4E35u + 1;
    return i16(s >> 16 & 0x7FFF);
}

bool kbhit() {
    gHost->poll();
    return gHost->keyReady();
}

u16 biosKey() {
    while (!gHost->keyReady()) gHost->poll();
    return gHost->keyGet();
}

void keyFlush() { gHost->keyFlush(); }

bool mouseRead(i16& x, i16& y, i16& b) {
    gHost->poll();
    return gHost->mouse(x, y, b);
}

// ── VGA ──
u8* vramAt(u16 addr) { return M.vram + addr * 8u; }

static u8 plane(const u8* p, int k) {
    u8 v = 0;
    for (int i = 0; i < 8; i++) v = u8(v << 1 | (p[i] >> k & 1));
    return v;
}

u8 vgaRead(u16 addr) {
    const u8* p = vramAt(addr);
    for (int k = 0; k < 4; k++) M.latch[k] = plane(p, k);
    if (!(M.gc[5] & 8)) return M.latch[M.gc[4] & 3];
    u8 r = 0xFF;  // 읽기 모드 1: 색 비교
    for (int k = 0; k < 4; k++)
        if (M.gc[7] >> k & 1) r &= u8(~(M.latch[k] ^ (M.gc[2] >> k & 1 ? 0xFF : 0)));
    return r;
}

void vgaWrite(u16 addr, u8 v) {
    u8* p = vramAt(addr);
    int mode = M.gc[5] & 3, rot = M.gc[3] & 7, fn = M.gc[3] >> 3 & 3;
    u8 mask = mode == 1 ? 0xFF : M.gc[8], r = u8(v >> rot | v << (8 - rot));
    for (int k = 0; k < 4; k++) {
        if (!(M.seq[2] >> k & 1)) continue;
        u8 l = M.latch[k], d = l;
        if (mode != 1) {
            if (mode == 0) d = M.gc[1] >> k & 1 ? (M.gc[0] >> k & 1 ? 0xFF : 0) : r;
            if (mode == 2) d = v >> k & 1 ? 0xFF : 0;
            if (mode == 3) d = M.gc[0] >> k & 1 ? 0xFF : 0, mask = u8(M.gc[8] & r);
            d = fn == 1 ? d & l : fn == 2 ? d | l : fn == 3 ? d ^ l : d;
            d = u8((d & mask) | (l & ~mask));
        }
        for (int i = 0; i < 8; i++) p[i] = u8((p[i] & ~(1 << k)) | (d >> (7 - i) & 1) << k);
    }
}

void portOut(u16 port, u8 v) {
    switch (port) {
        case 0x3C4: M.seqIndex = v & 7; break;
        case 0x3C5: M.seq[M.seqIndex] = v; break;
        case 0x3CE: M.gcIndex = v & 15; break;
        case 0x3CF: M.gc[M.gcIndex] = v; break;
        case 0x3D4: M.crtcIndex = v & 31; break;
        case 0x3D5: M.crtc[M.crtcIndex] = v; break;
        case 0x3C8: M.dacIndex = v, M.dacChannel = 0; break;
        case 0x3C9:
            M.dac[M.dacIndex][M.dacChannel] = v & 63;
            if (++M.dacChannel == 3) M.dacChannel = 0, M.dacIndex++;
            break;
    }
}

u8 portIn(u16 port) {
    switch (port) {
        case 0x3C5: return M.seq[M.seqIndex];
        case 0x3CF: return M.gc[M.gcIndex];
        case 0x3D5: return M.crtc[M.crtcIndex];
        case 0x3DA: gHost->poll(); return u8(M.us / 7000 & 1 ? 9 : 0);
    }
    return 0xFF;
}

void dacSet(u8 i, u8 r, u8 g, u8 b) { M.dac[i][0] = r & 63, M.dac[i][1] = g & 63, M.dac[i][2] = b & 63; }

// ── BGI ──
static u8* row(int y) { return M.vram + (M.activePage & 1) * PAGE_PIXELS + y * SCREEN_W; }

void setactivepage(i16 page) { M.activePage = page; }

void setvisualpage(i16 page) {
    M.visiblePage = page;
    traceEvent(2, u16(page));
    if (!gMute) gHost->pageShown();
}

void cleardevice() { memset(row(0), 0, SCREEN_W * SCREEN_H); }
void setfillstyle(i16 style, i16 color) { M.fillStyle = u8(style), M.fillColor = color & 15; }
void setcolor(i16 color) { M.color = color & 15; }

void bar(i16 l, i16 t, i16 r, i16 b) {
    if (l > r) std::swap(l, r);
    if (t > b) std::swap(t, b);
    int x0 = std::max<int>(l, 0), x1 = std::min<int>(r, SCREEN_W - 1);
    if (x0 > x1) return;
    for (int y = std::max<int>(t, 0); y <= std::min<int>(b, SCREEN_H - 1); y++)
        memset(row(y) + x0, M.fillStyle ? M.fillColor : 0, size_t(x1 - x0 + 1));
}

void line(i16 x1, i16 y1, i16 x2, i16 y2) {
    if (x1 != x2 && y1 != y2) fatal("기울어진 선은 원본에서 쓰지 않는다");
    if (x1 > x2) std::swap(x1, x2);
    if (y1 > y2) std::swap(y1, y2);
    for (int y = std::max<int>(y1, 0); y <= std::min<int>(y2, SCREEN_H - 1); y++)
        for (int x = std::max<int>(x1, 0); x <= std::min<int>(x2, SCREEN_W - 1); x++) row(y)[x] = M.color;
}

// 원본은 SANS.CHR을 찾지 못해 비디오 롬의 8×8 글꼴로 쓴다. 쓰이는 글자는 숫자뿐이다.
// 모양은 DOSBox-X 녹화와 같다 (0 안에 빗금이 있는 롬도 있다)
void outtextxy(i16 x, i16 y, const char* s) {
    static const u8 digits[10][8] = {{0x7C, 0xC6, 0xC6, 0xC6, 0xC6, 0xC6, 0x7C, 0}, {0x30, 0x70, 0x30, 0x30, 0x30, 0x30, 0xFC, 0},
                                     {0x78, 0xCC, 0x0C, 0x38, 0x60, 0xCC, 0xFC, 0}, {0x78, 0xCC, 0x0C, 0x38, 0x0C, 0xCC, 0x78, 0},
                                     {0x1C, 0x3C, 0x6C, 0xCC, 0xFE, 0x0C, 0x1E, 0}, {0xFC, 0xC0, 0xF8, 0x0C, 0x0C, 0xCC, 0x78, 0},
                                     {0x38, 0x60, 0xC0, 0xF8, 0xCC, 0xCC, 0x78, 0}, {0xFC, 0xCC, 0x0C, 0x18, 0x30, 0x30, 0x30, 0},
                                     {0x78, 0xCC, 0xCC, 0x78, 0xCC, 0xCC, 0x78, 0}, {0x78, 0xCC, 0xCC, 0x7C, 0x0C, 0x18, 0x70, 0}};
    for (; *s; s++, x += 8)
        for (int r = 0; r < 8; r++)
            for (int b = 0; b < 8; b++)
                if (*s >= '0' && *s <= '9' && digits[*s - '0'][r] >> (7 - b) & 1) putpixel(i16(x + b), i16(y + r), M.color);
}

void putpixel(i16 x, i16 y, i16 color) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) row(y)[x] = color & 15;
}

void floodfill(i16 x, i16 y, i16 border) {
    std::vector<std::pair<int, int>> todo{{x, y}};
    std::vector<bool> seen(SCREEN_W * SCREEN_H);
    while (!todo.empty()) {
        auto [px, py] = todo.back();
        todo.pop_back();
        if (px < 0 || py < 0 || px >= SCREEN_W || py >= SCREEN_H || seen[py * SCREEN_W + px] || row(py)[px] == border) continue;
        seen[py * SCREEN_W + px] = true;
        row(py)[px] = M.fillStyle ? M.fillColor : 0;
        todo.insert(todo.end(), {{px + 1, py}, {px - 1, py}, {px, py + 1}, {px, py - 1}});
    }
}

// 게임이 쓰는 두 크기(그림자)만 있으면 된다. 원본 BGI를 실행해 얻은 모양이다 (tools/re/bgi.py)
void fillellipse(i16 cx, i16 cy, i16 rx, i16 ry) {
    static const u8 big[] = {24, 23, 22, 18, 11}, small[] = {15, 14, 9};  // 가운데 줄부터의 반너비
    const u8* half = rx == 24 && ry == 4 ? big : rx == 16 && ry == 2 ? small : nullptr;
    if (!half) fatal("fillellipse(%d, %d)", rx, ry);
    for (int dy = -ry; dy <= ry; dy++)
        for (int x = -half[abs(dy)]; x <= half[abs(dy)]; x++) putpixel(i16(cx + x), i16(cy + dy), M.fillStyle ? M.fillColor : 0);
}

u16 imagesize(i16 l, i16 t, i16 r, i16 b) { return u16((abs(r - l) + 8) / 8 * 4 * (abs(b - t) + 1) + 6); }

void getimage(i16 l, i16 t, i16 r, i16 b, u8* d) {
    u16 w = u16(r - l), h = u16(b - t);
    memcpy(d, &w, 2), memcpy(d + 2, &h, 2), d += 4;
    int bytes = (w + 8) / 8;
    for (int y = 0; y <= h; y++)
        for (int k = 3; k >= 0; k--)
            for (int i = 0; i < bytes; i++) {
                u8 v = 0;
                for (int x = 0; x < 8; x++) {
                    int px = l + i * 8 + x, py = t + y;
                    bool in = i * 8 + x <= w && px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H;
                    v = u8(v << 1 | (in ? row(py)[px] >> k & 1 : 0));
                }
                *d++ = v;
            }
}

void putimage(i16 x, i16 y, const u8* s, i16 op) {
    u16 w = rd16(s), h = rd16(s + 2);
    s += 4;
    // 오른쪽이나 위, 왼쪽으로 벗어나면 통째로 그리지 않고, 아래로 넘치는 줄만 자른다 (원본 라이브러리와 같음)
    if (x < 0 || y < 0 || u16(x + w) > SCREEN_W - 1 || y > SCREEN_H - 1) return;
    int bytes = (w + 8) / 8, rows = std::min<int>(h, SCREEN_H - 1 - y);
    for (int j = 0; j <= rows; j++, s += bytes * 4) {
        u8* d = row(y + j) + x;
        for (int i = 0; i <= w; i++) {
            int b = i >> 3, sh = 7 - (i & 7);
            u8 v = u8((s[b] >> sh & 1) << 3 | (s[b + bytes] >> sh & 1) << 2 | (s[b + bytes * 2] >> sh & 1) << 1 |
                      (s[b + bytes * 3] >> sh & 1));
            switch (op) {
                case XOR_PUT: d[i] ^= v; break;
                case OR_PUT: d[i] |= v; break;
                case AND_PUT: d[i] &= v; break;
                case NOT_PUT: d[i] = ~v & 15; break;
                default: d[i] = v;
            }
        }
    }
}

// ── 소리 ──
void playsong(i16 loops, const u8* cmf) {
    traceEvent(3, u16(loops), rd16(cmf + 4));
    if (!gMute) gHost->song(cmf, loops);
}
void stopsong() {
    traceEvent(4, 0);
    if (!gMute) gHost->songStop();
}
void setvolume(i16 v) {
    traceEvent(5, u16(v));
    if (!gMute) gHost->songVolume(v);
}
void playvoice(const u8* voc) {
    traceEvent(6, voc[26], rd16(voc + 27));
    if (!gMute) gHost->voice(voc);
}
void stopvoice() {
    traceEvent(7, 0);
    if (!gMute) gHost->voiceStop();
}
