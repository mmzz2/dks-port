#include "game.h"

u32 (*gRunOriginal)(u16 seg, u16 off, const u16* words, int n);

i16 unported(const char* name, u16 seg, u16 off, std::initializer_list<Word> args) {
    if (!gRunOriginal) fatal("아직 옮기지 않은 부분입니다: %s", name);
    u16 w[40];
    int n = 0;
    for (const Word& a : args)
        for (int i = 0; i < a.n; i++) w[n++] = a.w[i];
    return i16(gRunOriginal(seg, off, w, n));
}

// ── 4단계에서 옮길 것 ──
// 배포 빌드에서는 싸우지 않고 이긴 것으로 넘어간다
bool gSkipFight;  // 개발 빌드에서도 건너뛴다 (--nofight)
i16 fight(i16 n, i16 mode) {
    if (gRunOriginal && !gSkipFight) return unported("fight", 0x2334, 0x0541, {n, mode});
    colorp(16, 0, 0, 2);
    msetactivepage(v::page);
    cleardevice();
    msetactivepage(1 - v::page);
    stopsong();
    v::ftcheck = 2;
    v::fttxt = 0;
    v::exitss = 0;
    openpt(0, 2, v::bigptr2);
    v::x = 320, v::y = 180;
    setvisualpage(1 - v::page);
    return 1;
}
