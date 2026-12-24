#include "game.h"

void gameMain() {
    v::bigptr0 = tcMalloc(64000);
    v::bigptr1 = tcMalloc(64000);
    v::bigptr2 = tcMalloc(64000);
    v::bigptr3 = tcMalloc(45000);
    v::bigptr4 = tcMalloc(64000);
    v::fxt = tcMalloc(32);
    v::fxt[0] = 2, v::fxt[1] = 15;
    v::bak[0] = tcMalloc(0x24C4);
    v::bak[1] = tcMalloc(0x25E);
    v::puter[6] = tcMalloc(0x2645);
    v::keyss = 0x3920, v::nokey = 0x011B;  // 스페이스와 ESC
    colorp(16, 0, 0, 0);
    i16 x, y, b;
    v::mouins = gHost->mouse(x, y, b);
    opentxt(0, 0);
    openpt(0, 6, v::puter[6]);
    get();
    speedtest();
    colorp(16, 0, 0, 0);
    mfknew();
    if (mimacheck() != 1) return;
    hajiman();
    openpt(0, 2, v::bigptr2);
    i16 choice = newgamecheck();
    if (v::progress == 0 && choice < 2) {
        sssp(0, 0, 0);
        openpt(0, 2, v::bigptr2);
        demo_pop();
        flysm();
        openpt(0, 2, v::bigptr2);
        demo_ki();
        openpt(0, 2, v::bigptr2);
        soudoa();
        sssp(0, 1, 0);
        openpt(0, 2, v::bigptr2);
        v::daitay = 1;
        v::aa = 0x1D3;
        v::opwt = u8(unported("dlm_0", 0x0F82, 0x0724));
    } else {
        get();
        v::mok = 0;
    }
    keyspeed();
    // opwt는 다음에 갈 맵 묶음. 이야기 단계(progress)가 기다리는 번호면 그 이야기를 실행한다
    i16 result = 0;
    while (v::opwt) {
        if (v::ftcheck == 1) result = unported("fight", 0x2334, 0x0541, {v::lunix[1], 0});
        if (result == 2 || v::opwt == 0xFF) unported("gameover", 0x0B90, 0x0A3C, {0}), result = 0;
        if (v::opwt == 0xB0) {
            unported("endlove", 0x1C3B, 0x03EF);
            break;
        }
        const u8* story = &ds<u8>(u16(0xE4C + v::progress * 2));
        if (story[0] == v::opwt) {
            FP go = ds<FP>(u16(0xEC4 + story[1] * 4));
            v::opwt = u8(unported("이야기", u16(go.seg - LOAD_SEG), go.off));
            v::progress++;
        } else if (v::opwt == 1) {
            unported("mra_0", 0x0ACA, 0x00F7);
            v::opwt = u8(unported("walk_1", 0x0ACA, 0x03CD, {v::opwt}));
        } else {
            unported("mra1", 0x092E, 0x079C, {v::opwt});
            v::opwt = u8(unported("walk_0", 0x092E, 0x104E, {v::opwt}));
        }
        colorp(16, 0, 0, 1);
    }
}
