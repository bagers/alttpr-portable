// ALTTPR Portable — Classic A Link to the Past SNES 640x480 Renderer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "render/AlttpTheme.hpp"

#include <algorithm>
#include <cmath>

namespace alttpr {

bool AlttpTheme::init(SDL_Renderer* renderer, const std::filesystem::path& assetsDir) {
    renderer_ = renderer;
    auto sans = assetsDir / "fonts" / "FreeSansBold.ttf";
    auto mono = assetsDir / "fonts" / "FreeMonoBold.ttf";

    if (!std::filesystem::exists(sans)) {
        sans = "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf";
    }
    if (!std::filesystem::exists(mono)) {
        mono = "/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf";
    }

    fontTitle_ = TTF_OpenFont(sans.c_str(), 15);
    fontBody_  = TTF_OpenFont(sans.c_str(), 14);
    fontSmall_ = TTF_OpenFont(sans.c_str(), 12);
    fontMono_  = TTF_OpenFont(mono.c_str(), 12);

    return fontTitle_ && fontBody_ && fontSmall_ && fontMono_;
}

void AlttpTheme::shutdown() {
    if (fontTitle_) { TTF_CloseFont(fontTitle_); fontTitle_ = nullptr; }
    if (fontBody_)  { TTF_CloseFont(fontBody_);  fontBody_  = nullptr; }
    if (fontSmall_) { TTF_CloseFont(fontSmall_); fontSmall_ = nullptr; }
    if (fontMono_)  { TTF_CloseFont(fontMono_);  fontMono_  = nullptr; }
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

void AlttpTheme::drawText(const std::string& text, int x, int y, TTF_Font* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font) return;
    if (shadow) {
        SDL_Surface* sSurf = TTF_RenderUTF8_Blended(font, text.c_str(), ThemeColors::kShadow);
        if (sSurf) {
            SDL_Texture* sTex = SDL_CreateTextureFromSurface(renderer_, sSurf);
            if (sTex) {
                SDL_Rect dst{x + 1, y + 1, sSurf->w, sSurf->h};
                SDL_RenderCopy(renderer_, sTex, nullptr, &dst);
                SDL_DestroyTexture(sTex);
            }
            SDL_FreeSurface(sSurf);
        }
    }
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), col);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
    if (tex) {
        SDL_Rect dst{x, y, surf->w, surf->h};
        SDL_RenderCopy(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

void AlttpTheme::drawTextCentered(const std::string& text, int cx, int y, TTF_Font* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font) return;
    int tw = 0, th = 0;
    TTF_SizeUTF8(font, text.c_str(), &tw, &th);
    drawText(text, cx - tw / 2, y, font, col, shadow);
}

void AlttpTheme::drawTextRight(const std::string& text, int rightX, int y, TTF_Font* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font) return;
    int tw = 0, th = 0;
    TTF_SizeUTF8(font, text.c_str(), &tw, &th);
    drawText(text, rightX - tw, y, font, col, shadow);
}

void AlttpTheme::drawTextClipped(const std::string& text, int x, int y, int maxW, TTF_Font* font, SDL_Color col, bool shadow) {
    if (text.empty() || !font || maxW <= 8) return;
    int tw = 0, th = 0;
    TTF_SizeUTF8(font, text.c_str(), &tw, &th);
    if (tw <= maxW) {
        drawText(text, x, y, font, col, shadow);
        return;
    }
    std::string trimmed = text;
    while (trimmed.size() > 4) {
        trimmed.pop_back();
        std::string cand = trimmed + "...";
        TTF_SizeUTF8(font, cand.c_str(), &tw, &th);
        if (tw <= maxW) {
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
    drawTextCentered(value ? "ON" : "OFF", x + w / 2, y + 2, fontSmall_,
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
