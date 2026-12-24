#include "game.h"

// 묶음 파일의 한 항목을 찾는다. 색인의 위치는 (하위, 상위) 두 워드인데 상위 단위가 65535다
static u16 seekLump(FP f, i32 entry) {
    tcFseek(f, entry, 0);
    u16 lo = u16(tcGetw(f)), hi = u16(tcGetw(f)), size = u16(tcGetw(f));
    tcFseek(f, i32(hi * 0xFFFFu + lo), 0);
    return size;
}

FP openLump(const char* file, i32 entry, u16& size) {
    FP f = tcFopen(file, "rb");
    size = seekLump(f, entry);
    return f;
}

// 자료 한 벌을 dst에 읽고 puter[set]이 가리키게 한다
void openpt(u8 n, u8 set, FP dst) {
    static const char* const names[] = {"dito.0", "bbm.0", "mat.0", "dito.1", "lan.0", "mfmk.0", "ssf.0", "dito.1", "dito.2", "bbm.1"};
    FP f = tcFopen(names[set], "rb");
    if (set == 5) {
        for (int i = 0; i < 8; i++)
            if (i16 k = v::sexs_p[i + 8]) tcFseek(f, (k - 1) * SPR, 0), tcFread(dst + i * SPR, SPR, 1, f);
    } else {
        u16 size;
        if (set < 2 || set > 6 || set == 3) {
            size = seekLump(f, n * 6);
            if (set == 0) v::d = i16(tcGetw(f) + 1), v::s = tcGetw(f), size -= 4;
            else if (set == 7 && v::wvo == 1) {
                for (int i = 0; i < 12; i++) v::xyluni[i] = tcGetw(f);
                size -= 24;
            }
        } else if (set == 2) tcFseek(f, 48 * SPR, 0), size = 72 * SPR;
        else size = u16(tcFilelength(f));
        tcFread(dst, size, 1, f);
        if (set == 1 && v::tileExtra) {
            u16 more = seekLump(f, v::tileExtra * 6);
            tcFread(dst + size, more, 1, f);
        }
    }
    v::puter[set] = dst;
    tcFclose(f);
}

// sexs_p가 고른 MAT 그림 여덟 벌(한 벌 8장)
void openbd(i8 mode) {
    FP f = tcFopen("mat.0", "rb");
    if (mode == 0) {
        for (int i = 0; i < 8; i++)
            if (i16 k = v::sexs_p[i]) tcFseek(f, (k - 1) * SPR * 8, 0), tcFread(v::bigptr0 + i * SPR * 8, SPR * 8, 1, f);
        v::puter[3] = v::bigptr0;
    }
    tcFclose(f);
}

void openmds(FP dst) {
    static const u8 slot[6] = {5, 0, 4, 6, 7, 1};
    int at = 0;
    for (int i = 0; i < 6; i++)
        if (v::motsize[i]) at += opmohobbm(v::motsize[i], dst + at, slot[i]);
}

i16 opmohobbm(i16 n, FP dst, i16 slot) {
    v::fmcp0 = tcFopen("moho.0", "rb");
    v::fmcp1 = tcFopen("moho.1", "rb");
    u16 pic = seekLump(v::fmcp0, i16(n * 6));
    tcFread(dst, 1, pic, v::fmcp0);
    v::mohg[slot] = dst;
    u16 msk = seekLump(v::fmcp1, i16(n * 6));
    tcFread(dst + pic, 1, msk, v::fmcp1);
    v::mohk[slot] = dst + pic;
    tcFclose(v::fmcp0), tcFclose(v::fmcp1);
    return i16(pic + msk);
}

// 배경 한 장을 화면에 바로 읽는다
void open_t(i8 n, i16 page, i16 dst, i16 w, i16 h) {
    FP f = tcFopen("bgto.0", "rb"), line = v::bigptr2 + 0xEA33;
    seekLump(f, n * 8);
    int bytes = w / 8;
    for (int y = 0; y < h; y++) {
        u8* d = vramAt(u16(page * 0x8000 + y * 80 + dst));
        for (int k = 0; k < 4; k++) {
            tcFread(line, 1, u16(bytes), f);
            const u8* p = line;
            for (int i = 0; i < bytes * 8; i++) d[i] = u8((d[i] & ~(1 << k)) | (p[i >> 3] >> (7 - (i & 7)) & 1) << k);
        }
    }
    tcFclose(f);
}

i16 bigcomi(i16 n, u8* dst) {
    u16 size;
    FP f = openLump("demo.0", n * 6, size);
    u16 got = tcFread(dst, 1, size, f);
    tcFclose(f);
    return i16(got);
}

// 인물의 처음 능력치를 읽는다
void sssp(i8 who, i8 n, i8 onlyMigi) {
    if (onlyMigi == 0) {
        FP f = tcFopen("lbr", "rb");
        tcFseek(f, u16(n * 0x5C), 0);
        tcFread(v::OP(who), 12, 1, f);
        tcFread(v::SB(who), 8, 1, f);
        tcFread(reinterpret_cast<u8*>(&v::sexs(who, 0)), 26, 2, f);
        tcFread(v::GP(who), 20, 1, f);
        tcFclose(f);
        memset(v::OP(who) + 12, 0, 8);
        if (n == 9 || n == 78 || n == 75 || n == 93 || n == 105 || n == 106) v::OP(who)[19] = 2;
    }
    if (n < 8) migiop(who);
}

// 개발자용 치트: F5나 F2를 눌러 두면 능력치가 5555가 된다
void migiop(i16 who) {
    if (v::migi == 0x3F00 || v::migi == 0x3C00)
        for (int i = 0; i < 7; i++) v::sexs(who, i) = {5555, 5555};
}

void soundput(i16 n, i16 loops, i16 volume) {
    stopsong();
    u16 size;
    FP f = openLump("sound.0", i16(n * 6), size);
    tcFread(v::bigptr3, 1, size, f);
    tcFclose(f);
    if (v::mucop == 1) stopsong(), playsong(loops, v::bigptr3);
    setvolume(volume);
}

// n < 0이면 vocs에 적힌 음성을 읽고, 아니면 그중 n번을 낸다
void vocpop(i16 n) {
    if (n < 0) {
        FP f = tcFopen("voc.0", "rb");
        int at = 0;
        for (int i = 0; i < 5; i++) {
            if (!v::vocs[i]) continue;
            u16 size = seekLump(f, (v::vocs[i] - 1) * 6);
            FP dst = v::bigptr3 + (at + 10000);
            tcFread(dst, 1, size, f);
            v::bak[i + 4] = dst;
            at += size;
        }
        tcFclose(f);
    } else if (n > 0 && v::vocop == 1 && v::vocs[n - 1]) stopvoice(), playvoice(v::bak[n + 3]);
}

void opentxt(i8 mode, i8 set) {
    if (mode < 1) v::fpfont = tcFopen("rpgtxt.fnt", "rb");
    tcFclose(v::fpm), tcFclose(v::fpidx);
    std::string name = "rpgtxt." + std::to_string(set);
    v::fpm = tcFopen(name.c_str(), "rb");
    v::fpidx = tcFopen((name + "s").c_str(), "rb");
}

// 화면 끄고 켜기. 원본은 시퀀서 값을 CRTC에 잘못 써서 아무 효과가 없다
void vclose() { portOut(0x3C4, 1), portOut(0x3D5, portIn(0x3C5) | 0x20); }
void vopen() { portOut(0x3C4, 1), portOut(0x3D5, portIn(0x3C5) & 0xDF); }
