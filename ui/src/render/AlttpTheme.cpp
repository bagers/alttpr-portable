// ALTTPR Portable — Classic A Link to the Past SNES 640x480 Renderer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "render/AlttpTheme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace alttpr {

namespace {

int glyphIndexForByte(unsigned char c) {
    if (c >= BakedFont::kFirstChar && c < BakedFont::kFirstChar + BakedFont::kNumChars) {
        return static_cast<int>(c) - BakedFont::kFirstChar;
    }
    return '?' - BakedFont::kFirstChar;
}

}  // namespace

int BakedFont::measureWidth(const std::string& text) const {
    int width = 0;
    for (unsigned char c : text) {
        if (c < 0x20 || c >= 0x80) {
            // Skip UTF-8 continuation bytes so multi-byte glyphs don't inflate width
            if ((c & 0xC0) == 0x80) continue;
            width += glyphs[glyphIndexForByte('?')].xAdvance;
        } else {
            width += glyphs[glyphIndexForByte(c)].xAdvance;
        }
    }
    return width;
}

std::unique_ptr<BakedFont> AlttpTheme::bakeFont(const std::filesystem::path& ttfPath, float ptSize) {
    std::ifstream ifs(ttfPath, std::ios::binary | std::ios::ate);
    if (!ifs) {
        std::cerr << "[AlttpTheme] Failed to open font file: " << ttfPath.string() << "\n";
        return nullptr;
    }
    std::streamsize sz = ifs.tellg();
    if (sz <= 0) {
        std::cerr << "[AlttpTheme] Empty font file: " << ttfPath.string() << "\n";
        return nullptr;
    }
    ifs.seekg(0, std::ios::beg);
    std::vector<unsigned char> ttfData(static_cast<std::size_t>(sz));
    if (!ifs.read(reinterpret_cast<char*>(ttfData.data()), sz)) {
        std::cerr << "[AlttpTheme] Failed to read font file: " << ttfPath.string() << "\n";
        return nullptr;
    }

    stbtt_fontinfo info{};
    if (!stbtt_InitFont(&info, ttfData.data(), stbtt_GetFontOffsetForIndex(ttfData.data(), 0))) {
        std::cerr << "[AlttpTheme] stbtt_InitFont failed for: " << ttfPath.string() << "\n";
        return nullptr;
    }

    float scale = stbtt_ScaleForMappingEmToPixels(&info, ptSize);
    int rawAscent = 0, rawDescent = 0, rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);

    auto font = std::make_unique<BakedFont>();
    font->ascent = static_cast<int>(std::ceil(rawAscent * scale));
    font->lineHeight = static_cast<int>(std::ceil((rawAscent - rawDescent + rawLineGap) * scale));

    constexpr int kAtlasW = 512;
    constexpr int kAtlasH = 256;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(kAtlasW * kAtlasH * 4), 0);

    int penX = 1;
    int penY = 1;
    int rowH = 0;

    for (int i = 0; i < BakedFont::kNumChars; ++i) {
        int cp = BakedFont::kFirstChar + i;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&info, cp, &adv, &lsb);

        int gw = 0, gh = 0, xOff = 0, yOff = 0;
        unsigned char* bmp = stbtt_GetCodepointBitmap(&info, 0.0f, scale, cp, &gw, &gh, &xOff, &yOff);

        BakedGlyph& g = font->glyphs[i];
        g.xAdvance = static_cast<int>(std::lround(adv * scale));
        g.xOff = xOff;
        g.yOff = yOff;
        g.w = gw;
        g.h = gh;

        if (bmp && gw > 0 && gh > 0) {
            if (penX + gw + 1 >= kAtlasW) {
                penX = 1;
                penY += rowH + 2;
                rowH = 0;
            }
            if (penY + gh + 1 < kAtlasH) {
                g.x0 = penX;
                g.y0 = penY;
                for (int r = 0; r < gh; ++r) {
                    for (int c = 0; c < gw; ++c) {
                        std::size_t dstIdx = static_cast<std::size_t>(((penY + r) * kAtlasW + (penX + c)) * 4);
                        rgba[dstIdx + 0] = 255;
                        rgba[dstIdx + 1] = 255;
                        rgba[dstIdx + 2] = 255;
                        rgba[dstIdx + 3] = bmp[r * gw + c];
                    }
                }
                penX += gw + 2;
                rowH = std::max(rowH, gh);
            }
        }
        if (bmp) {
            stbtt_FreeBitmap(bmp, nullptr);
        }
    }

    SDL_Texture* tex = SDL_CreateTexture(
        renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, kAtlasW, kAtlasH);
    if (!tex) {
        std::cerr << "[AlttpTheme] SDL_CreateTexture failed for font atlas: " << SDL_GetError() << "\n";
        return nullptr;
    }
    if (SDL_UpdateTexture(tex, nullptr, rgba.data(), kAtlasW * 4) != 0) {
        std::cerr << "[AlttpTheme] SDL_UpdateTexture failed for font atlas: " << SDL_GetError() << "\n";
        SDL_DestroyTexture(tex);
        return nullptr;
    }
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    font->atlas = tex;
    return font;
}

bool AlttpTheme::init(SDL_Renderer* renderer, const std::filesystem::path& assetsDir) {
    renderer_ = renderer;
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

    auto sans = assetsDir / "fonts" / "FreeSansBold.ttf";
    auto mono = assetsDir / "fonts" / "FreeMonoBold.ttf";

    if (!std::filesystem::exists(sans)) {
        sans = "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf";
    }
    if (!std::filesystem::exists(mono)) {
        mono = "/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf";
    }

    fontTitle_ = bakeFont(sans, 15.0f);
    fontBody_  = bakeFont(sans, 14.0f);
    fontSmall_ = bakeFont(sans, 12.0f);
    fontMono_  = bakeFont(mono, 12.0f);

    if (!fontTitle_ || !fontBody_ || !fontSmall_ || !fontMono_) {
        std::cerr << "[AlttpTheme] Failed to bake fonts (sans=" << sans.string()
                  << ", mono=" << mono.string() << ")\n";
        return false;
    }
    std::cerr << "[AlttpTheme] Baked stb_truetype fonts cleanly (" << sans.filename().string()
              << ", " << mono.filename().string() << ")\n";
    return true;
}

void AlttpTheme::shutdown() {
    auto freeFont = [](std::unique_ptr<BakedFont>& f) {
        if (f) {
            if (f->atlas) {
                SDL_DestroyTexture(f->atlas);
                f->atlas = nullptr;
            }
            f.reset();
        }
    };
    freeFont(fontTitle_);
    freeFont(fontBody_);
    freeFont(fontSmall_);
    freeFont(fontMono_);
}

void AlttpTheme::clearScreen() {
    SDL_SetRenderDrawColor(renderer_,
                           ThemeColors::kBgOuter.r,
                           ThemeColors::kBgOuter.g,
                           ThemeColors::kBgOuter.b,
                           255);
    SDL_RenderClear(renderer_);
}

void AlttpTheme::drawRect(int x, int y, int w, int h, SDL_Color col) {
    SDL_SetRenderDrawColor(renderer_, col.r, col.g, col.b, col.a);
    SDL_Rect r{x, y, w, h};
    SDL_RenderFillRect(renderer_, &r);
}

void AlttpTheme::drawOutline(int x, int y, int w, int h, SDL_Color col) {
    SDL_SetRenderDrawColor(renderer_, col.r, col.g, col.b, col.a);
    SDL_Rect r{x, y, w, h};
    SDL_RenderDrawRect(renderer_, &r);
}

void AlttpTheme::drawSnesBox(int x, int y, int w, int h, bool goldBorder, SDL_Color fill) {
    // Classic ALttP dialogue box: outer dark outline -> gold/cream double bevel -> navy interior
    drawRect(x, y, w, h, ThemeColors::kShadow);
    drawOutline(x + 1, y + 1, w - 2, h - 2, goldBorder ? ThemeColors::kBorderGold : ThemeColors::kBorderDim);
    drawOutline(x + 2, y + 2, w - 4, h - 4, goldBorder ? ThemeColors::kBorderCream : ThemeColors::kBorderDim);
    drawRect(x + 3, y + 3, w - 6, h - 6, fill);
}

void AlttpTheme::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, SDL_Color col) {
    SDL_Vertex verts[3];
    verts[0].position = {static_cast<float>(x0), static_cast<float>(y0)};
    verts[1].position = {static_cast<float>(x1), static_cast<float>(y1)};
    verts[2].position = {static_cast<float>(x2), static_cast<float>(y2)};
    for (auto& v : verts) {
        v.color = col;
        v.tex_coord = {0.0f, 0.0f};
    }
    SDL_RenderGeometry(renderer_, nullptr, verts, 3, nullptr, 0);
}

void AlttpTheme::drawTriforce(int cx, int cy, int size, SDL_Color col) {
    int half = size / 2;
    int q = size / 4;
    // Top triangle
    fillTriangle(cx, cy - half, cx - q, cy, cx + q, cy, col);
    // Bottom-left triangle
    fillTriangle(cx - q, cy, cx - half, cy + half, cx, cy + half, col);
    // Bottom-right triangle
    fillTriangle(cx + q, cy, cx, cy + half, cx + half, cy + half, col);
}

void AlttpTheme::drawRightArrow(int x, int y, int size, SDL_Color col) {
    fillTriangle(x, y, x + size, y + size / 2, x, y + size, col);
}

void AlttpTheme::drawHeart(int cx, int cy, SDL_Color col) {
    drawRect(cx - 4, cy - 3, 3, 3, col);
    drawRect(cx + 1, cy - 3, 3, 3, col);
    drawRect(cx - 5, cy - 1, 10, 3, col);
    drawRect(cx - 4, cy + 2, 8, 2, col);
    drawRect(cx - 2, cy + 4, 4, 2, col);
    drawRect(cx - 1, cy + 6, 2, 1, col);
}

void AlttpTheme::drawTextPass(const std::string& text, int x, int y, const BakedFont* font, SDL_Color col) {
    if (!font || !font->atlas) return;
    SDL_SetTextureColorMod(font->atlas, col.r, col.g, col.b);
    SDL_SetTextureAlphaMod(font->atlas, col.a);

    int penX = x;
    int baselineY = y + font->ascent;
    for (unsigned char c : text) {
        if ((c & 0xC0) == 0x80) continue;  // skip UTF-8 continuation bytes
        const BakedGlyph& g = font->glyphs[glyphIndexForByte(c)];
        if (g.w > 0 && g.h > 0) {
            SDL_Rect src{g.x0, g.y0, g.w, g.h};
            SDL_Rect dst{penX + g.xOff, baselineY + g.yOff, g.w, g.h};
            SDL_RenderCopy(renderer_, font->atlas, &src, &dst);
        }
        penX += g.xAdvance;
    }
}

void AlttpTheme::drawText(const std::string& text, int x, int y, const BakedFont* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font || !font->atlas) return;
    if (shadow) {
        drawTextPass(text, x + 1, y + 1, font, ThemeColors::kShadow);
    }
    drawTextPass(text, x, y, font, col);
}

void AlttpTheme::drawTextCentered(const std::string& text, int cx, int y, const BakedFont* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font) return;
    int tw = font->measureWidth(text);
    drawText(text, cx - tw / 2, y, font, col, shadow);
}

void AlttpTheme::drawTextRight(const std::string& text, int rightX, int y, const BakedFont* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font) return;
    int tw = font->measureWidth(text);
    drawText(text, rightX - tw, y, font, col, shadow);
}

void AlttpTheme::drawTextClipped(const std::string& text, int x, int y, int maxW, const BakedFont* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font || maxW <= 8) return;
    if (font->measureWidth(text) <= maxW) {
        drawText(text, x, y, font, col, shadow);
        return;
    }
    std::string trimmed = text;
    while (trimmed.size() > 4) {
        trimmed.pop_back();
        std::string cand = trimmed + "...";
        if (font->measureWidth(cand) <= maxW) {
            drawText(cand, x, y, font, col, shadow);
            return;
        }
    }
    drawText("...", x, y, font, col, shadow);
}

void AlttpTheme::drawToggleBadge(int rightX, int y, bool value) {
    int w = 52;
    int h = 18;
    int x = rightX - w;
    SDL_Color bg = value ? SDL_Color{28, 128, 64, 255} : SDL_Color{44, 54, 92, 255};
    SDL_Color border = value ? ThemeColors::kGreenOn : ThemeColors::kBorderDim;
    drawRect(x, y, w, h, bg);
    drawOutline(x, y, w, h, border);
    drawTextCentered(value ? "ON" : "OFF", x + w / 2, y + 2, fontSmall_.get(),
                     value ? ThemeColors::kTextMain : ThemeColors::kTextMuted, false);
}

void AlttpTheme::drawProgressBar(int x, int y, int w, int h, int pct) {
    pct = std::clamp(pct, 0, 100);
    drawSnesBox(x, y, w, h, true, ThemeColors::kPanelDark);
    int innerW = ((w - 8) * pct) / 100;
    if (innerW > 0) {
        drawRect(x + 4, y + 4, innerW, h - 8, ThemeColors::kBorderGold);
        drawRect(x + 4, y + 4, innerW, 3, ThemeColors::kBorderCream);
    }
}

}  // namespace alttpr
