// 고해상도 글꼴. 화면 크기에 맞춰 글자마다 텍스처를 만들어 둔다
#pragma once
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#ifdef _MSC_VER
#pragma warning(push, 0)
#pragma warning(disable : 4505)
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include <stb_truetype.h>
#ifdef _MSC_VER
#pragma warning(pop)
#else
#pragma GCC diagnostic pop
#endif

#include "../compat/machine.h"

inline std::vector<u32> decodeUtf8(const char* s) {
    std::vector<u32> out;
    while (const u32 c = SDL_StepUTF8(&s, nullptr)) out.push_back(c);
    return out;
}

// 앱과 함께 싣는 파일. 없으면 비어 있다
inline std::vector<u8> loadAsset(const char* name) {
    const char* base = nullptr;
#ifndef SDL_PLATFORM_ANDROID
    base = SDL_GetBasePath();  // 안드로이드에서는 상대 경로가 APK의 assets다
#endif
    size_t n = 0;
    std::vector<u8> out;
    if (void* p = SDL_LoadFile(((base ? base : "") + std::string(name)).c_str(), &n)) {
        out.assign(static_cast<u8*>(p), static_cast<u8*>(p) + n);
        SDL_free(p);
    }
    return out;
}

class Font {
public:
    struct Piece {
        SDL_Texture* image = nullptr;  // 빈 글자면 null
        float w = 0, h = 0, left = 0, top = 0, advance = 0;  // 기준점(왼쪽, 밑줄)에서의 자리
    };

    bool load(SDL_Renderer* r) {
        renderer = r;
        data = loadAsset("NanumMyeongjo-ExtraBold.ttf");
        if (data.empty()) return false;
        if (!stbtt_InitFont(&info, data.data(), 0)) return data.clear(), false;
        int x0, y0, x1, y1, bearing;
        stbtt_GetCodepointHMetrics(&info, 0xAC00, &cellW, &bearing);  // '가'
        stbtt_GetCodepointBox(&info, 0xBF44, &x0, &y0, &x1, &y1);     // '뽄': 위아래로 꽉 차는 글자
        cellTop = y1, cellBottom = y0;
        return true;
    }
    bool ready() const { return !data.empty(); }
    void free() {
        for (auto& [k, p] : pieces)
            if (p.image) SDL_DestroyTexture(p.image);
        pieces.clear();
    }

    // sx, sy: 글꼴 단위 하나의 픽셀 수
    const Piece& piece(u32 code, float sx, float sy) {
        const std::tuple<u32, int, int> key{code, int(sx * 1e6f), int(sy * 1e6f)};
        const auto it = pieces.find(key);
        if (it != pieces.end()) return it->second;
        if (pieces.size() > 2500) free();  // 창 크기를 계속 바꿀 때
        Piece p;
        int advance, bearing, w, h, x, y;
        stbtt_GetCodepointHMetrics(&info, int(code), &advance, &bearing);
        p.advance = advance * sx;
        if (u8* a = stbtt_GetCodepointBitmap(&info, sx, sy, int(code), &w, &h, &x, &y)) {
            std::vector<u32> px(size_t(w) * h);
            for (size_t i = 0; i < px.size(); i++) px[i] = u32(a[i]) << 24 | 0xFFFFFF;
            stbtt_FreeBitmap(a, nullptr);
            p.image = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
            if (p.image) {
                SDL_UpdateTexture(p.image, nullptr, px.data(), w * 4);
                SDL_SetTextureBlendMode(p.image, SDL_BLENDMODE_BLEND);
                p.w = float(w), p.h = float(h), p.left = float(x), p.top = float(y);
            }
        }
        return pieces.emplace(key, p).first->second;
    }
    void put(const Piece& p, float x, float y, SDL_Color c) {
        if (!p.image) return;
        SDL_SetTextureColorMod(p.image, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(p.image, c.a);
        const SDL_FRect to = {std::round(x + p.left), std::round(y + p.top), p.w, p.h};
        SDL_RenderTexture(renderer, p.image, nullptr, &to);
    }

    // 원본의 글자 칸(16×15)에 맞춰 그린다. center: 칸 안에서 글자의 가운데(원본 픽셀), kx, ky: 원본 픽셀 하나의 크기
    // top, bottom: 숫자면 원본 숫자의 위아래 끝
    void cell(u32 code, float x, float y, float center, int top, int bottom, float kx, float ky, SDL_Color c) {
        float sx = 15.6f * kx / cellW, sy = std::min(sx * 1.25f, 15.f * ky / (cellTop - cellBottom));
        if (bottom > top) {
            int x0, y0, x1, y1;
            stbtt_GetCodepointBox(&info, int(code), &x0, &y0, &x1, &y1);
            sy = (bottom - top) * ky / (y1 - y0), sx = sy * .85f;
            const Piece& p = piece(code, sx, sy);
            return put(p, x + center * kx - p.left - p.w / 2, y + top * ky - p.top, c);
        }
        const Piece& p = piece(code, sx, sy);
        put(p, x + center * kx - p.left - p.w / 2, y + 7.4f * ky + (cellTop + cellBottom) * sy / 2, c);
    }

    // 한 줄. y는 줄의 가운데, align은 -1 왼쪽, 0 가운데, 1 오른쪽. 너비를 돌려준다
    float text(const char* s, float x, float y, float size, SDL_Color c, int align = -1) {
        const std::vector<u32> codes = decodeUtf8(s);
        const float k = size / (cellTop - cellBottom);
        float w = 0;
        for (u32 u : codes) w += piece(u, k, k).advance;
        x -= w * (align + 1) / 2;
        for (u32 u : codes) {
            const Piece& p = piece(u, k, k);
            put(p, x, y + (cellTop + cellBottom) * k / 2, c), x += p.advance;
        }
        return w;
    }

private:
    SDL_Renderer* renderer = nullptr;
    std::vector<u8> data;
    stbtt_fontinfo info{};
    int cellW = 1, cellTop = 1, cellBottom = 0;
    std::map<std::tuple<u32, int, int>, Piece> pieces;
};
