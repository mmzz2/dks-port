// 이벤트 연출(story_*.cpp)에 되풀이되는 호출을 짧게 적기 위한 도우미. 원본에는 없다
#pragma once
#include "game.h"

// 화면에 선 인물 하나의 좌표
struct Who {
    struct At { int x, y; };
    i16 &x, &y;
    explicit Who(i16* px, i16* py) : x(*px), y(*py) {}
    void operator=(At p) const { x = i16(p.x), y = i16(p.y); }
};
inline const Who hero(&ds<i16>(0x900), &ds<i16>(0x902));                       // 주인공 (x, y)
inline Who npc(int i) { return Who(&v::lunix[i], &v::luniy[i]); }              // 맵의 인물
inline Who cast(int i) { return Who(&v::sxy[i].x, &v::sxy[i].y); }             // 컷신 인물

inline FP pic(int set, int n) { return v::puter[set] + n * SPR; }              // set: 2 MAT, 3 맵에 맞춘 MAT, 5 MFMK
inline FP msk(int set, int n) { return pic(set, n) + SPR_MASK; }
inline void mat(std::initializer_list<i16> n) { std::copy(n.begin(), n.end(), v::sexs_p); }       // openbd가 읽을 그림
inline void mfmk(std::initializer_list<i16> n) { std::copy(n.begin(), n.end(), v::sexs_p + 8); }  // openpt(0, 5)가 읽을 그림

// slot은 인물 뒤 배경을 저장하는 칸이다
inline void go(const Who& w, int steps, FP img, int slot, int dir, int ms) { walk_up(&w.x, &w.y, i16(steps), img, v::bak0(slot), i16(dir), u16(ms)); }
inline void keep(const Who& w, int slot) { getimage(w.x, w.y, w.x + 39, w.y + 29, v::bak0(slot)); }
inline void wipe(const Who& w, int slot) { putimage(w.x, w.y, v::bak0(slot), COPY_PUT); }
inline void put(const Who& w, int set, int n) { p_imag(w.x, w.y, pic(set, n), msk(set, n), 0); }
inline void face(const Who& w, int n, int set) { fimg(i16(n), w.x, w.y, i8(set)); }
// 머리 위 표시. marks는 ms만큼 보였다 지운다
inline void mark(const Who& w, int dx, int dy, int mark, int balloon, int slot) { talkpop(w.x + dx, w.y + dy, i16(mark), i16(balloon), v::bak0(slot)); }
inline void marks(const Who& w, int dx, int dy, int mark, int balloon, int slot, int ms) {
    talkpops(w.x + dx, w.y + dy, i8(mark), i8(balloon), v::bak0(slot), i16(ms));
}
// 말풍선. 두 번째 위치는 가운데를 맞출 범위의 끝이다
inline void say(const Who& w, int dx, int dy, int dx2, int dy2, int msg, int color, int mode = 1) {
    speak_w(w.x + dx, w.y + dy, w.x + dx2, w.y + dy2, i16(msg), i16(color), i8(mode));
}
inline void say(const Who& w, int dx, int dy, int msg, int color, int mode = 1) { speak_w(w.x + dx, w.y + dy, 0, 0, i16(msg), i16(color), i8(mode)); }

inline void scroll(int up, int da, int db) {  // 맵을 한 칸 움직인다
    v::aa = v::a, v::bb = v::b;
    v::a += da, v::b += db;
    msetactivepage(v::page);
    movepage1(i16(up));
    msetactivepage(1 - v::page);
}
// up: 1 위를 보고, 0 아래를 보고
inline i16 here() { return i16((v::b + 5) * v::d + v::a + 7); }  // 화면 한가운데의 칸
