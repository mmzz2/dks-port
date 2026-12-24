#include "cpu.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <unordered_map>

#include "../compat/dos.h"

Cpu cpu;
Mode gMode = Mode::Native;
std::string gOnly;
int gVerifyLimit = 40, gMismatches;

enum { AX, CX, DX, BX, SP, BP, SI, DI };
enum { ES, CS, SS, DS };

static std::vector<Hook> hooks;
static std::vector<int> hookAt(0x40000, -1);  // 이미지 안의 주소 -> 번호
static std::vector<int> calls, checked, bad;
static bool inNative;
bool gLogChecks;
u64 gVerifyFrom, gStateAt;
std::string gStateOut;
int gShard, gShards = 1;
static int depth;
static std::map<std::string, double> spent;  // 비교에 쓴 시간(안쪽 비교 포함)

void addHook(const Hook& h) {
    hookAt[h.seg * 16u + h.off] = int(hooks.size());
    hooks.push_back(h), calls.push_back(0), checked.push_back(0), bad.push_back(0);
}

void useNative(const std::string& name) {
    for (Hook& h : hooks)
        if (h.name == name) h.game = false;
}

// ── 메모리 ──
static u32 lin(u16 s, u16 o) { return (u32(s) << 4) + o; }
static u8 rb(u16 s, u16 o) {
    u32 a = lin(s, o);
    return a >> 16 == 0xA ? vgaRead(u16(a)) : M.mem[a];
}
static void wb(u16 s, u16 o, u8 v) {
    u32 a = lin(s, o);
    if (a >> 16 == 0xA) vgaWrite(u16(a), v);
    else M.mem[a] = v;
}
static u16 rw(u16 s, u16 o) { return u16(rb(s, o) | rb(s, u16(o + 1)) << 8); }
static void ww(u16 s, u16 o, u16 v) { wb(s, o, u8(v)), wb(s, u16(o + 1), u8(v >> 8)); }
static u8 fb() { return M.mem[lin(cpu.s[CS], cpu.ip++)]; }
static u16 fw() {
    u8 a = fb();
    return u16(a | fb() << 8);
}
static void push(u16 v) { cpu.r[SP] -= 2, ww(cpu.s[SS], cpu.r[SP], v); }
static u16 pop() {
    u16 v = rw(cpu.s[SS], cpu.r[SP]);
    return cpu.r[SP] += 2, v;
}
static u8 r8(int i) { return u8(cpu.r[i & 3] >> (i & 4 ? 8 : 0)); }
static void w8(int i, u8 v) {
    u16& x = cpu.r[i & 3];
    x = i & 4 ? u16((x & 0xFF) | v << 8) : u16((x & 0xFF00) | v);
}

// ── 플래그와 연산 ──
static void szp(u32 v, bool w) {
    cpu.zf = !(v & (w ? 0xFFFF : 0xFF)), cpu.sf = v >> (w ? 15 : 7) & 1;
    u8 b = u8(v);
    b ^= b >> 4, b ^= b >> 2, b ^= b >> 1, cpu.pf = !(b & 1);
}
static u16 alu(int op, u16 a, u16 b, bool w) {
    u32 m = w ? 0xFFFF : 0xFF, h = w ? 0x8000 : 0x80, v;
    a &= m, b &= m;
    switch (op) {
        case 0: case 2: {
            u32 c = op == 2 && cpu.cf;
            v = a + b + c, cpu.cf = v > m, cpu.of = (~(a ^ b) & (a ^ v) & h) != 0, cpu.af = ((a ^ b ^ v) & 16) != 0;
            break;
        }
        case 3: case 5: case 7: {
            u32 c = op == 3 && cpu.cf;
            v = u32(a) - b - c, cpu.cf = u32(a) < u32(b) + c, cpu.of = ((a ^ b) & (a ^ v) & h) != 0, cpu.af = ((a ^ b ^ v) & 16) != 0;
            break;
        }
        default:
            v = op == 1 ? a | b : op == 4 ? a & b : a ^ b;
            cpu.cf = cpu.of = cpu.af = false;
    }
    szp(v, w);
    return u16(v & m);
}
static u16 shift(int op, u16 a, int n, bool w) {
    int bits = w ? 16 : 8;
    u32 m = w ? 0xFFFF : 0xFF, h = w ? 0x8000 : 0x80, v = a & m;
    n &= 31;
    if (!n) return u16(v);
    for (int i = 0; i < n; i++) {
        u32 hi = v >> (bits - 1) & 1, lo = v & 1;
        switch (op) {
            case 0: v = (v << 1 | hi) & m, cpu.cf = hi; break;
            case 1: v = v >> 1 | lo << (bits - 1), cpu.cf = lo; break;
            case 2: v = (v << 1 | u32(cpu.cf)) & m, cpu.cf = hi; break;
            case 3: v = v >> 1 | u32(cpu.cf) << (bits - 1), cpu.cf = lo; break;
            case 7: v = v >> 1 | (v & h), cpu.cf = lo; break;
            case 5: v >>= 1, cpu.cf = lo; break;
            default: v = v << 1 & m, cpu.cf = hi;
        }
    }
    cpu.of = op & 1 ? ((v ^ v << 1) & h) != 0 : (v >> (bits - 1) & 1) != u32(cpu.cf);
    if (op >= 4) szp(v, w);
    return u16(v);
}

struct Ea {
    bool reg;
    int rm, x;
    u16 seg, off;
};
static int segOver;
static Ea ea() {
    u8 m = fb();
    Ea e{(m >> 6) == 3, m & 7, m >> 3 & 7, 0, 0};
    if (e.reg) return e;
    const u16* r = cpu.r;
    int mod = m >> 6, sg = DS;
    switch (e.rm) {
        case 0: e.off = r[BX] + r[SI]; break;
        case 1: e.off = r[BX] + r[DI]; break;
        case 2: e.off = r[BP] + r[SI], sg = SS; break;
        case 3: e.off = r[BP] + r[DI], sg = SS; break;
        case 4: e.off = r[SI]; break;
        case 5: e.off = r[DI]; break;
        case 6:
            if (mod) e.off = r[BP], sg = SS;
            else e.off = fw();
            break;
        case 7: e.off = r[BX];
    }
    if (mod == 1) e.off += u16(i8(fb()));
    if (mod == 2) e.off += fw();
    e.seg = cpu.s[segOver >= 0 ? segOver : sg];
    return e;
}
static u16 get(const Ea& e, bool w) { return e.reg ? (w ? cpu.r[e.rm] : r8(e.rm)) : w ? rw(e.seg, e.off) : rb(e.seg, e.off); }
static void put(const Ea& e, bool w, u16 v) {
    if (e.reg) w ? void(cpu.r[e.rm] = v) : w8(e.rm, u8(v));
    else w ? ww(e.seg, e.off, v) : wb(e.seg, e.off, u8(v));
}

// ── x87: Turbo C가 INT 34h~3Dh로 바꿔 둔 명령 가운데 게임이 쓰는 것 ──
static double& st(int i) { return cpu.st[(cpu.top + i) & 7]; }
static void fpush(double v) { cpu.top = (cpu.top - 1) & 7, st(0) = v; }
static double fpop() {
    double v = st(0);
    return cpu.top = (cpu.top + 1) & 7, v;
}
static double farith(int op, double a, double b) {
    switch (op) {
        case 0: return a + b;
        case 1: return a * b;
        case 4: return a - b;
        case 5: return b - a;
        case 6: return a / b;
        case 7: return b / a;
    }
    fatal("x87 연산 %d", op);
}
static void fpu(int esc) {
    Ea e = ea();
    u8* p = M.mem + lin(e.seg, e.off);
    auto load = [&](auto t) { return memcpy(&t, p, sizeof t), double(t); };
    if (e.reg && esc == 6) {
        static const int fix[8] = {0, 1, 2, 3, 5, 4, 7, 6};  // DE의 뺄셈과 나눗셈은 방향이 반대로 적힌다
        st(e.rm) = farith(fix[e.x], st(e.rm), st(0)), fpop();
    } else if (!e.reg && esc == 4) st(0) = farith(e.x, st(0), load(double()));
    else if (!e.reg && esc == 0) st(0) = farith(e.x, st(0), load(float()));
    else if (!e.reg && esc == 5 && e.x == 0) fpush(load(double()));
    else if (!e.reg && esc == 1 && e.x == 0) fpush(load(float()));
    else if (!e.reg && esc == 3 && e.x == 0) fpush(load(i32()));
    else if (!e.reg && esc == 7 && e.x == 0) fpush(load(i16()));
    else if (!e.reg && esc == 5 && (e.x == 2 || e.x == 3)) {
        double v = st(0);
        memcpy(p, &v, 8);
        if (e.x == 3) fpop();
    } else fatal("x87 명령 D%d /%d (%04x:%04x)", 8 + esc, e.x, cpu.s[CS] - LOAD_SEG, cpu.ip);
}

static void interrupt(int n) {
    if (n >= 0x34 && n <= 0x3B) return fpu(n - 0x34);
    if (n == 0x3D) return;
    if (n == 0x33) {
        i16 x = 0, y = 0, b = 0;
        switch (cpu.r[AX]) {
            case 0: cpu.r[AX] = mouseRead(x, y, b) ? 0xFFFF : 0; return;
            case 3: mouseRead(x, y, b), cpu.r[CX] = u16(x), cpu.r[DX] = u16(y), cpu.r[BX] = u16(b); return;
            case 4: gHost->mouseMove(i16(cpu.r[CX]), i16(cpu.r[DX])); return;
        }
        return;
    }
    if (n == 0x16 && cpu.r[AX] >> 8 == 3) return;  // 키 반복 속도 설정
    fatal("INT %02x AX=%04x (%04x:%04x)", n, cpu.r[AX], cpu.s[CS] - LOAD_SEG, cpu.ip);
}

static void run(u16 stopSp);

// ── 비교 ──
struct Snapshot {
    Machine m;
    Cpu c;
    std::vector<u8> save;
};
static std::vector<std::unique_ptr<Snapshot>> pool;
static std::unique_ptr<Snapshot> snap() {
    std::unique_ptr<Snapshot> s;
    if (pool.empty()) s = std::make_unique<Snapshot>();
    else s = std::move(pool.back()), pool.pop_back();
    memcpy(&s->m, &M, sizeof M), s->c = cpu, s->save = gFiles["LBR3"];
    return s;
}
static void restore(const Snapshot& s) { memcpy(&M, &s.m, sizeof M), cpu = s.c, gFiles["LBR3"] = s.save; }

static void report(const Hook& h, const Snapshot& a, const u8* args, bool retDiff, u32 r1, u32 r2) {
    fprintf(stderr, "불일치 %s(", h.name);
    for (int i = 0; i < 12; i++) fprintf(stderr, "%x%s", rd16(args + i * 2), i < 11 ? "," : ") t=");
    fprintf(stderr, "%llums\n", (unsigned long long)M.us / 1000);
    if (retDiff) fprintf(stderr, "  반환값 이식 %x 원본 %x\n", r1, r2);
    int n = 0;
    for (u32 i = 0; i < sizeof M.mem && n < 8; i++)
        if (i >> 16 != STACK_SEG >> 12 && a.m.mem[i] != M.mem[i]) {
            u32 d = i - (DATA_SEG << 4);
            n++;
            if (d < 0x3400) fprintf(stderr, "  DS:%04x 이식 %02x 원본 %02x\n", d, a.m.mem[i], M.mem[i]);
            else fprintf(stderr, "  %05x 이식 %02x 원본 %02x\n", i, a.m.mem[i], M.mem[i]);
        }
    int px = 0, x0 = 9999, x1 = -1, y0 = 9999, y1 = -1, pg = 0;
    for (u32 i = 0; i < sizeof M.vram; i++)
        if (a.m.vram[i] != M.vram[i]) {
            int o = i % PAGE_PIXELS, x = o % 640, y = o / 640;
            if (!px) fprintf(stderr, "  첫 픽셀 이식 %d 원본 %d\n", a.m.vram[i], M.vram[i]);
            px++, pg |= 1 << i / PAGE_PIXELS, x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        }
    if (px) fprintf(stderr, "  화면 %d픽셀, 페이지 비트 %d, (%d,%d)-(%d,%d)\n", px, pg, x0, y0, x1, y1);
    if (memcmp(a.m.dac, M.dac, sizeof M.dac)) fprintf(stderr, "  팔레트가 다름\n");
    if (a.m.us != M.us) fprintf(stderr, "  시간 이식 %llu 원본 %llu us\n", (unsigned long long)a.m.us, (unsigned long long)M.us);
    if (a.m.trace != M.trace) fprintf(stderr, "  지연·화면 전환·소리 순서가 다름\n");
    if (a.m.visiblePage != M.visiblePage || a.m.activePage != M.activePage) fprintf(stderr, "  페이지가 다름\n");
    if (a.m.inputPos != M.inputPos) fprintf(stderr, "  입력 소비가 다름\n");
}

// 원본의 _bigss는 가끔 파일을 닫지 않는다. 이식판은 닫으므로 열린 파일의 상태는 비교하지 않는다
static void ignoreFiles(Machine& a) {
    memcpy(a.mem + (FILE_SEG << 4), M.mem + (FILE_SEG << 4), 20 * 20);
    memcpy(a.mem + (DATA_SEG << 4) + 0x30AC, M.mem + (DATA_SEG << 4) + 0x30AC, 4);
    memcpy(a.mem + (DATA_SEG << 4) + 0x332E, M.mem + (DATA_SEG << 4) + 0x332E, 16);  // _colors가 int86에 넘기는 레지스터 값
}

static bool same(const Machine& a, const Machine& b) {
    const u32 s = STACK_SEG << 4;
    if (memcmp(a.mem, b.mem, s) || memcmp(a.mem + s + 0x10000, b.mem + s + 0x10000, sizeof a.mem - s - 0x10000)) return false;
    return !memcmp(a.vram, b.vram, sizeof a.vram) && !memcmp(a.dac, b.dac, sizeof a.dac) && a.us == b.us && a.trace == b.trace &&
           a.visiblePage == b.visiblePage && a.activePage == b.activePage && a.inputPos == b.inputPos && a.color == b.color &&
           a.fillColor == b.fillColor && a.fillStyle == b.fillStyle;
}

static void ret(const Hook& h, u32 v) {
    if (h.retBytes) cpu.r[AX] = u16(v);
    if (h.retBytes == 4) cpu.r[DX] = u16(v >> 16);
    cpu.ip = pop(), cpu.s[CS] = pop();
}

// 함수 첫머리에 왔을 때. 처리했으면 true
static bool enter(int id) {
    const Hook& h = hooks[id];
    const u8* args = M.mem + lin(cpu.s[SS], cpu.r[SP]) + 4;
    if (!h.game || gMode == Mode::Native) return ret(h, h.call(args)), true;
    if (!gStateOut.empty() && M.us >= gStateAt) {
        FILE* f = fopen(gStateOut.c_str(), "wb");
        if (!f || fwrite(&M, sizeof M, 1, f) != 1 || fwrite(&cpu, sizeof cpu, 1, f) != 1 || fclose(f)) fatal("상태를 저장할 수 없습니다");
        throw Quit();
    }
    if (M.us < gVerifyFrom) return false;
    calls[id]++;
    if (gMode == Mode::Original || (!gOnly.empty() && gOnly != h.name) || id % gShards != gShard) return false;
    int n = calls[id];
    if (n > gVerifyLimit && (n & (n - 1))) return false;
    checked[id]++;
    auto t0 = std::chrono::steady_clock::now();
    if (gLogChecks) fprintf(stderr, "%*s%s #%d t=%llu\n", depth * 2, "", h.name, n, (unsigned long long)M.us / 1000);
    depth++;
    auto before = snap();
    bool mute = gMute, native = inNative;
    gMute = inNative = true;
    Mode mode = gMode;
    gMode = Mode::Native;
    // 도중에 제한 시간이 되면 원본도 그때까지 돌려 화면과 입력 소비를 비교한다
    u32 r1 = 0;
    bool cut = false;
    try { r1 = h.call(args); } catch (Quit&) { cut = true; }
    gMode = mode, gMute = mute, inNative = native;
    auto after = snap();
    restore(*before);
    u16 sp = cpu.r[SP], ip = rd16(args - 4), cs = rd16(args - 2);
    if (cut) {
        try { run(u16(sp + 4)); } catch (Quit&) {
            const Machine& a = after->m;
            if (memcmp(a.vram, M.vram, sizeof M.vram) || a.us != M.us || a.trace != M.trace || a.inputPos != M.inputPos) {
                gMismatches++;
                if (bad[id]++ < 3) report(h, *after, before->m.mem + (args - M.mem), false, 0, 0);
            }
            throw;
        }
    } else run(u16(sp + 4));  // 원본 본문을 끝까지
    (void)ip, (void)cs;
    u32 r2 = cpu.r[AX] | (h.retBytes == 4 ? u32(cpu.r[DX]) << 16 : 0);
    bool retDiff = h.retBytes && r1 != r2;
    ignoreFiles(after->m);
    if (cut || retDiff || !same(after->m, M) || after->save != gFiles["LBR3"]) {
        gMismatches++;
        if (bad[id]++ < 3) report(h, *after, before->m.mem + (args - M.mem), retDiff, r1, r2);
    }
    pool.push_back(std::move(before)), pool.push_back(std::move(after));
    depth--;
    spent[h.name] += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    return true;
}

void reportCoverage() {
    int seen = 0, total = 0;
    std::string never;
    for (size_t i = 0; i < hooks.size(); i++) {
        if (!hooks[i].game || int(i) % gShards != gShard) continue;
        total++;
        if (checked[i]) seen++;
        else never += std::string(" ") + hooks[i].name;
        if (bad[i]) printf("불일치 %s: %d회 중 %d회\n", hooks[i].name, checked[i], bad[i]);
    }
    printf("비교한 함수 %d/%d, 불일치 %d회\n", seen, total, gMismatches);
    if (gLogChecks)
        for (auto& [name, sec] : spent)
            if (sec > 0.5) printf("시간 %s %.1f초\n", name.c_str(), sec);
    if (!never.empty()) printf("불리지 않음:%s\n", never.c_str());
}

static bool cond(int c) {
    bool v = false;
    switch (c >> 1) {
        case 0: v = cpu.of; break;
        case 1: v = cpu.cf; break;
        case 2: v = cpu.zf; break;
        case 3: v = cpu.cf || cpu.zf; break;
        case 4: v = cpu.sf; break;
        case 5: v = cpu.pf; break;
        case 6: v = cpu.sf != cpu.of; break;
        case 7: v = cpu.zf || cpu.sf != cpu.of; break;
    }
    return v != (c & 1);
}

static void stringOp(u8 op, int rep) {
    bool w = op & 1;
    u16 step = u16((w ? 2 : 1) * (cpu.df ? -1 : 1)), src = cpu.s[segOver >= 0 ? segOver : DS];
    u16 &si = cpu.r[SI], &di = cpu.r[DI];
    for (;;) {
        if (rep) {
            if (!cpu.r[CX]) break;
            cpu.r[CX]--;
        }
        switch (op & 0xFE) {
            case 0xA4: w ? ww(cpu.s[ES], di, rw(src, si)) : wb(cpu.s[ES], di, rb(src, si)), si += step, di += step; break;
            case 0xA6: alu(7, w ? rw(src, si) : rb(src, si), w ? rw(cpu.s[ES], di) : rb(cpu.s[ES], di), w), si += step, di += step; break;
            case 0xAA: w ? ww(cpu.s[ES], di, cpu.r[AX]) : wb(cpu.s[ES], di, u8(cpu.r[AX])), di += step; break;
            case 0xAC: w ? void(cpu.r[AX] = rw(src, si)) : w8(0, rb(src, si)), si += step; break;
            case 0xAE: alu(7, cpu.r[AX], w ? rw(cpu.s[ES], di) : rb(cpu.s[ES], di), w), di += step; break;
        }
        if (!rep) break;
        if (((op & 0xFE) == 0xA6 || (op & 0xFE) == 0xAE) && cpu.zf == (rep == 2)) break;
    }
}

std::map<u32, int> gCallCounts;  // 원본 코드가 부른 주소별 횟수 (--calls)
bool gCountCalls;

static bool maybeHook() {
    u32 a = lin(cpu.s[CS], cpu.ip) - LOAD_SEG * 16u;
    if (gCountCalls) gCallCounts[a]++;
    return a < hookAt.size() && hookAt[a] >= 0 && enter(hookAt[a]);
}

// SP가 stopSp로 돌아올 때까지(호출한 함수가 끝날 때까지) 실행
static void run(u16 stopSp) {
    u16* r = cpu.r;
    for (;;) {
        segOver = -1;
        int rep = 0;
        if (cpu.ip == 0x0B5E && cpu.s[CS] == 0x0B90 + LOAD_SEG) delay(100);  // _gameover의 끝. 원본은 여기서 영원히 맴돈다
        if (cpu.ip == 0x042A && cpu.s[CS] == 0x1C3B + LOAD_SEG) delay(100);  // _endlove의 끝도 그렇다
        static u64 since, steps;
        if (M.us != since) since = M.us, steps = 0;
        else if (++steps > 50'000'000) fatal("원본이 끝나지 않는 반복에 빠짐 (%04x:%04x)", cpu.s[CS] - LOAD_SEG, cpu.ip);
        u8 op;
        for (;;) {
            op = fb();
            if (op == 0x26 || op == 0x2E || op == 0x36 || op == 0x3E) segOver = op >> 3 & 3;
            else if (op == 0xF3) rep = 1;
            else if (op == 0xF2) rep = 2;
            else break;
        }
        bool w = op & 1;
        if (op < 0x40 && (op & 7) < 6) {
            int k = op >> 3;
            if ((op & 7) < 4) {
                Ea e = ea();
                u16 a = get(e, w), b = w ? r[e.x] : r8(e.x);
                if (op & 2) {
                    u16 v = alu(k, b, a, w);
                    if (k != 7) w ? void(r[e.x] = v) : w8(e.x, u8(v));
                } else {
                    u16 v = alu(k, a, b, w);
                    if (k != 7) put(e, w, v);
                }
            } else {
                u16 b = w ? fw() : fb(), v = alu(k, r[AX], b, w);
                if (k != 7) w ? void(r[AX] = v) : w8(0, u8(v));
            }
            continue;
        }
        if (op >= 0x40 && op < 0x50) {
            bool c = cpu.cf;
            r[op & 7] = alu(op < 0x48 ? 0 : 5, r[op & 7], 1, true), cpu.cf = c;
            continue;
        }
        if (op >= 0x50 && op < 0x58) { push(r[op & 7]); continue; }
        if (op >= 0x58 && op < 0x60) { u16 v = pop(); r[op & 7] = v; continue; }
        if (op >= 0x70 && op < 0x80) {
            i8 d = i8(fb());
            if (cond(op & 15)) cpu.ip += u16(d);
            continue;
        }
        if (op >= 0x91 && op < 0x98) { std::swap(r[AX], r[op & 7]); continue; }
        if (op >= 0xB0 && op < 0xB8) { w8(op & 7, fb()); continue; }
        if (op >= 0xB8 && op < 0xC0) { r[op & 7] = fw(); continue; }
        switch (op) {
            case 0x06: case 0x0E: case 0x16: case 0x1E: push(cpu.s[op >> 3]); break;
            case 0x07: case 0x17: case 0x1F: cpu.s[op >> 3] = pop(); break;
            case 0x60: { u16 sp = r[SP]; for (int i = 0; i < 8; i++) push(i == 4 ? sp : r[i]); break; }
            case 0x61: for (int i = 7; i >= 0; i--) { u16 v = pop(); if (i != 4) r[i] = v; } break;
            case 0x68: push(fw()); break;
            case 0x6A: push(u16(i8(fb()))); break;
            case 0x69: case 0x6B: {
                Ea e = ea();
                i32 v = i32(i16(get(e, true))) * (op == 0x69 ? i16(fw()) : i8(fb()));
                r[e.x] = u16(v), cpu.cf = cpu.of = v != i16(v);
                break;
            }
            case 0x80: case 0x81: case 0x83: {
                Ea e = ea();
                u16 a = get(e, w), b = op == 0x81 ? fw() : op == 0x83 ? u16(i8(fb())) : fb(), v = alu(e.x, a, b, w);
                if (e.x != 7) put(e, w, v);
                break;
            }
            case 0x84: case 0x85: { Ea e = ea(); alu(4, get(e, w), w ? r[e.x] : r8(e.x), w); break; }
            case 0x86: case 0x87: {
                Ea e = ea();
                u16 a = get(e, w), b = w ? r[e.x] : r8(e.x);
                put(e, w, b), w ? void(r[e.x] = a) : w8(e.x, u8(a));
                break;
            }
            case 0x88: case 0x89: { Ea e = ea(); put(e, w, w ? r[e.x] : r8(e.x)); break; }
            case 0x8A: case 0x8B: { Ea e = ea(); u16 v = get(e, w); w ? void(r[e.x] = v) : w8(e.x, u8(v)); break; }
            case 0x8C: { Ea e = ea(); put(e, true, cpu.s[e.x & 3]); break; }
            case 0x8D: { Ea e = ea(); r[e.x] = e.off; break; }
            case 0x8E: { Ea e = ea(); cpu.s[e.x & 3] = get(e, true); break; }
            case 0x8F: { Ea e = ea(); put(e, true, pop()); break; }
            case 0x90: case 0x9B: case 0xFA: case 0xFB: break;
            case 0x98: r[AX] = u16(i8(r[AX])); break;
            case 0x99: r[DX] = r[AX] & 0x8000 ? 0xFFFF : 0; break;
            case 0x9A: {
                u16 o = fw(), sg = fw();
                push(cpu.s[CS]), push(cpu.ip), cpu.ip = o, cpu.s[CS] = sg;
                if (maybeHook() && r[SP] == stopSp) return;
                break;
            }
            case 0x9C: push(u16(int(cpu.cf) + 2 | cpu.pf << 2 | cpu.af << 4 | cpu.zf << 6 | cpu.sf << 7 | cpu.df << 10 | cpu.of << 11)); break;
            case 0x9D: { u16 f = pop(); cpu.cf = f & 1, cpu.pf = f >> 2 & 1, cpu.af = f >> 4 & 1, cpu.zf = f >> 6 & 1, cpu.sf = f >> 7 & 1, cpu.df = f >> 10 & 1, cpu.of = f >> 11 & 1; break; }
            case 0x9E: { u8 f = u8(r[AX] >> 8); cpu.cf = f & 1, cpu.pf = f >> 2 & 1, cpu.af = f >> 4 & 1, cpu.zf = f >> 6 & 1, cpu.sf = f >> 7; break; }
            case 0xA0: w8(0, rb(cpu.s[segOver >= 0 ? segOver : DS], fw())); break;
            case 0xA1: r[AX] = rw(cpu.s[segOver >= 0 ? segOver : DS], fw()); break;
            case 0xA2: wb(cpu.s[segOver >= 0 ? segOver : DS], fw(), u8(r[AX])); break;
            case 0xA3: ww(cpu.s[segOver >= 0 ? segOver : DS], fw(), r[AX]); break;
            case 0xA8: alu(4, r[AX], fb(), false); break;
            case 0xA9: alu(4, r[AX], fw(), true); break;
            case 0xA4: case 0xA5: case 0xA6: case 0xA7: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE: case 0xAF: stringOp(op, rep); break;
            case 0xC0: case 0xC1: { Ea e = ea(); u16 a = get(e, w); put(e, w, shift(e.x, a, fb(), w)); break; }
            case 0xD0: case 0xD1: { Ea e = ea(); put(e, w, shift(e.x, get(e, w), 1, w)); break; }
            case 0xD2: case 0xD3: { Ea e = ea(); put(e, w, shift(e.x, get(e, w), r[CX] & 0xFF, w)); break; }
            case 0xC2: case 0xC3: case 0xCA: case 0xCB: {
                u16 n = op & 1 ? 0 : fw();
                cpu.ip = pop();
                if (op & 8) cpu.s[CS] = pop();
                r[SP] += n;
                if (u16(r[SP] - n) == stopSp) return;
                break;
            }
            case 0xC4: case 0xC5: { Ea e = ea(); u16 o = rw(e.seg, e.off), sg = rw(e.seg, u16(e.off + 2)); r[e.x] = o, cpu.s[op == 0xC4 ? ES : DS] = sg; break; }
            case 0xC6: case 0xC7: { Ea e = ea(); put(e, w, w ? fw() : fb()); break; }
            case 0xC8: {
                u16 n = fw();
                if (fb()) fatal("중첩 ENTER");
                push(r[BP]), r[BP] = r[SP], r[SP] -= n;
                break;
            }
            case 0xC9: r[SP] = r[BP], r[BP] = pop(); break;
            case 0xCD: interrupt(fb()); break;
            case 0xE0: case 0xE1: case 0xE2: { i8 d = i8(fb()); if (--r[CX] && (op == 0xE2 || cpu.zf == (op == 0xE1))) cpu.ip += u16(d); break; }
            case 0xE3: { i8 d = i8(fb()); if (!r[CX]) cpu.ip += u16(d); break; }
            case 0xE4: w8(0, portIn(fb())); break;
            case 0xE6: portOut(fb(), u8(r[AX])); break;
            case 0xEC: w8(0, portIn(r[DX])); break;
            case 0xEE: portOut(r[DX], u8(r[AX])); break;
            case 0xEF: portOut(r[DX], u8(r[AX])), portOut(u16(r[DX] + 1), u8(r[AX] >> 8)); break;
            case 0xE8: {
                u16 d = fw();
                push(cpu.ip), cpu.ip += d;
                if (maybeHook() && r[SP] == stopSp) return;
                break;
            }
            case 0xE9: { u16 d = fw(); cpu.ip += d; break; }
            case 0xEA: { u16 o = fw(), sg = fw(); cpu.ip = o, cpu.s[CS] = sg; break; }
            case 0xEB: { i8 d = i8(fb()); cpu.ip += u16(d); break; }
            case 0xF5: cpu.cf = !cpu.cf; break;
            case 0xF8: cpu.cf = false; break;
            case 0xF9: cpu.cf = true; break;
            case 0xFC: cpu.df = false; break;
            case 0xFD: cpu.df = true; break;
            case 0xF6: case 0xF7: {
                Ea e = ea();
                u16 a = get(e, w);
                switch (e.x) {
                    case 0: case 1: alu(4, a, w ? fw() : fb(), w); break;
                    case 2: put(e, w, u16(~a)); break;
                    case 3: put(e, w, alu(5, 0, a, w)); break;
                    case 4: case 5: {
                        bool sg = e.x == 5;
                        if (w) {
                            u32 v = sg ? u32(i32(i16(r[AX])) * i16(a)) : u32(r[AX]) * a;
                            r[AX] = u16(v), r[DX] = u16(v >> 16);
                            cpu.cf = cpu.of = sg ? i32(v) != i16(v) : r[DX] != 0;
                        } else {
                            u16 v = sg ? u16(i8(r[AX]) * i8(a)) : u16((r[AX] & 0xFF) * a);
                            r[AX] = v, cpu.cf = cpu.of = sg ? i16(v) != i8(v) : v > 0xFF;
                        }
                        break;
                    }
                    default: {
                        if (!a) fatal("0으로 나눔 (%04x:%04x)", cpu.s[CS] - LOAD_SEG, cpu.ip);
                        bool sg = e.x == 7;
                        if (w) {
                            u32 n = u32(r[DX]) << 16 | r[AX];
                            if (sg) r[AX] = u16(i32(n) / i16(a)), r[DX] = u16(i32(n) % i16(a));
                            else r[AX] = u16(n / a), r[DX] = u16(n % a);
                        } else {
                            u16 n = r[AX];
                            if (sg) r[AX] = u16(u8(i16(n) / i8(a)) | u8(i16(n) % i8(a)) << 8);
                            else r[AX] = u16(u8(n / a) | u8(n % a) << 8);
                        }
                    }
                }
                break;
            }
            case 0xFE: case 0xFF: {
                Ea e = ea();
                u16 a = get(e, w);
                if (e.x < 2) {
                    bool c = cpu.cf;
                    put(e, w, alu(e.x ? 5 : 0, a, 1, w)), cpu.cf = c;
                } else if (e.x == 6) push(a);
                else if (e.x == 2 || e.x == 4) {
                    if (e.x == 2) push(cpu.ip);
                    cpu.ip = a;
                    if (e.x == 2 && maybeHook() && r[SP] == stopSp) return;
                } else {
                    u16 sg = rw(e.seg, u16(e.off + 2));
                    if (e.x == 3) push(cpu.s[CS]), push(cpu.ip);
                    cpu.ip = a, cpu.s[CS] = sg;
                    if (e.x == 3 && maybeHook() && r[SP] == stopSp) return;
                }
                break;
            }
            default: fatal("모르는 명령 %02x (%04x:%04x)", op, cpu.s[CS] - LOAD_SEG, u16(cpu.ip - 1));
        }
    }
}

static u32 callOriginal(u16 seg, u16 off, const u16* words, int n, bool hooked) {
    Cpu saved = cpu;
    if (!cpu.s[SS]) cpu.s[SS] = STACK_SEG, cpu.r[SP] = 0xFFF0;
    cpu.s[DS] = cpu.s[ES] = DATA_SEG;
    for (int i = n - 1; i >= 0; i--) push(words[i]);
    u16 stop = cpu.r[SP];
    push(0xFFFF), push(0xFFFF);
    cpu.s[CS] = u16(seg + LOAD_SEG), cpu.ip = off;
    if (!hooked || !maybeHook()) run(stop);
    u32 v = cpu.r[AX] | u32(cpu.r[DX]) << 16;
    cpu = saved;
    return v;
}

u32 runOriginal(u16 seg, u16 off, const u16* words, int n) { return callOriginal(seg, off, words, n, true); }
// 일부만 옮긴 함수가 나머지를 원본에 맡길 때 다시 자기에게 돌아오지 않도록 첫머리의 연결을 건너뛴다
u32 runUnported(u16 seg, u16 off, const u16* words, int n) { return callOriginal(seg, off, words, n, false); }

void loadState(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f || fread(&M, sizeof M, 1, f) != 1 || fread(&cpu, sizeof cpu, 1, f) != 1 || fgetc(f) != EOF) fatal("상태를 읽을 수 없습니다: %s", path.c_str());
    fclose(f);
}
void resumeOriginal(const std::string& path) {
    loadState(path);
    if (!maybeHook()) run(0xFFF0);
}

// ── 라이브러리 연결 ──
static FP l_malloc(u16 n) { return tcMalloc(n); }
static i16 l_printf(const char* f) { fprintf(stderr, "[printf] %s\n", f); return 0; }
static void l_delay(u16 ms) { delay(ms); }
static u32 l_biostime(i16, i32) { return biosTicks(); }
static u32 l_time(u32* p) { u32 t = tcTime(); if (p != reinterpret_cast<u32*>(M.mem)) *p = t; return t; }
static i16 l_kbhit() { return kbhit() ? -1 : 0; }
static i16 l_bioskey(i16) { return i16(biosKey()); }
static i16 l_getch() { return i16(biosKey() & 0xFF); }
static i32 l_filelength(i16 fd) { return tcFilelength(FP(FILE_SEG, u16(fd * 20))); }
static void l_nop() {}
static i16 l_zero() { return 0; }
static void l_exit(i16) { throw Quit(); }
static void l_getimage(i16 l, i16 t, i16 r, i16 b, u8* p) { getimage(l, t, r, b, p); }
static u16 l_fread(FP dst, u16 size, u16 n, FP f) {  // 화면에 바로 읽어 들이는 곳이 있다
    if (dst.seg != 0xA000) return tcFread(dst, size, n, f);
    std::vector<u8> b(u32(size) * n);
    u16 got = tcFread(b.data(), size, n, f);
    for (u32 i = 0; i < u32(got) * size; i++) vgaWrite(u16(dst.off + i), b[i]);
    return got;
}
static i16 l_close(i16) { return 0; }
static void l_sin() { double v; memcpy(&v, M.mem + lin(cpu.s[SS], cpu.r[SP]) + 4, 8), fpush(sin(v)); }
static void l_cos() { double v; memcpy(&v, M.mem + lin(cpu.s[SS], cpu.r[SP]) + 4, 8), fpush(cos(v)); }
static i32 l_ftol() { return i32(fpop()); }
static i16 l_int86(i16 n, u16* in, u16* out) {
    if (n == 0x21 && in[0] >> 8 == 0x0C) keyFlush();
    else if (n == 0x10 && in[0] == 0x1010) dacSet(u8(in[1]), u8(in[3] >> 8), u8(in[2] >> 8), u8(in[2]));
    else fatal("int86 %x ax=%x", n, in[0]);
    memmove(out, in, 14);
    return i16(in[0]);
}

void addLibraryHooks() {
    auto L = [](u16 s, u16 o, const char* n, u32 (*f)(const u8*), int r) { addHook({s, o, n, f, false, r}); };
#define LIB(s, o, fn) L(s, o, #fn, hook::Wrap<&fn>::call, hook::Wrap<&fn>::ret)
    LIB(0x3616, 2, l_malloc); LIB(0x3660, 0x224, tcFopen); LIB(0x36fe, 9, tcFclose); LIB(0x3718, 0x10c, l_fread);
    LIB(0x373f, 5, tcFwrite); LIB(0x36ac, 0x52, tcFseek); LIB(0x38af, 7, tcGetw); LIB(0x38de, 0xa, tcPutw);
    LIB(0x36c1, 0xd3, tcFgetc); LIB(0x36c1, 0xed, tcFgetc); LIB(0x37b6, 7, tcFputc); LIB(0x37b6, 0x26, tcFputc);
    LIB(0x370b, 9, l_close); LIB(0x386a, 8, l_filelength); LIB(0x37b4, 3, l_printf); LIB(0x389a, 2, l_delay); LIB(0x39ac, 0xf, l_biostime);
    LIB(0x3930, 0x4b, l_time); LIB(0x38cf, 0xd, l_kbhit); LIB(0x39ae, 3, l_bioskey); LIB(0x3887, 9, l_getch);
    LIB(0x360f, 0x10, l_exit); LIB(0x3925, 0, l_nop); LIB(0x3925, 0x2c, l_nop); LIB(0x38c2, 0xc, l_int86);
    LIB(0x3560, 7, l_cos); LIB(0x35de, 0xc, l_sin); LIB(0, 0x1ac1, l_ftol);
    // BGI
    LIB(0x38c0, 8, l_zero); LIB(0, 0x2451, l_nop); LIB(0, 0x2eae, l_nop); LIB(0, 0x2921, l_nop); LIB(0, 0x3115, l_nop);
    LIB(0, 0x29c5, cleardevice); LIB(0, 0x3477, setvisualpage); LIB(0, 0x349a, setactivepage); LIB(0, 0x2cd9, setfillstyle);
    LIB(0, 0x382a, setcolor); LIB(0, 0x3702, bar); LIB(0, 0x369f, line); LIB(0, 0x3b14, putpixel); LIB(0, 0x39f8, outtextxy); LIB(0, 0x3983, floodfill);
    LIB(0, 0x3794, fillellipse); LIB(0, 0x3b34, l_getimage); LIB(0, 0x2fe4, putimage); LIB(0, 0x2fb3, imagesize);
    // 소리
    LIB(0x30ea, 0x57, l_zero); LIB(0x30ea, 0xe8, l_nop); LIB(0x3155, 0x1ba, l_nop); LIB(0x3155, 0x217, l_nop);
    LIB(0x3155, 0x1ff, playsong); LIB(0x3155, 0x213, stopsong); LIB(0x3155, 0x22e, setvolume); LIB(0x30ea, 0xcd, stopvoice);
    addHook({0x30ea, 0xa5, "playvoice", [](const u8* p) -> u32 { p += 2; playvoice(hook::take<const u8*>(p)); return 0; }, false, 2});
}
