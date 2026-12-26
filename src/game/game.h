// 옮긴 게임 함수. 이름은 원본과 같다
#pragma once
#include <algorithm>
#include <atomic>
#include <initializer_list>

#include "vars.h"

// 게임이 지금 어떤 입력을 기다리는지. 원본에는 없으며, 게임의 동작에는 쓰지 않는다 (개발용 자동 플레이, 터치 화면의 단추)
struct Waiting {
    enum Kind : i16 { None, Walk, World, List, Bag, Spells, Command, Order, Target, Text, Auto, Key } kind = None;
    i16 x = 0, y = 0, rows = 0, w = 0, x2 = 0, y2 = 0, rows2 = 0, w2 = 0;  // List와 Bag은 고를 줄의 자리, Command는 x에 인물, Target은 x에 고른 상대
};
extern Waiting gWaiting;
// 치트. 원본에 없고, 모두 꺼져 있으면 원본과 똑같이 돈다. 설정 화면이 다른 스레드에서 바꾼다
struct Cheat {
    std::atomic<bool> unhurt{false}, freeMagic{false}, exp10{false}, gold10{false}, hit10{false};
    std::atomic<int> fewer{1};  // 적을 만날 것을 이 횟수에 한 번만 만난다
    bool scripted = false;  // 져야 이야기가 이어지는 전투. 무적이면 끝나지 않을 수 있어 이때만 듣지 않는다
};
extern Cheat gCheat;
inline bool ally(int who) { return who >= 0 && who < 5; }
inline bool unhurt(int who) { return gCheat.unhurt && !gCheat.scripted && ally(who); }
inline bool freeMagic(int who) { return gCheat.freeMagic && ally(who); }
bool encounter(bool met, u32 dice);  // 걷다가 적을 만났는가. dice가 같으면 같은 주사위다
extern int gSteps, gEncounters;  // 적이 나올 수 있는 걸음과 만난 횟수 (점검용)
std::vector<u8> stateSave();                 // 맵에서 걷는 중의 진행. 저장 한 칸과 같은 내용이다
bool stateLoad(const std::vector<u8>& d);
std::vector<u8> blankSaves(std::vector<u8> lbr3);  // 다섯 칸을 비운 LBR3
extern std::vector<u8> gGlyphs;        // RPGTXT.FNT 대신 쓸 글자 모양. 같은 번호에 30바이트씩
extern std::atomic<bool> gNewGlyphs;   // 그것을 쓸지
void putglyphs(std::initializer_list<i16> glyphs, i16 x, i16 y, i8 color);
struct WaitFor {
    Waiting outer = gWaiting;
    WaitFor(const Waiting& w) { gWaiting = w; }
    ~WaitFor() { gWaiting = outer; }
    WaitFor(const WaitFor&) = delete;
};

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
void sp_imag(i16 x, i16 y, u8* img, u8* mask, u8* save, i8 flip, i8 again);
void lanput(i16 x, i16 y, i16 who);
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
// 필드 (MFKWALK0, MFKWALK1)
void mkluni(u16 ev, i16 tile, i16 x, i16 y);
void xys();
void jumpup(i16 land);
void luni(i16 i, u8* img);
void mra1(i16 map);
u16 walk_0(u16 map);
i16 jompworld();
void ditoworld();
void mra_0();
void fnaop(i16 mode);
u16 walk_1(u16 map);
i16 dokucheck();
i16 speak_line(i16 x, u16 y, i16 who);
extern bool gKeepHero;  // 원본의 그리기 실수를 고칠지. 원본과 비교할 때는 끈다
void movesss(i16 base, i16 out, i16 face);
void movelll(i16 base, i16 face);
void movesss1(i16 out, i16 face);
void movelll1(i16 face);
void gameover(i16 final);
// 필드 메뉴 (MFKWIN)
void sexwintxt(i16 x, i16 y, i16 label, u16 num, u16 ms, i16 unit, i16 name, i16 keep);
void name_p(i16 x, i16 y);
i16 namewins(i16 x, i16 y, i16 title);
void HPMP1(i16 x, i16 y, i8 who, i8 mode);
void printsex(i16 x, i16 y, i16 who);
void tushs();
void big_win(i16 x, i16 y);
void sbwins(i16 who);
void sobywin();
i16 sobyret(u16 x, i16 y, i16 kind, u16 gearX, i16 gearY, i16 who);
i16 bigwin_1(i16 what, i16 arg);
void soby(i8 who, i8 part, u16 bag, i8 on);
i16 bigss(i16 item, i16 who, i16 unused, i16 op, i16 mode);
i16 sbcheck(i16 who, u16 item);
i16 gilnswin();
i16 dogmomo();
i16 gilnswinpop(i16 who, i16 n);
i16 win_s(i16 x, i16 y);
i16 dosreset(i16 x, i16 y);
// 상점과 물건 (MFKGKN, MFKBIB)
void kos(i16 n);
void newko();
void moneysup(i16 n);
i16 bagair();
i16 bagload(u16 item, i16 n);
void sdchag();
i16 gpin(i16 who, u8 spell);
void bagpop(i16 i);
i16 gknpop(i8 i);
void gkandoor(i16 no);
void gknexit();
void insergkn();
void bibmig(i16 shop);
void sexsppp(i16 dark);
void sleeplifeup(i16 camp);
void ftanin();
i16 superjump();
void mapop(i16 x, i16 y);
// 이야기
i16 callGame(FP go);
void walksex();
void walklove();
void walkking();
void ffp(i16 how);
void kaoss(i16 x, i16 y, u8* one, u8* two, u8* save, i8 times, i16 ms);
void mosoitem();
void bkjump();
// 이야기마다의 연출
void mosterfly();
void shodosrun();
i16 dlm_0();
void dlm_1();
i16 hanapop();
void sodaspop();
void sodaspop1();
void sodaspop2();
void timemach();
i16 flowetime();
i16 story_0();
i16 iki_0();
void iki_1();
i16 iki_2();
i16 iki_3();
void shod_happ();
void happs();
void dream_go();
i16 good_bye();
i16 story_5();
void lato();
i16 help_fala();
i16 sicks();
void watershow();
void pshow(i16 n);
void pomwater();
i16 gtofare();
i16 gtoss();
i16 mfkgo2();
i16 holykng();
i16 falis_0();
void mdragon_0();
i16 mdragon_1();
void mdragon_2();
i16 yoba();
i16 sonik_0();
i16 sonik_1();
i16 sonik_2();
i16 sonik_3();
void outmor();
i16 bigft_0();
i16 bigft_1();
i16 bigft_2();
void s_story();
i16 tomotach();
i16 kokoro();
void anglhs();
i16 newfrd();
void endft();
void endlove();
void kans0();
void kanbo0();
i16 fgtft();
void ftsoroy1();
void popheart();
void akira();
i16 opdoor_g();
void updance();
i16 gtodream();
extern bool gSkipFight;
i16 fight(i16 n, i16 mode);
i16 fight_pop();
void fp_fimg(i16 who, i8 pose, i16 flip);
void mok2(i16 x, i16 y, i16 who);
void opsup_s(i16 who);
void opsup();
void overrun(i16 who);
void ophaha(i16 who, i16 wait);
void opspimg();
void sexsdelete(i16 who);
i16 sexsop();
void endknchi();
void knkngi(i16 who);
extern i16 battleNo;  // 지금 전투의 편성 번호
// 전투 판정 (MFKAI)
i16 succss_p(i16 who);
i16 times();
i16 sai(i16 first, i16 last, i16 unused);
i16 gpai(i16 who, i16 kind, i16 cures);
u16 fightai(i16 who);
i16 ft_ai(i8 who, i8 type);
void hp_kill(i16 who, i16 target, i16 kind, i16 nature, i16 all, i16 what);
void endnopops(i16 enemies, const u8* marked);
i16 who_p(i16 backX, i16 backY, i16 n);
void opmoster(i16 n, FP dst);
void jokan(i16 who);
void jokn_1(i16 back, i16 who);
i16 killai(i16 who, i16 target, i16 hp, i16 effect, i16 kind, i16 nature, i16 what);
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
void sojron(u8* img, u8* img2, u8* mask, u8* mask2, u8* save, i16 x, i16 y, i16 dir, u8 steps, i16 gap, i8 count, i8 flip, i8 flash, i16 ms, i8 quick, i8 keep, i8 back, i16 voice);
void sp_mov(i16 x1, i16 y1, i16 x2, i16 y2, i16 ms, i16 flip, u8* img, u8* mask, u8* save, i16 voice);
void s_sada(i16 y, i8 id, u8* save, i8 side, i8 tint, i8 inFront, i8 target, i8 all, i16 voice);
void moho_up5(i16 x, i16 y, u8 id, u8 base, u8* save);
void puto_di(i16 x, i16 y, i8 id, i8 side, i8 mode, i8 dir, i16 ms, i16 voice);
void hearteyes(i16 who, i16 target, i16 voice);
void two_page(i8 id, i8 times, i8 target, i8 all, i8 side, u8* save, i16 ms, i8 tint, i16 voice);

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
