// 옮긴 게임 함수. 이름은 원본과 같다
#pragma once
#include <initializer_list>

#include "vars.h"

// 그림 (MFKPUTO, MFKPAGE)
void newputo(i16 x, i16 y, const u8* img, const u8* mask, i16 rows);
void putmark(i16 x, i16 y, const u8* mask, i16 color);
void cgetimage(i16 x1, i16 y1, i16 x2, i16 y2, u8* dst);
void cputimage(i16 x, i16 y, u8* img, i8 op);
void spmove(const u8* src, i16 from, i16 bytes, i16 dst, u16 rows, i8 page);
void putbbm(i16 x, i16 y, const u8* tile, i8 page);
void putbbm1(i16 x, i16 y, const u8* tile, u8 rowEnd, u8 cols, u8 row, u8 right, i8 page);
void imag_b(i16 x, i16 y, u8* img, u8* mask, i16 rows, i8 inPlace);
void p_imag(i16 x, i16 y, u8* img, u8* mask, i16 flip);
u8 bitf(u8 v);
void no_pimage(i16 x, i16 y, const u8* img);
void inz(i16 x1, i16 y1, i16 x2, i8 y2, i16 page);
void fimg(i16 n, i16 x, i16 y, i8 set);
void fimg_1(i16 x, i16 y, i16 pic, i16 msk, i8 who, i8 flip);
void msetactivepage(i8 page);
void pagecopy(i16 from, i16 to, i16 extra, i8 page);
void pagemove(i16 from, i16 to, i16 rows, i8 page, i16 bytes);
void dito1();
void barcopy();
// 팔레트 (MFKCOLOR)
void colorl(i16 n, i16 percent, i16 pal);
void colorp(i8 n, i16 percent, i16 pal, i16 step);
void colore();
void colors_s(i8 mode);
// 불러오기 (MFKOPEN)
void openpt(u8 n, u8 set, FP dst);
void openbd(i8 mode);
void openmds(FP dst);
FP openLump(const char* file, i32 entry, u16& size);
i16 opmohobbm(i16 n, FP dst, i16 slot);
void open_t(i8 n, i16 page, i16 dst, i16 w, i16 h);
i16 bigcomi(i16 n, u8* dst);
void sssp(i8 who, i8 n, i8 onlyMigi);
void migiop(i16 who);
void soundput(i16 n, i16 loops, i16 volume);
void vocpop(i16 n);
void opentxt(i8 mode, i8 set);
void vopen();
void vclose();
// 글자와 창 (MFKTXT)
void txtput(i16 msg, i16 x, i16 y, i8 color, i8 shadow);
void window_p(i16 x1, i16 y1, i16 x2, i16 y2);
void speak_w(i16 x, i16 y, i16 toX, i16 toY, i16 msg, i16 color, i8 mode);
void talkpop(i16 x, i16 y, i16 mark, i16 balloon, u8* save);
void talkpops(i16 x, i16 y, i8 mark, i8 balloon, u8* save, i16 ms);
void markpop(i16 x, i16 y, const u8* mask, u8* save);
// 입력 (MFKKEY)
void get();
i8 mous();
void samuxy(i16 x, i16 y);
void dlkey(u16 ticks);

void a_men();
void moput();
void moput_1();
i16 yasno(i16 x, i16 y, i16 rows, i16 w, i16 must, i16 x2, i16 y2, i16 rows2, i16 w2, i16 base2);
void opsd(i16 n);
void keyspeed();
void speedtest();
// 맵 화면 (MFKPAGE)
void movepage0();
void movepage();
void movepage1(i16 hero);
void pagemoves(i16 dir, i16 hero);
void a_men1(i16 hero);
void a_men2();
void openwalk(i16 n);
// 메뉴와 저장
void hwpmak();
void mfknew();
i16 mimacheck();
void hajiman();
i16 newgamecheck();
i16 saveload(i16 slot, i16 mode);
i16 saveloadwin(i16 load, i16 x, i16 y, i16 must);
i16 saveloadspop(i16 x, i16 y, i16 load, i16 must);
i16 checkyasno(i16 x, i16 y);
i16 ftpopsexe(i16 n);
void ss123(i16 x, i16 y, u16 num, i8 fixed, i8 color, i8 digits, i8 shadow);
// 장면 (MFKDLM, MFKDEMO)
void covdlm(i16 n);
void tatacov(i16 i, i16 op);
void filecov(i16 i, i16 op);
void walkcov(i16 i, i16 op);
void colorcov(i16 i, i16 op);
void texcov(i16 i, i16 op);
void putocov(i16 i, i16 op);
void mohocov(i16 i, i16 op);
void tokbas(i16 i, i16 op);
void walk_up(i16* x, i16* y, i16 steps, u8* img, u8* save, i16 dir, u16 speed);
void walk_ups(i16 who1, i16 who2, i16 who3, i16 steps, u8* img1, u8* img2, u8* img3, i16 dir, u16 speed);
void move_bbm(i16* x, i16* y, i16 toX, i16 toY, u8* img, u8* mask, u8* save, i16 ms, i8 flip, i8 last);
void ditsin(i16 vertical, i16 times, i16 ms, i16 tint);
void sojrrun();
void flysm();
void demo_pop();
void demo_ki();
// 전투 준비
void open_ft(i16 enemies);
i16 fixycheck(i16 who);
i16 sexscc(i16 who, i16 k, i16 delta);
void fitxyss();
void load_fight(i16 n);
void fight_s(i16 n, i8 scene);
u16 moho_p(i16 n, i16 who, i8 mode);
i16 moho_pp(i16 n, i16 who, i16 target);
void popstar(i16 who, i16 dir, i16 color);
void sportrun(i16 toX, i16 toY, i16 pic, i16 hide, i16 who, i16 ms);
void sport(i16 who, i16 back);
void sport_1(i16 who, i16 target, i16 style);
// 마법 연출 (MFKMOHO, MFKSPORT)
void airs(i8 who, i8 target, i8 kind, i8 all, i8 style, i8 p6, i8 p7, i8 p8, i8 ground, u8 speed, i8 tint, u8* save, i16 voice1, i16 voice2);
void airs_1(i16 x, i16 y, u8* save, i16 mode, i16 flip);
void five_star(i16 x, i16 y, u8* img, u8* mask, i8 target, i8 side, i8 all, i8 front);
void m_sada(i16 x, i16 y, u8* img, u8* mask, u8* img2, u8* mask2, u8* save, u8* hero, u8* heroMask, i16 hx, i16 hy, i8 tint, i16 voice);
void moho_crc(i16 x1, i16 y1, i16 x2, i16 y2, u8* img, u8* mask, u8* save, i16 radius, i16 mode, u8* img2, u8* mask2, i16 voice);
void super_smov(i16 x1, i16 y1, i16 x2, i16 y2, i16 id, i16 count, i16 ms, u8* save, i8 flip, i8 tint, i8 slow, i16 gap, i16 voice);
void aniputo(i8 first, i8 last, i16 x, i16 y, u8* save, i16 ms, i16 voice, i8 mark, i8 repeat, i8 ref, i8 color, i8 dim);
void upto(i16 x, i16 y, i8 id, i8 dir, i8 rows, u8* save, i16 gap, i16 ms, i16 voice);
void soudoa();

// 아직 옮기지 않은 함수. 개발 빌드는 원본 코드를 대신 실행하고, 배포 빌드는 알리고 멈춘다.
// 포인터 인자는 FP로 넘긴다
struct Word {
    u16 w[2];
    int n;
    Word(int v) : w{u16(v), 0}, n(1) {}
    Word(FP p) : w{p.off, p.seg}, n(2) {}
};
i16 unported(const char* name, u16 seg, u16 off, std::initializer_list<Word> args = {});
extern u32 (*gRunOriginal)(u16 seg, u16 off, const u16* words, int n);

void gameMain();
