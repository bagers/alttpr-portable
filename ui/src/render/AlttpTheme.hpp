// ALTTPR Portable — Classic A Link to the Past SNES 640x480 Renderer
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include <filesystem>
#include <string>

namespace alttpr {

struct ThemeColors {
    static constexpr SDL_Color kBgOuter       = {10, 20, 56, 255};    // Deep Hyrule night blue
    static constexpr SDL_Color kPanelFill     = {20, 38, 100, 255};   // Classic ALttP dialogue blue
    static constexpr SDL_Color kPanelDark     = {13, 25, 68, 255};    // Recessed box fill
    static constexpr SDL_Color kRowHighlight  = {42, 76, 168, 255};   // Active selection bar
    static constexpr SDL_Color kBorderGold    = {244, 204, 68, 255};  // Triforce gold
    static constexpr SDL_Color kBorderCream   = {248, 240, 208, 255}; // SNES inner bevel cream
    static constexpr SDL_Color kBorderDim     = {92, 118, 184, 255};  // Inactive divider
    static constexpr SDL_Color kTextMain      = {248, 246, 236, 255}; // Crisp SNES white
    static constexpr SDL_Color kTextGold      = {248, 212, 80, 255};  // Gold highlight
    static constexpr SDL_Color kTextMuted     = {164, 184, 224, 255}; // Secondary info
    static constexpr SDL_Color kGreenOn       = {60, 216, 112, 255};  // Toggle ON / ROM OK
    static constexpr SDL_Color kRedAlert      = {240, 88, 88, 255};   // Error / Missing ROM
    static constexpr SDL_Color kCyanAccent    = {110, 220, 255, 255}; // Value highlight
    static constexpr SDL_Color kShadow        = {6, 10, 28, 255};     // Text drop shadow
};

class AlttpTheme {
public:
    static constexpr int kWidth = 640;
    static constexpr int kHeight = 480;

    bool init(SDL_Renderer* renderer, const std::filesystem::path& assetsDir);
    void shutdown();

    void clearScreen();
    void drawSnesBox(int x, int y, int w, int h, bool goldBorder = true, SDL_Color fill = ThemeColors::kPanelFill);
    void drawRect(int x, int y, int w, int h, SDL_Color col);
    void drawOutline(int x, int y, int w, int h, SDL_Color col);

    // Classic golden Triforce cursor (procedural pixel-crisp triangles)
    void drawTriforce(int cx, int cy, int size = 12, SDL_Color col = ThemeColors::kBorderGold);
    void drawRightArrow(int x, int y, int size = 10, SDL_Color col = ThemeColors::kBorderGold);
    void drawHeart(int cx, int cy, SDL_Color col = ThemeColors::kRedAlert);

    void drawText(const std::string& text, int x, int y, TTF_Font* font, SDL_Color col, bool shadow = true);
    void drawTextCentered(const std::string& text, int cx, int y, TTF_Font* font, SDL_Color col, bool shadow = true);
    void drawTextRight(const std::string& text, int rightX, int y, TTF_Font* font, SDL_Color col, bool shadow = true);
    void drawTextClipped(const std::string& text, int x, int y, int maxW, TTF_Font* font, SDL_Color col, bool shadow = true);

    void drawToggleBadge(int rightX, int y, bool value);
    void drawProgressBar(int x, int y, int w, int h, int pct);

    TTF_Font* fontTitle() const { return fontTitle_; }
    TTF_Font* fontBody() const { return fontBody_; }
    TTF_Font* fontSmall() const { return fontSmall_; }
    TTF_Font* fontMono() const { return fontMono_; }

private:
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, SDL_Color col);

    SDL_Renderer* renderer_ = nullptr;
    TTF_Font* fontTitle_ = nullptr;
    TTF_Font* fontBody_ = nullptr;
    TTF_Font* fontSmall_ = nullptr;
    TTF_Font* fontMono_ = nullptr;
};

}  // namespace alttpr
