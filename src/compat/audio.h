// 음악(CMF)과 음성(VOC). 원본의 음악 드라이버 TCSND1을 옮기고 OPL2는 ymfm으로 소리 낸다
#pragma once
#include <memory>
#include <mutex>
#include <vector>

#include "machine.h"

class Audio {
public:
    static constexpr int RATE = 49716;  // OPL2의 출력 속도

    Audio();  // loadGame 뒤에 만든다. 드라이버의 표를 EXE 이미지에서 읽는다
    ~Audio();
    // 게임 스레드에서 부른다
    void song(const u8* cmf, int loops);  // loops가 -1이면 계속
    void songStop();
    void songVolume(int v);
    void voice(const u8* voc);
    void voiceStop();
    // 소리 스레드에서 부른다. 모노 16비트
    void render(i16* out, int n);
    // 점검용. 원본 드라이버의 타이머 인터럽트 한 번(3.4ms)만큼 연주를 진행하고, OPL에 쓴 값을 log에 남긴다
    void tick() { if (playing) step(); }
    std::vector<u16>* log = nullptr;

private:
    struct Chip;
    std::unique_ptr<Chip> chip;
    std::mutex lock;
    std::vector<u8> s;  // 드라이버 세그먼트의 복사본. 원본이 여기에 상태를 둔다
    std::vector<u8> cmf, pcm;
    size_t pos = 0;     // cmf에서 읽는 위치
    u32 wait = 0, usPerTick = 0;
    u8 status = 0;
    int loops = 0, ending = 0;
    double timer = 0, pcmPos = 0, pcmStep = 0;
    bool playing = false;

    u16 w(int o) const { return rd16(&s[o]); }
    void setw(int o, u16 v) { s[o] = u8(v), s[o + 1] = u8(v >> 8); }
    void reg(int r, int v);
    void load();
    void step();
    bool event();
    u32 varlen();
    u8 next() { return pos < cmf.size() ? cmf[pos++] : 0; }
    void rhythm();
    void control(int ch, int kind, int value);
    void program(int ch, int patch);
    void note(int ch, int key, int velocity);
    void release(int slot, int key);
    void drum(int key, int volume);
    void drumPatch(int drum, int patch);
    void channelOff(int ch);
};
