#include "game.h"

Cheat gCheat;
int gSteps = 0, gEncounters = 0;

// 지난번에 꺼진 곳이 남아 있으면 이어서 할지 묻는다. 원본에는 없다
static bool resumed() {
    std::vector<u8> state;
    if (!gHost->resume(state)) return false;
    barcopy();
    window_p(224, 145, 416, 190);
    putglyphs({92, 496, -1, 458, 344, 43, -1, 32, 153, 92, 88}, 232, 150, 11);  // 하던 곳에서 이어하기
    putglyphs({136, 196, -1, 69, 229, 369, 241}, 232, 170, 12);                 // 처음 화면으로
    colorp(16, 100, 0, 2);
    const bool yes = yasno(232, 150, 2, 176, 1, 0, 0, 0, 0, 0) == 1;
    colorp(16, 0, 0, 2);
    barcopy();
    return yes && stateLoad(state);
}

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
    const bool again = resumed();
    i16 choice = 2;
    if (!again) {
        mfknew();
        if (mimacheck() != 1) return;
        hajiman();
    }
    openpt(0, 2, v::bigptr2);
    if (!again) choice = newgamecheck();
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
        v::opwt = u8(dlm_0());
    } else {
        get();
        v::mok = 0;
    }
    keyspeed();
    // opwt는 다음에 갈 맵 묶음. 이야기 단계(progress)가 기다리는 번호면 그 이야기를 실행한다
    i16 result = 0;
    while (v::opwt) {
        if (v::ftcheck == 1) result = fight(v::lunix[1], 0);
        if (result == 2 || v::opwt == 0xFF) gameover(0), result = 0;
        if (v::opwt == 0xB0) {
            endlove();
            break;
        }
        const u8* story = &ds<u8>(u16(0xE4C + v::progress * 2));
        if (story[0] == v::opwt) {
            FP go = ds<FP>(u16(0xEC4 + story[1] * 4));
            v::opwt = u8(callGame(go));
            v::progress++;
        } else if (v::opwt == 1) {
            mra_0();
            v::opwt = u8(walk_1(v::opwt));
        } else {
            mra1(v::opwt);
            v::opwt = u8(walk_0(v::opwt));
        }
        colorp(16, 0, 0, 1);
    }
}
