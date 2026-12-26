// 게임 글꼴(RPGTXT.FNT) 대신 쓸 저해상도 글꼴. Neo둥근모를 켤 때 같은 16×15 글자로 읽는다.
// OFL의 예약된 이름 때문에 글꼴 파일은 고치거나 다른 형식으로 바꾸지 않고 그대로 싣는다
#pragma once
#include "font.h"

constexpr const char* PIXEL_FONT = "neodgm.ttf";

// codes: 글꼴 번호마다의 유니코드. original: RPGTXT.FNT. 글자마다 30바이트로 돌려주고, 쓸 수 없는 글꼴이면 비운다
inline std::vector<u8> pixelGlyphs(const std::vector<u32>& codes, const std::vector<u8>& original) {
    constexpr int W = 16, H = 15, SIZE = 16;  // SIZE: 글꼴의 점 하나가 픽셀 하나가 되는 크기
    const std::vector<u8> data = loadAsset(PIXEL_FONT);
    stbtt_fontinfo info;
    if (data.empty() || !stbtt_InitFont(&info, data.data(), 0)) return {};
    const float k = stbtt_ScaleForMappingEmToPixels(&info, SIZE);
    struct Shape {
        std::vector<std::pair<int, int>> dots;
        int x0 = 1 << 20, y0 = 1 << 20, x1 = -(1 << 20), y1 = -(1 << 20);
        void add(int x, int y) { x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x + 1), y1 = std::max(y1, y + 1); }
    };
    std::vector<Shape> shapes(codes.size());
    Shape all;  // 한글이 차지하는 범위
    for (size_t i = 0; i < codes.size(); i++) {
        if (codes[i] == ' ') continue;
        if (!stbtt_FindGlyphIndex(&info, int(codes[i]))) return {};
        int w, h, x, y;
        u8* a = stbtt_GetCodepointBitmap(&info, k, k, int(codes[i]), &w, &h, &x, &y);
        Shape& s = shapes[i];
        for (int n = 0; a && n < w * h; n++)
            if (a[n] >= 128) s.dots.push_back({x + n % w, y + n / w}), s.add(x + n % w, y + n / w);
        stbtt_FreeBitmap(a, nullptr);
        if (s.dots.empty()) return {};
        if (codes[i] >= 0xAC00) all.add(s.x0, s.y0), all.add(s.x1 - 1, s.y1 - 1);
    }
    if (all.x1 - all.x0 > W || all.y1 - all.y0 > H) return {};
    const int top = all.y0 - (H - (all.y1 - all.y0)) / 2;  // 한글을 칸의 가운데에
    std::vector<u8> out(codes.size() * 30);
    for (size_t i = 0; i < codes.size(); i++) {
        const Shape& s = shapes[i];
        if (s.dots.empty()) continue;
        const int w = s.x1 - s.x0, h = s.y1 - s.y0;
        int x = s.x0 - all.x0, y = s.y0 - top;
        if (i < 33) {  // 숫자와 기호. 원본이 놓던 자리에, 칸 안으로
            int left = W, right = -1;
            for (int n = 0; n < W * H && i * 30 + 30 <= original.size(); n++)
                if (original[i * 30 + size_t(n / 8)] >> (7 - n % 8) & 1) left = std::min(left, n % W), right = std::max(right, n % W);
            if (right >= 0) x = int(std::nearbyint((left + right - (w - 1)) / 2.0));
            x = std::max(std::min(x, W - w), 0), y = std::max(std::min(y, H - h), 0);
        }
        for (auto [dx, dy] : s.dots) {
            const int c = x + dx - s.x0, r = y + dy - s.y0;
            if (c >= 0 && c < W && r >= 0 && r < H) out[i * 30 + size_t(r * 2 + c / 8)] |= u8(0x80 >> c % 8);
        }
    }
    return out;
}
