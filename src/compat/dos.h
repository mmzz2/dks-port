// 원본이 부르던 Turbo C 라이브러리, BGI, 사운드 드라이버. 이름과 동작을 원본에 맞춘다
#pragma once
#include "machine.h"

// 메모리와 파일
FP tcMalloc(u16 size);
FP tcFopen(const char* name, const char* mode);
void tcFclose(FP f);
u16 tcFread(u8* dst, u16 size, u16 n, FP f);
u16 tcFwrite(const u8* src, u16 size, u16 n, FP f);
void tcFseek(FP f, i32 pos, i16 whence);
i32 tcFilelength(FP f);
i16 tcGetw(FP f);
void tcPutw(i16 v, FP f);
i16 tcFgetc(FP f);
i16 tcFputc(i16 c, FP f);

// 시간, 난수, 입력
void delay(u16 ms);
u32 biosTicks();  // 18.2Hz
u32 tcTime();
void tcSrand(u16 seed);
i16 tcRand();
bool kbhit();
u16 biosKey();    // 키가 올 때까지 기다린다
void keyFlush();
bool mouseRead(i16& x, i16& y, i16& b);

// BGI. 좌표는 640×350, 그리는 곳은 activePage
void setactivepage(i16 page);
void setvisualpage(i16 page);
void cleardevice();
void setfillstyle(i16 style, i16 color);
void setcolor(i16 color);
void bar(i16 l, i16 t, i16 r, i16 b);
void line(i16 x1, i16 y1, i16 x2, i16 y2);
void outtextxy(i16 x, i16 y, const char* s);  // 숫자만
void putpixel(i16 x, i16 y, i16 color);
void floodfill(i16 x, i16 y, i16 border);
void fillellipse(i16 x, i16 y, i16 rx, i16 ry);
void getimage(i16 l, i16 t, i16 r, i16 b, u8* dst);
void putimage(i16 x, i16 y, const u8* src, i16 op);
u16 imagesize(i16 l, i16 t, i16 r, i16 b);
enum { COPY_PUT, XOR_PUT, OR_PUT, AND_PUT, NOT_PUT };

// VGA를 직접 만지는 원본 함수용
u8* vramAt(u16 addr);  // A000:addr의 첫 픽셀. 8픽셀이 1바이트에 해당
u8 vgaRead(u16 addr);
void vgaWrite(u16 addr, u8 v);
void portOut(u16 port, u8 v);
u8 portIn(u16 port);
void dacSet(u8 i, u8 r, u8 g, u8 b);  // 6비트

// 소리
void playsong(i16 loops, const u8* cmf);
void stopsong();
void setvolume(i16 v);
void playvoice(const u8* voc);
void stopvoice();
