// 개발·검증용 16비트 x86 실행기. 아직 옮기지 않은 함수를 원본 코드로 돌리고, 옮긴 함수와 결과를 비교한다.
// 배포 빌드에는 들어가지 않는다.
#pragma once
#include <tuple>
#include <type_traits>

#include "../compat/machine.h"

struct Cpu {
    u16 r[8];  // AX CX DX BX SP BP SI DI
    u16 s[4];  // ES CS SS DS
    u16 ip;
    bool cf, pf, af, zf, sf, of, df;
    double st[8];
    int top;
};
extern Cpu cpu;

// 세그먼트는 원본 파일 기준(LOAD_SEG를 더하기 전)
struct Hook {
    u16 seg, off;
    const char* name;
    u32 (*call)(const u8* args);
    bool game;      // 게임 함수(비교 대상)인지, 라이브러리인지
    int retBytes;   // 0, 2, 4
};
void addHook(const Hook& h);
void useNative(const std::string& name);  // 원본을 돌릴 때도 이 함수는 이식한 것을 쓴다
u32 runOriginal(u16 seg, u16 off, const u16* words, int n);  // 인자 워드를 넣고 원본 함수를 실행

u32 runUnported(u16 seg, u16 off, const u16* words, int n);

enum class Mode { Native, Original, Verify };
extern Mode gMode;
extern std::string gOnly;   // 비어 있지 않으면 이 함수만 비교
extern int gVerifyLimit, gMismatches;
extern int gShard, gShards;  // 번호를 gShards로 나눈 나머지가 gShard인 함수만 비교
extern u64 gVerifyFrom;     // 이 시각(가상 마이크로초) 전에 부른 함수는 비교하지 않는다
extern u64 gStateAt;        // 이 시각 뒤 처음 부르는 게임 함수에서 상태를 gStateOut에 저장하고 끝낸다
extern std::string gStateOut;
void loadState(const std::string& path);
void resumeOriginal(const std::string& path);  // 저장한 상태에서 원본 코드를 이어서 돌린다
extern bool gLogChecks;     // 비교하는 함수를 하나씩 적는다
void reportCoverage();

namespace hook {
template <class T>
T take(const u8*& p) {
    if constexpr (std::is_pointer_v<T>) {
        FP f(rd16(p + 2), rd16(p));
        p += 4;
        return reinterpret_cast<T>(f.p());
    } else if constexpr (sizeof(T) == 4) {
        u32 v = rd16(p) | u32(rd16(p + 2)) << 16;
        T t;
        memcpy(&t, &v, 4), p += 4;
        return t;
    } else {
        T t = T(rd16(p));
        p += 2;
        return t;
    }
}
template <auto F>
struct Wrap;
template <class R, class... A, R (*F)(A...)>
struct Wrap<F> {
    static constexpr int size() {
        if constexpr (std::is_void_v<R>) return 0;
        else return sizeof(R) == 4 ? 4 : 2;
    }
    static constexpr int ret = size();
    static u32 call(const u8* p) {
        std::tuple<A...> t{take<A>(p)...};
        if constexpr (ret == 0) return std::apply(F, t), 0;
        else {
            R v = std::apply(F, t);
            u32 o = 0;
            if constexpr (ret == 4) memcpy(&o, &v, 4);
            else o = u16(v);
            return o;
        }
    }
};
}  // namespace hook
#define HOOK(seg, off, fn, game) addHook({seg, off, #fn, hook::Wrap<&fn>::call, game, hook::Wrap<&fn>::ret})
