// 게임패드 입력을 원본이 아는 키(BIOS 코드)로 바꾼다. 원본에는 게임패드 지원이 없다
#pragma once
#include <SDL3/SDL.h>

#include <cstdlib>

#include "../compat/machine.h"

class Gamepad {
public:
    // confirm, cancel: 게임 설정에서 고른 확인·취소 키. push(키, 되풀이인가)
    template <class Push>
    void event(const SDL_Event& e, u16 confirm, u16 cancel, Push push) {
        switch (e.type) {
            case SDL_EVENT_GAMEPAD_ADDED: SDL_OpenGamepad(e.gdevice.which); break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if (SDL_Gamepad* p = SDL_GetGamepadFromID(e.gdevice.which)) SDL_CloseGamepad(p);
                release();
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) sx = e.gaxis.value;
                else if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) sy = e.gaxis.value;
                else break;
                steer(push);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if (int bit = arrowBit(e.gbutton.button)) pressed &= ~bit, steer(push);
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                if (int bit = arrowBit(e.gbutton.button)) {
                    pressed |= bit, last = bit, steer(push);
                    break;
                }
                switch (e.gbutton.button) {
                    case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_START: push(confirm, false); break;
                    case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_BACK: push(cancel, false); break;
                    case SDL_GAMEPAD_BUTTON_WEST: push(u16(0x1474), false); break;   // T: 말 걸기
                    case SDL_GAMEPAD_BUTTON_NORTH: push(u16(0x2064), false); break;  // D: 살펴보기
                    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: push(u16(0x1C0D), false); break;  // Enter: 전투에서 대상의 편 바꾸기
                    default: break;
                }
                break;
            default: break;
        }
    }
    // 방향을 누르고 있으면 되풀이한다
    template <class Push>
    void tick(Push push, int fast = 2) {  // fast: 되풀이를 몇 배로 할지(×2한 정수)
        const u64 now = SDL_GetTicks();
        if (dir && now >= next) push(arrow(dir), true), next = now + REPEAT * 2 / u64(fast);
    }
    void release() { pressed = finger = 0, sx = sy = 0, dir = 0; }
    // 화면의 방향패드. 1 위, 2 아래, 4 왼쪽, 8 오른쪽, 0 뗌
    template <class Push>
    void touch(int d, Push push) { finger = d, steer(push); }
    int direction() const { return dir; }

private:
    enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8 };
    static constexpr u64 FIRST = 220, REPEAT = 60;       // ms
    static constexpr int ENTER = 16000, LEAVE = 11000;   // 스틱을 기울인 것으로 치는 값과 놓은 것으로 치는 값

    static int arrowBit(int b) {
        return b == SDL_GAMEPAD_BUTTON_DPAD_UP ? UP : b == SDL_GAMEPAD_BUTTON_DPAD_DOWN ? DOWN : b == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? LEFT : b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT ? RIGHT : 0;
    }
    static u16 arrow(int d) { return d == UP ? 0x4800 : d == DOWN ? 0x5000 : d == LEFT ? 0x4B00 : 0x4D00; }

    // 게임은 대각선을 모르므로 방향 하나만 고른다. 방향패드는 나중에 누른 쪽, 스틱은 많이 기운 쪽이다
    template <class Push>
    void steer(Push push) {
        int want = 0;
        if (finger) want = finger;
        else if (pressed) want = pressed & last ? last : pressed & -pressed;
        else {
            const int ax = std::abs(sx), ay = std::abs(sy), lim = dir ? LEAVE : ENTER;
            const bool wasX = dir & (LEFT | RIGHT);
            if (ax > lim || ay > lim) {
                const bool useX = dir ? (wasX ? ax * 5 >= ay * 4 : ax * 4 > ay * 5) : ax >= ay;  // 45도 근처에서 떨리지 않게
                want = useX ? (sx < 0 ? LEFT : RIGHT) : (sy < 0 ? UP : DOWN);
            }
        }
        if (want == dir) return;
        dir = want;
        if (dir) push(arrow(dir), false), next = SDL_GetTicks() + FIRST;
    }

    int finger = 0, pressed = 0, last = 0, dir = 0, sx = 0, sy = 0;
    u64 next = 0;
};
