// 원본이 돌던 기계의 상태. 메모리 배치를 원본과 똑같이 유지해, 옮긴 함수와 원본 함수가 같은 데이터를 쓰게 한다.
#pragma once
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using u8 = uint8_t;
using i8 = int8_t;
using u16 = uint16_t;
using i16 = int16_t;
using u32 = uint32_t;
using i32 = int32_t;
using u64 = uint64_t;

constexpr u16 LOAD_SEG = 0x1000;             // EXE를 올리는 곳
constexpr u16 DATA_SEG = LOAD_SEG + 0x39B2;  // DGROUP
constexpr u16 HEAP_SEG = 0x4E00, HEAP_END = 0xA000;
constexpr u16 STACK_SEG = 0xD000;            // 원본에는 없는 자리. 비교에서 제외한다
constexpr u16 FILE_SEG = 0xC000;             // FILE 구조체
constexpr int SCREEN_W = 640, SCREEN_H = 350, PAGE_PIXELS = 0x40000;  // 페이지 간격은 0x8000바이트

struct FileState {
    char name[13];
    u32 pos;
    bool open, write;
};

// 한 덩어리로 복사해 되돌릴 수 있도록 포인터를 두지 않는다
struct Machine {
    u8 mem[0x110000];
    u8 vram[PAGE_PIXELS * 2];  // 픽셀당 1바이트. VGA 주소 A000:n의 비트 7이 vram[n * 8]
    u8 dac[256][3];
    u8 seqIndex, seq[8], gcIndex, gc[16], crtcIndex, crtc[32], latch[4];
    u8 dacIndex, dacChannel;
    i16 visiblePage, activePage;
    u8 color, fillColor, fillStyle;
    u16 heapTop;
    FileState files[20];
    u64 us;            // 가상 시계
    u32 startTime;     // 시작한 때의 time()
    u32 inputPos;      // 입력 대본에서 읽은 위치
    i16 mouseX, mouseY, mouseButtons;
    u32 mousePos;      // 마우스 대본에서 읽은 위치
    u64 trace;         // 지연, 페이지 전환, 소리 호출의 해시 (비교용)
};
extern Machine M;
extern std::map<std::string, std::vector<u8>> gFiles;  // 원본 폴더의 파일. 이름은 대문자

struct FP {  // 원거리 포인터. 덧셈은 원본처럼 오프셋 16비트 안에서 돈다
    u16 off = 0, seg = 0;
    FP() = default;
    FP(u16 s, u16 o) : off(o), seg(s) {}
    u8* p() const { return M.mem + (u32(seg) << 4) + off; }
    operator u8*() const { return p(); }
    FP operator+(int d) const { return {seg, u16(off + d)}; }
    FP operator+(u16 d) const { return {seg, u16(off + d)}; }
};
static_assert(sizeof(FP) == 4);

// 데이터 세그먼트의 변수. 원본은 홀수 주소에도 16비트 값을 두므로 정렬되지 않은 접근이 있다
template <class T>
inline T& ds(u16 off) {
    return *reinterpret_cast<T*>(M.mem + (u32(DATA_SEG) << 4) + off);
}
inline u16 rd16(const u8* p) { return u16(p[0] | p[1] << 8); }

bool loadGame(const std::string& dir, std::string& error);  // 원본 폴더를 읽어 메모리를 준비

struct Quit {};                     // 창을 닫거나 게임이 끝나면 던진다
struct Fatal { std::string text; };  // 계속할 수 없는 오류
[[noreturn]] void fatal(const char* fmt, ...);  // Fatal을 던진다

// ── 플랫폼이 제공 ──
// 원본에 없는 것(tap 아래)의 기본값은 아무 일도 하지 않아, 원본과 비교할 때는 영향이 없다
struct Host {
    virtual ~Host() = default;
    virtual void wait(int ms) = 0;                   // M.us는 이미 지나간 뒤의 시각
    virtual void poll() = 0;                         // 바쁜 대기 한 번. 시간을 흘려보낸다
    virtual bool keyReady() = 0;
    virtual u16 keyGet() = 0;                        // BIOS 코드(스캔 << 8 | 아스키). 없으면 0
    virtual void keyFlush() = 0;
    virtual bool mouse(i16& x, i16& y, i16& b) = 0;  // 마우스가 없으면 false
    virtual void mouseMove(i16 x, i16 y) = 0;
    virtual void pageShown() {}
    virtual void song(const u8*, int /*loops*/) {}
    virtual void songStop() {}
    virtual void songVolume(int) {}
    virtual void voice(const u8*) {}
    virtual void voiceStop() {}
    virtual void fileWritten(const std::string& /*name*/) {}  // 게임이 쓴 파일을 닫았다. 내용은 gFiles에 있다
    virtual bool tap(i16& /*x*/, i16& /*y*/) { return false; }  // 화면을 직접 눌렀다. 커서를 한 칸씩 옮기는 곳(전투 대상, 저장 칸)에서만 읽는다
    virtual void walking() {}                              // 맵에서 입력을 기다린다. 이때의 상태는 언제든 저장해도 된다
    virtual bool resume(std::vector<u8>& /*state*/) { return false; }  // 지난번에 walking에서 남긴 상태
    // 저장 다섯 칸의 묶음. to(0부터)로 바꾸고 지금 묶음을 돌려준다. 음수면 바꾸지 않는다. count는 묶음의 수
    virtual int bank(int /*to*/, int& count) { return count = 1, 0; }
    // 글자를 찍기 직전과 직후(done)에 부른다. rows는 16픽셀 폭의 줄마다 색을 칠할 비트, 자리는 activePage의 왼쪽 위
    virtual void glyph(int /*id*/, int /*x*/, int /*y*/, const u16* /*rows*/, bool /*done*/) {}
    virtual void over(bool /*won*/) {}                     // 결말을 보았거나 게임오버로 멈춰 있다. 제목으로 돌아가려면 예외를 던진다
};
extern Host* gHost;
extern bool gMute;       // 비교 실행 중에는 소리와 화면 알림을 내보내지 않는다
extern bool gTraceOn;
void traceEvent(u32 kind, u32 a, u32 b = 0);
