// 원본의 전역 변수. 이름과 주소는 원본 디버그 심볼을 따르고, 심볼이 없는 것만 새로 붙였다
#pragma once
#include "../compat/dos.h"

struct Stat { i16 max, cur; };
struct Point { i16 x, y; };

namespace v {
#define VAR(type, name, addr) inline type& name = ds<type>(addr)
#define ARR(type, name, addr) inline type* const name = &ds<type>(addr)
// 설정과 속도 (_speedtest가 정한다)
VAR(i16, mdaly, 0x384);     // 연출 지연 배율
VAR(i16, sdaly, 0x386);
VAR(i16, cordy, 0x388);     // 페이드 한 단계의 지연
VAR(i16, movdy, 0x38A);
VAR(i16, sdly, 0x38C);
VAR(u8, mucop, 0x38E);      // 음악 켬
VAR(u8, vocop, 0x38F);      // 음성 켬
ARR(u8, vocs, 0x390);       // 불러 둘 음성 번호 5개
// 그리기 영역
VAR(i16, toxs, 0x396);
VAR(i16, toys, 0x398);
VAR(i16, toxz, 0x39A);
VAR(i16, toyz, 0x39C);
VAR(i8, wpage, 0x39E);      // 그리는 페이지
VAR(i8, page, 0x904);       // 숨은 페이지: 보통 1 - page를 보여 준다
// 입력
VAR(u16, key, 0x8EE);
VAR(i8, mok, 0x8F0);        // 마우스 단추
VAR(i8, mouins, 0xDB8);     // 마우스 있음
VAR(u16, keyss, 0x31FC);    // 확인 키
VAR(u16, nokey, 0x3280);    // 취소 키
VAR(u16, migi, 0x3114);
VAR(u16, x, 0x900);         // 커서나 주인공의 화면 위치
VAR(u16, y, 0x902);
VAR(u16, px, 0x3112);
VAR(u16, py, 0x3120);
// 버퍼
VAR(FP, bigptr0, 0x246A);
VAR(FP, bigptr1, 0x2470);
VAR(FP, bigptr2, 0x2474);
VAR(FP, bigptr3, 0x247A);
VAR(FP, bigptr4, 0x247E);
ARR(FP, bak, 0x24A4);       // [0] 배경 저장, [1] 커서 뒤 배경, [4..8] 음성
VAR(FP, fxt, 0x3122);
ARR(FP, puter, 0x31FE);     // 불러온 파일: 0 맵, 1 타일, 2 MAT, 3 고른 MAT, 5 고른 MFMK, 6 SSF, 7 충돌, 8 이벤트, 9 전경
ARR(FP, ftr, 0x30E6);       // 전투 그림
ARR(FP, mkfr, 0x3174);      // 전투 마스크
ARR(FP, mohg, 0x30BC);      // 마법 그림
ARR(FP, mohk, 0x3128);      // 마법 마스크
VAR(FP, fpm, 0x30B0);       // 메시지 본문
VAR(FP, fpfont, 0x30B4);    // 글꼴
VAR(FP, fpidx, 0x30B8);     // 메시지 위치표
VAR(FP, fmcp0, 0x245C);
VAR(FP, fmcp1, 0x2460);
// 맵
VAR(i16, a, 0x246E);        // 화면 왼쪽 위 칸
VAR(i16, b, 0x2478);
VAR(i16, d, 0x2482);        // 맵 너비
VAR(i16, s, 0x249C);        // 맵 높이 - 1
VAR(i16, aa, 0x2486);
VAR(i16, bb, 0x2494);
VAR(i16, mx, 0x30E4);
VAR(i16, my, 0x3116);
VAR(i8, vd, 0x249A);        // 바라보는 방향
VAR(i8, hgx, 0x8F1);
VAR(i8, hgy, 0x8F2);
VAR(u8, wvo, 0x3118);
VAR(i16, l, 0x2496);        // 스크롤: 원본·대상 오프셋, 줄 수, 바이트 수
VAR(i16, g, 0x2484);
VAR(i16, n, 0x2498);
VAR(i16, pz, 0x3126);
VAR(i16, mlx, 0x3164);
VAR(i16, mly, 0x3168);
VAR(i8, bbx, 0x315C);       // 새로 그릴 칸의 범위
VAR(i8, bby, 0x3162);
VAR(i16, mbx, 0x3166);
VAR(i16, mby, 0x316A);
VAR(u8, wig, 0x30AA);       // 새로 그릴 타일의 아래·너비·위·오른쪽 자르기
VAR(u8, wigs, 0x31D5);
VAR(u8, hig, 0x24A2);
VAR(u8, higs, 0x316C);
VAR(u8, dtw, 0x3157);
VAR(i8, tileExtra, 0x714);  // 타일 뒤에 이어 붙일 BBM.0 번호 (dtbm[2])
// 진행
VAR(u8, opwt, 0x8B8);
VAR(u8, progress, 0x8B9);
VAR(u8, daitay, 0x90B);
VAR(u8, daitaybk, 0x32CE);
VAR(u8, ftcheck, 0xE4A);
VAR(u8, fttxt, 0xE4B);
VAR(i16, gcho, 0x315E);     // 읽은 마법 그림의 누적 크기
VAR(u8, noFront, 0x8BA);    // 2면 주인공 앞을 가리는 그림을 그리지 않는다
VAR(u8, mes, 0x90E);
VAR(u8, walk_pd, 0xE46);
VAR(i16, gofaxy, 0x90C);
VAR(i16, moneys, 0xC28);
VAR(i16, xy, 0x3150);
VAR(u8, lunisss, 0x32CF);
ARR(u8, saves, 0xC14);      // 저장 다섯 칸의 (인물, 진행)
ARR(i8, dtbm, 0x712);       // 맵, 타일, 추가 타일, 전경의 번호
ARR(Stat, hold, 0x308C);    // 잠시 빼 둔 인물의 체력
ARR(i16, mstname, 0xDBA);   // 주인공 이름의 글꼴 번호 4개
// 인물
ARR(Point, fitxy, 0x8C2);   // 전투 위치 12
ARR(i16, motsize, 0x8F4);   // 불러올 마법 그림 6
ARR(Point, fgtxy, 0x168A);
ARR(u8, gol, 0x418);        // 적 6
ARR(i16, sexs_p, 0x3296);   // [0..7] MAT 번호, [8..15] MFMK 번호
ARR(Point, sxy, 0x31A0);    // 컷신 인물 위치
ARR(i16, lunix, 0x3250);
ARR(i16, luniy, 0x3268);
ARR(i16, xyluni, 0x3226);
ARR(i16, luni_sk, 0x32B6);  // 12 × 4
ARR(u8, sporter, 0x32D0);   // 마법을 쓰는 동작 네 장
VAR(u8, lunisex, 0x32EF);
VAR(u8, killed, 0x31D4);
VAR(u8, sobys, 0x324A);
VAR(i16, dtxt, 0x316E);     // 마법 이름의 메시지 번호
// 팔레트 2 × 16, 6비트
ARR(i8, rc, 0xDE6);
ARR(i8, gc, 0xE06);
ARR(i8, bc, 0xE26);
VAR(i16, pasen, 0x333E);    // 지금 밝기(%)
#undef VAR
#undef ARR
inline Stat& sexs(int who, int k) { return ds<Stat>(u16(0x910 + who * 0x34 + k * 4)); }
inline u8* OP(int who) { return &ds<u8>(u16(0xB4C + who * 0x14)); }
inline u8* GP(int who) { return &ds<u8>(u16(0xC2A + who * 0x14)); }
inline u8* SB(int who) { return &ds<u8>(u16(0xD06 + who * 8)); }
inline FP bak0(int slot) { return bak[0] + slot * 0x25E; }  // 40×30 배경 저장 칸
inline FP ssf(u16 off) { return puter[6] + off; }
}  // namespace v

constexpr int SPR = 0x2F4, SPR_MASK = 0x25C;  // 40×30 그림과 마스크 한 벌
