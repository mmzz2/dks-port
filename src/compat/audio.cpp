#include "audio.h"

#include <algorithm>

#include "ymfm_opl.h"

// 드라이버 세그먼트 안의 주소
enum {
    DRIVER = 0x3155,       // 세그먼트
    VOLUME = 0x8D0,
    CH_PATCH = 0x8F3,      // 채널 → 음색 주소
    PATCHES = 0x913,       // 11바이트씩
    PATCHES_INIT = 0xE93,
    OPERATORS = 0xF43,     // 칸 → 오퍼레이터 두 개
    BD_INIT = 0xF55, BD = 0xF56, FREQ = 0xF57,
    NOTE_FREQ = 0xF59,
    DRUM_BIT = 0x1059,     // 음 - 35 → 0xBD의 비트
    DRUM_PATCH = 0x106E, DRUM_REGS = 0x10AF,
    SLOTS = 0x10E8,        // 울리는 음 << 8 | 채널. 0이면 비었다
    LEVEL_CMF = 0x10FA, LEVEL_DRUM = 0x111A, LEVEL = 0x113A, LOUDNESS = 0x115A,
    RHYTHM = 0x119A,       // 0x80 = CMF, 1 = 타악기 모드
    DRUM_KEY = 0x119B,
    DRIVER_SIZE = 0x16A0,
};
constexpr u32 TIMER_US = 3434;  // 8253에 0x1000을 넣은 주기

struct Audio::Chip {
    ymfm::ymfm_interface host;
    ymfm::ym3812 opl{host};
};

Audio::Audio() : chip(new Chip) {
    const u8* p = M.mem + (LOAD_SEG + DRIVER) * 16;
    s.assign(p, p + DRIVER_SIZE);
    chip->opl.reset();
    s[RHYTHM] = 0, s[BD_INIT] = 0xE0;
    reg(0x01, 0x20), reg(0xBD, 0), reg(0x08, 0);
    for (int i = 0; i < 9; i++) reg(0xA0 + i, 0), reg(0xB0 + i, 0);
    rhythm();
}
Audio::~Audio() = default;

void Audio::reg(int r, int v) {
    if (log) log->push_back(u16(r << 8 | (v & 255)));
    chip->opl.write_address(u8(r)), chip->opl.write_data(u8(v));
}

// ── 드라이버 ──
void Audio::rhythm() {
    s[BD] = s[BD_INIT];
    reg(0xBD, 0), reg(0x08, 0);
    if (!(s[BD_INIT] & 0x20) || (s[RHYTHM] & 0x80)) return;
    for (int i = 0; i < 5; i++) drumPatch(i, 0x1078 + i * 11);
    for (int i = 0; i < 3; i++) reg(0xA6 + i, 0x57);
    reg(0xB6, 9), reg(0xB7, 5), reg(0xB8, 9);
}

void Audio::drumPatch(int drum, int patch) {
    setw(DRUM_PATCH + drum * 2, u16(patch));
    const int regs = DRUM_REGS + drum * 11;
    for (int i = 0; i < 10; i++)
        if (s[regs + i]) reg(s[regs + i], s[patch + i]);
    reg(s[regs + 10], drum ? s[patch + 10] | 1 : s[patch + 10]);
}

void Audio::program(int ch, int patch) {
    patch = PATCHES + patch * 11;
    if ((s[RHYTHM] & 1) && ch >= 11) drumPatch(ch - 11, patch);
    else setw(CH_PATCH + ch * 2, u16(patch));
}

void Audio::release(int slot, int key) { reg(0xB0 + slot, s[NOTE_FREQ + 1 + key * 2] & 0x1F); }

void Audio::channelOff(int ch) {
    for (int i = 0; i < 6; i++)
        if (s[SLOTS + i * 2] == ch) {
            int key = s[SLOTS + i * 2 + 1];
            setw(SLOTS + i * 2, 0);
            release(i, key);
        }
}

void Audio::control(int ch, int kind, int value) {
    if (kind >= 0x7B && kind <= 0x7F) {
        channelOff(ch);
        if (ch != 15) return;
        std::copy_n(&s[PATCHES_INIT], 0xB0, &s[PATCHES]);
        s[BD_INIT] = 0xE0;
        reg(0xBD, 0);
        s[RHYTHM] = 0;
    } else if (kind == 0x40) {
        if (!value) channelOff(ch);
    } else if (kind == 0x67) {
        if (value != 0x7F) s[RHYTHM] = u8(value | 0x80);
        s[BD_INIT] = value & 1 ? 0xE0 : 0xC0;
        rhythm();
    }
}

void Audio::note(int ch, int key, int velocity) {
    const int volume = ((s[VOLUME] + 1) * velocity * 2 & 0xFFFF) >> 8;
    if (!(s[RHYTHM] & 0x80)) {
        if (ch == 9) return drum(key, volume);
        if (ch > 9) return;
    } else if ((s[RHYTHM] & 1) && ch >= 11) {
        setw(FREQ, w(NOTE_FREQ + key * 2));
        return drum(s[DRUM_KEY + ch - 11], volume);
    }
    const u16 id = u16(key << 8 | ch);
    const int slots = s[BD_INIT] & 0x20 ? 6 : 9;
    auto find = [&](u16 v) {
        for (int i = 0; i < slots; i++)
            if (w(SLOTS + i * 2) == v) return i;
        return -1;
    };
    int slot = find(id);
    if (slot >= 0) setw(SLOTS + slot * 2, 0), release(slot, key);
    if (!volume) return;
    slot = find(0);
    if (slot < 0) return;  // 자리가 없으면 음을 버린다
    setw(SLOTS + slot * 2, id);
    const u16 freq = w(NOTE_FREQ + key * 2);
    setw(FREQ, freq);
    const int mod = s[OPERATORS + slot * 2], car = s[OPERATORS + slot * 2 + 1];
    const u8* p = &s[w(CH_PATCH + ch * 2)];
    reg(0x20 + mod, p[0]), reg(0x20 + car, p[1]);
    reg(0x40 + mod, p[2]);
    const int level = s[LOUDNESS + ((p[3] & 63) ^ 63)] * volume >> 8;
    reg(0x40 + car, s[(s[RHYTHM] & 0x80 ? LEVEL_CMF : LEVEL) + level] | (p[3] & 0xC0));
    static const int bases[3] = {0x60, 0x80, 0xE0};
    for (int i = 0; i < 3; i++) reg(bases[i] + mod, p[4 + i * 2]), reg(bases[i] + car, p[5 + i * 2]);
    reg(0xC0 + slot, p[10]);
    reg(0xA0 + slot, freq & 0xFF);
    reg(0xB0 + slot, freq >> 8 | 0x20);
}

void Audio::drum(int key, int volume) {
    if (key < 0x23 || key >= 0x37) return;
    const u8 bit = s[DRUM_BIT + key - 0x23];
    if (!bit) return;
    if (!volume || (s[BD] & bit)) s[BD] &= u8(~bit), reg(0xBD, s[BD]);
    if (!volume) return;
    s[BD] |= bit;
    static const struct { u8 bit, level, freq; int drum; } drums[] = {{0x10, 0x53, 6, 0}, {8, 0x54, 7, 1}, {2, 0x55, 8, 3}, {4, 0x52, 8, 2}, {1, 0x51, 7, 4}};
    for (auto& d : drums) {
        if (d.bit != bit) continue;
        const int own = s[w(DRUM_PATCH + d.drum * 2) + 3], level = s[LOUDNESS + ((own & 63) ^ 63)] * volume >> 8;
        reg(d.level, s[LEVEL_DRUM + level] | (own & 0xC0));
        if (s[RHYTHM] & 0x80) reg(0xA0 + d.freq, s[FREQ]), reg(0xB0 + d.freq, s[FREQ + 1]);
    }
    reg(0xBD, s[BD]);
}

// ── CMF 연주 ──
u32 Audio::varlen() {
    u32 v = 0;
    u8 b;
    do b = next(), v = v << 7 | (b & 0x7F);
    while ((b & 0x80) && pos < cmf.size());
    return v;
}

void Audio::load() {
    const u8* h = cmf.data();
    usPerTick = 1000000 / std::max<u32>(1, rd16(h + 10)) * 60 / std::max<u32>(1, rd16(h + 38));
    const size_t patches = rd16(h + 6);
    for (int i = 0, n = std::min<int>(rd16(h + 36), 128); i < n && patches + i * 16 + 11 <= cmf.size(); i++)
        std::copy_n(h + patches + i * 16, 11, &s[PATCHES + i * 11]);
    control(0, 0x67, 0);
    pos = rd16(h + 8), status = 0;
    wait = varlen() * usPerTick;
}

// 이벤트 하나. 곡이 끝나면 false
bool Audio::event() {
    if (pos >= cmf.size()) return false;
    if (cmf[pos] & 0x80) {
        u8 c = next();
        if (c >= 0xF0) {
            if (c == 0xFF) {
                u8 kind = next(), n = next();
                if (kind == 0x2F) return false;
                pos += n;
            } else if (c == 0xF0 || c == 0xF7) pos += varlen();
            else if (c == 0xF2) pos += 2;
            else if (c == 0xF1 || c == 0xF3) pos++;
            return true;
        }
        status = c;
    }
    const int ch = status & 15, a = next() & 0x7F;
    switch (status >> 4) {
        case 8: next(), note(ch, a, 0); break;
        case 9: note(ch, a, next() & 0x7F); break;
        case 11: control(ch, a, next()); break;
        case 12: program(ch, a); break;
        case 13: break;
        default: next();
    }
    return true;
}

void Audio::step() {
    if (ending) {  // 원본은 끝난 것을 다음 틱에 알아채고 그다음 틱에 다시 시작한다
        if (--ending) return;
        if (loops > 0 && --loops == 0) return void(playing = false);
        load();
    }
    while (wait < TIMER_US) {  // 모자란 시간은 원본도 다음 음으로 넘기지 않고 버린다
        if (!event()) return void(ending = 2);
        wait = varlen() * usPerTick;
    }
    wait -= TIMER_US;
}

void Audio::song(const u8* p, int n) {
    std::lock_guard<std::mutex> g(lock);
    if (memcmp(p, "CTMF", 4)) return;
    cmf.assign(p, std::min<const u8*>(p + 0xFFFF, M.mem + sizeof M.mem));
    loops = n;
    load();
    playing = true, timer = 0, ending = 0;
}

void Audio::songStop() {
    std::lock_guard<std::mutex> g(lock);
    playing = false;
    for (int ch = 0; ch < 16; ch++) control(ch, 0x7B, 0);
}

void Audio::songVolume(int v) {
    std::lock_guard<std::mutex> g(lock);
    s[VOLUME] = u8(v);
}

// ── 음성 ──
// 사운드 블래스터 ADPCM. 단계마다 증분 줄이 바뀐다. 표의 설명은 tools/assets/extract.py
static void adpcm(const u8* b, size_t n, int codec, std::vector<u8>& out) {
    static const u8 base4[4][2] = {{0, 1}, {1, 2}, {2, 4}, {4, 8}};                                      // 시작, 간격
    static const u8 row3[5][4] = {{0, 1, 2, 3}, {1, 3, 5, 7}, {2, 6, 10, 14}, {4, 12, 20, 28}, {8, 24, 40, 56}};
    static const u8 row2[6][2] = {{0, 1}, {1, 3}, {2, 6}, {4, 12}, {8, 24}, {16, 48}};
    if (!n) return;
    int ref = b[0], row = 0;
    const int rows = codec == 1 ? 4 : codec == 2 ? 5 : 6, sign = codec == 1 ? 8 : codec == 2 ? 4 : 2;
    auto one = [&](int code) {
        const int k = code & (sign - 1);
        const int d = codec == 1 ? base4[row][0] + k * base4[row][1] : codec == 2 ? row3[row][k] : row2[row][k];
        ref = std::clamp(code & sign ? ref - d : ref + d, 0, 255);
        if (k == 0) row = std::max(row - 1, 0);
        else if (codec == 1 ? k >= 5 : k == sign - 1) row = std::min(row + 1, rows - 1);
        out.push_back(u8(ref));
    };
    for (size_t i = 1; i < n; i++) {
        const int c = b[i];
        if (codec == 1) one(c >> 4), one(c & 15);
        else if (codec == 2) one(c >> 5), one(c >> 2 & 7), one((c & 2) << 1 | (c & 1));
        else one(c >> 6), one(c >> 4 & 3), one(c >> 2 & 3), one(c & 3);
    }
}

void Audio::voice(const u8* p) {
    std::vector<u8> out;
    double step = 0;
    const u8* end = std::min<const u8*>(p + 0xFFFF, M.mem + sizeof M.mem);
    for (const u8* b = p + rd16(p + 20); b + 4 < end && *b;) {
        size_t n = b[1] | b[2] << 8 | b[3] << 16;
        const u8* d = b + 4;
        if (n > size_t(end - d)) break;
        if (*b == 1 && n > 2) {
            step = 1000000.0 / (256 - d[0]) / RATE;
            if (d[1] >= 1 && d[1] <= 3) adpcm(d + 2, n - 2, d[1], out);
            else out.insert(out.end(), d + 2, d + n);
        } else if (*b == 2) out.insert(out.end(), d, d + n);
        else if (*b == 3) out.insert(out.end(), rd16(d) + 1, 128);
        b = d + n;
    }
    std::lock_guard<std::mutex> g(lock);
    pcm = std::move(out), pcmPos = 0, pcmStep = step;
}

void Audio::voiceStop() {
    std::lock_guard<std::mutex> g(lock);
    pcm.clear();
}

void Audio::render(i16* out, int n) {
    std::lock_guard<std::mutex> g(lock);
    for (int i = 0; i < n; i++) {
        if (playing && (timer += 1e6 / RATE) >= TIMER_US) timer -= TIMER_US, step();
        ymfm::ym3812::output_data o;
        chip->opl.generate(&o);
        int v = o.data[0];
        if (size_t k = size_t(pcmPos); k < pcm.size() && pcmStep > 0) {
            const int a = pcm[k] - 128, b = k + 1 < pcm.size() ? pcm[k + 1] - 128 : 0;
            v += int((a + (b - a) * (pcmPos - double(k))) * 128);
            pcmPos += pcmStep;
        }
        out[i] = i16(std::clamp(v, -32768, 32767));
    }
}
