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
