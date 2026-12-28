/*
 * LinkedListGame - A Random Linked List Game
 * Copyright (C) 2026 Zi Ye
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "core/SplashScreen.hpp"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <vector>

namespace game::core {
namespace {

constexpr int SPLASH_WIDTH = 460;
constexpr int SPLASH_HEIGHT = 320;
constexpr int SCRATCH_TEXT_HEIGHT = 76;

constexpr float CENTER_X = SPLASH_WIDTH * 0.5f;
constexpr float CENTER_Y = 154.0f;
constexpr float BODY_HALF_W = 132.0f;
constexpr float BODY_HALF_H = 122.0f;
constexpr float BODY_CORNER_RADIUS = 20.0f;
constexpr float TAB_RADIUS = 37.0f;
constexpr float TAB_CENTER_OFFSET_X = BODY_HALF_W + 24.0f;
constexpr float SOCKET_RADIUS = 35.0f;
constexpr float SOCKET_CENTER_OFFSET_Y = BODY_HALF_H - 18.0f;

constexpr UINT_PTR ANIMATION_TIMER_ID = 1;
constexpr UINT ANIMATION_INTERVAL_MS = 33;
constexpr UINT WM_APP_UPDATE = WM_APP + 1;
constexpr UINT WM_APP_CLOSE = WM_APP + 2;
constexpr wchar_t SPLASH_WINDOW_CLASS[] = L"LinkedListGameJigsawSplashWindow";

struct Rgba {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 0.0f;
};

inline float clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

inline float smoothstep(float edge0, float edge1, float x) {
    const float t = clamp01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

inline float smoothMin(float a, float b, float k) {
    const float h = clamp01(0.5f + 0.5f * (b - a) / k);
    return lerp(b, a, h) - k * h * (1.0f - h);
}

inline float smoothMax(float a, float b, float k) {
    return -smoothMin(-a, -b, k);
}

inline float roundedBoxSdf(float x, float y, float halfW, float halfH, float radius) {
    const float qx = std::abs(x) - (halfW - radius);
    const float qy = std::abs(y) - (halfH - radius);
    const float outsideX = std::max(qx, 0.0f);
    const float outsideY = std::max(qy, 0.0f);
    const float outsideDist = std::sqrt(outsideX * outsideX + outsideY * outsideY);
    const float insideDist = std::min(std::max(qx, qy), 0.0f);
    return outsideDist + insideDist - radius;
}

inline float circleSdf(float x, float y, float cx, float cy, float radius) {
    const float dx = x - cx;
    const float dy = y - cy;
    return std::sqrt(dx * dx + dy * dy) - radius;
}

inline float jigsawSdfAbs(float ax, float ay) {
    float d = roundedBoxSdf(ax, ay, BODY_HALF_W, BODY_HALF_H, BODY_CORNER_RADIUS);

    // Symmetric convex jigsaw tab (left & right)
    const float tab = circleSdf(ax, ay, TAB_CENTER_OFFSET_X, 0.0f, TAB_RADIUS);
    d = smoothMin(d, tab, 12.0f);

    // Symmetric concave jigsaw socket (top & bottom)
    const float socket = circleSdf(ax, ay, 0.0f, SOCKET_CENTER_OFFSET_Y, SOCKET_RADIUS);
    d = smoothMax(d, -socket, 10.0f);

    return d;
}

inline float jigsawSdf(float px, float py) {
    return jigsawSdfAbs(std::abs(px - CENTER_X), std::abs(py - CENTER_Y));
}

inline std::uint32_t packPremultiplied(float r, float g, float b, float a) {
    const float alpha = clamp01(a);
    const auto outA = static_cast<std::uint32_t>(std::lround(alpha * 255.0f));
    const auto outR = static_cast<std::uint32_t>(std::lround(clamp01(r) * alpha * 255.0f));
    const auto outG = static_cast<std::uint32_t>(std::lround(clamp01(g) * alpha * 255.0f));
    const auto outB = static_cast<std::uint32_t>(std::lround(clamp01(b) * alpha * 255.0f));
    return (outA << 24) |
           (std::min(outR, outA) << 16) |
           (std::min(outG, outA) << 8) |
           std::min(outB, outA);
}

inline std::uint32_t compositeOverPremultiplied(
    std::uint32_t dstPixel,
    float srcR,
    float srcG,
    float srcB,
    float srcA) {
    const float sa = clamp01(srcA);
    if (sa <= 0.0f) {
        return dstPixel;
    }

    const float da = static_cast<float>((dstPixel >> 24) & 0xFF) / 255.0f;
    const float drP = static_cast<float>((dstPixel >> 16) & 0xFF) / 255.0f;
    const float dgP = static_cast<float>((dstPixel >> 8) & 0xFF) / 255.0f;
    const float dbP = static_cast<float>(dstPixel & 0xFF) / 255.0f;

    const float invSa = 1.0f - sa;
    const float outA = clamp01(sa + da * invSa);
    const float outRP = clamp01(srcR * sa + drP * invSa);
    const float outGP = clamp01(srcG * sa + dgP * invSa);
    const float outBP = clamp01(srcB * sa + dbP * invSa);

    const auto aByte = static_cast<std::uint32_t>(std::lround(outA * 255.0f));
    const auto rByte = std::min(aByte, static_cast<std::uint32_t>(std::lround(outRP * 255.0f)));
    const auto gByte = std::min(aByte, static_cast<std::uint32_t>(std::lround(outGP * 255.0f)));
    const auto bByte = std::min(aByte, static_cast<std::uint32_t>(std::lround(outBP * 255.0f)));
    return (aByte << 24) | (rByte << 16) | (gByte << 8) | bByte;
}

void buildBaseJigsawBuffer(std::vector<std::uint32_t>& outPixels) {
    outPixels.assign(static_cast<std::size_t>(SPLASH_WIDTH * SPLASH_HEIGHT), 0);

    // Precompute the 4-way symmetric SDF grid once (and reuse it for the offset drop shadow).
    constexpr int shadowOffsetY = 9;
    std::vector<float> sdfGrid(static_cast<std::size_t>(SPLASH_WIDTH * SPLASH_HEIGHT));
    const int halfW = SPLASH_WIDTH / 2;
    for (int y = 0; y < SPLASH_HEIGHT; ++y) {
        const float ay = std::abs((static_cast<float>(y) + 0.5f) - CENTER_Y);
        float* row = sdfGrid.data() + static_cast<std::size_t>(y * SPLASH_WIDTH);
        for (int x = 0; x < halfW; ++x) {
            const float ax = std::abs((static_cast<float>(x) + 0.5f) - CENTER_X);
            const float d = jigsawSdfAbs(ax, ay);
            row[x] = d;
            row[SPLASH_WIDTH - 1 - x] = d;
        }
    }

    float waveYByColumn[SPLASH_WIDTH];
    for (int x = 0; x < SPLASH_WIDTH; ++x) {
        const float px = static_cast<float>(x) + 0.5f;
        waveYByColumn[x] = CENTER_Y - 10.0f +
                           16.0f * std::sin((px - CENTER_X) * 0.013f + 0.5f);
    }

    struct Bubble {
        float x;
        float y;
        float radius;
        float strength;
    };
    constexpr Bubble bubbles[] = {
        {CENTER_X - 155.0f, CENTER_Y - 8.0f, 11.0f, 0.30f},
        {CENTER_X - 102.0f, CENTER_Y - 76.0f, 14.0f, 0.24f},
        {CENTER_X - 88.0f, CENTER_Y + 64.0f, 9.0f, 0.22f},
        {CENTER_X + 94.0f, CENTER_Y - 78.0f, 12.0f, 0.26f},
        {CENTER_X + 106.0f, CENTER_Y + 66.0f, 10.0f, 0.20f},
        {CENTER_X - 58.0f, CENTER_Y - 94.0f, 6.0f, 0.28f},
    };

    for (int y = 0; y < SPLASH_HEIGHT; ++y) {
        const float py = static_cast<float>(y) + 0.5f;
        const float* sdfRow = sdfGrid.data() + static_cast<std::size_t>(y * SPLASH_WIDTH);
        const float* shadowRow = y >= shadowOffsetY
                                     ? sdfGrid.data() +
                                           static_cast<std::size_t>((y - shadowOffsetY) * SPLASH_WIDTH)
                                     : nullptr;
        std::uint32_t* outRow = outPixels.data() + static_cast<std::size_t>(y * SPLASH_WIDTH);

        for (int x = 0; x < SPLASH_WIDTH; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float d = sdfRow[x];

            std::uint32_t pixel = 0;

            // 1. Soft drop shadow underneath the jigsaw piece
            const float shadowD = shadowRow ? shadowRow[x] : jigsawSdf(px, py - static_cast<float>(shadowOffsetY));
            if (shadowD > -8.0f && shadowD < 52.0f) {
                const float shadowDist = std::max(0.0f, shadowD);
                const float shadowAlpha = 0.42f * std::exp(-shadowDist * 0.115f);
                if (shadowAlpha > 0.002f) {
                    pixel = compositeOverPremultiplied(pixel, 0.02f, 0.06f, 0.13f, shadowAlpha);
                }
            }

            // 2. Soft Frutiger Aero cyan outer glow around the piece silhouette
            if (d > -2.0f && d < 36.0f) {
                const float glowDist = std::max(0.0f, d);
                const float glowAlpha = 0.50f * std::exp(-glowDist * 0.17f);
                if (glowAlpha > 0.002f) {
                    pixel = compositeOverPremultiplied(pixel, 0.16f, 0.76f, 0.99f, glowAlpha);
                }
            }

            // 3. Anti-aliased jigsaw piece body
            const float coverage = clamp01(0.5f - d / 1.4f);
            if (coverage > 0.001f) {
                const float nx = clamp01((px - (CENTER_X - 180.0f)) / 360.0f);
                const float ny = clamp01((py - (CENTER_Y - 122.0f)) / 244.0f);

                // Diagonal Frutiger Aero cyan -> cobalt -> deep ocean gradient
                const float diag = clamp01(nx * 0.52f + ny * 0.62f);
                float r = lerp(0.11f, 0.04f, diag);
                float g = lerp(0.57f, 0.16f, diag);
                float b = lerp(0.82f, 0.34f, diag);

                // Soft aqua radial light bloom in the upper-left interior
                const float bloomDx = (px - (CENTER_X - 75.0f)) / 185.0f;
                const float bloomDy = (py - (CENTER_Y - 70.0f)) / 140.0f;
                const float bloom = std::exp(-(bloomDx * bloomDx + bloomDy * bloomDy) * 1.4f);
                r += 0.14f * bloom;
                g += 0.25f * bloom;
                b += 0.22f * bloom;

                // Curved Frutiger Aero upper glass reflection wave
                const float waveY = waveYByColumn[x];
                const float waveMask = smoothstep(waveY + 8.0f, waveY - 10.0f, py);
                const float topGloss = (0.28f * (1.0f - ny) + 0.06f) * waveMask;
                r = lerp(r, 0.86f, topGloss);
                g = lerp(g, 0.98f, topGloss);
                b = lerp(b, 1.00f, topGloss);

                // Subtle bottom aqua caustics reflection
                const float bottomGlow = smoothstep(CENTER_Y + 48.0f, CENTER_Y + 122.0f, py) * 0.14f;
                r = lerp(r, 0.22f, bottomGlow);
                g = lerp(g, 0.82f, bottomGlow);
                b = lerp(b, 0.96f, bottomGlow);

                // Subtle decorative water bubbles
                for (const Bubble& bubble : bubbles) {
                    const float bdx = px - bubble.x;
                    const float bdy = py - bubble.y;
                    const float limit = bubble.radius + 1.5f;
                    if (std::abs(bdx) >= limit || std::abs(bdy) >= limit) {
                        continue;
                    }
                    const float dist = std::sqrt(bdx * bdx + bdy * bdy);
                    if (dist < limit) {
                        const float rim = smoothstep(bubble.radius - 2.4f, bubble.radius - 0.6f, dist) *
                                          smoothstep(bubble.radius + 1.2f, bubble.radius - 0.2f, dist);
                        const float fill = smoothstep(bubble.radius, 0.0f, dist) * 0.22f;
                        const float specDx = bdx + bubble.radius * 0.35f;
                        const float specDy = bdy + bubble.radius * 0.35f;
                        const float spec = smoothstep(
                            bubble.radius * 0.34f,
                            0.0f,
                            std::sqrt(specDx * specDx + specDy * specDy));
                        const float bubbleIntensity = clamp01((rim * 0.85f + fill + spec * 0.75f) * bubble.strength);
                        r = lerp(r, 0.88f, bubbleIntensity);
                        g = lerp(g, 0.99f, bubbleIntensity);
                        b = lerp(b, 1.00f, bubbleIntensity);
                    }
                }

                // Crisp glossy cyan rim & specular inner edge
                const float outerBorder = smoothstep(-5.2f, -1.2f, d);
                r = lerp(r, 0.25f, outerBorder * 0.88f);
                g = lerp(g, 0.82f, outerBorder * 0.88f);
                b = lerp(b, 1.00f, outerBorder * 0.88f);

                const float innerHighlight = smoothstep(-3.0f, -1.2f, d) *
                                             smoothstep(0.0f, -0.9f, d) *
                                             (0.45f + 0.55f * (1.0f - ny));
                r = lerp(r, 0.94f, innerHighlight * 0.85f);
                g = lerp(g, 0.99f, innerHighlight * 0.85f);
                b = lerp(b, 1.00f, innerHighlight * 0.85f);

                // Subtle translucent glass opacity (96% opaque so text is crystal clear)
                pixel = compositeOverPremultiplied(pixel, r, g, b, coverage * 0.96f);
            }

            outRow[x] = pixel;
        }
    }
}

void drawProgressBar(
    std::uint32_t* pixels,
    float progress,
    float elapsedSeconds) {
    constexpr float barWidth = 186.0f;
    constexpr float barHeight = 14.0f;
    constexpr float barCenterX = CENTER_X;
    constexpr float barCenterY = CENTER_Y + 14.0f;
    constexpr float halfW = barWidth * 0.5f;
    constexpr float halfH = barHeight * 0.5f;
    constexpr float radius = halfH;

    const float clampedProgress = std::clamp(progress, 0.06f, 1.0f);
    const float fillLeft = barCenterX - halfW + 2.0f;
    const float fillMaxWidth = barWidth - 4.0f;
    const float fillRight = fillLeft + fillMaxWidth * clampedProgress;

    // Sweeping shimmer highlight across the filled bar
    const float shimmerCycle = std::fmod(elapsedSeconds * 0.85f, 1.0f);
    const float shimmerX = (barCenterX - halfW - 45.0f) + shimmerCycle * (barWidth + 90.0f);

    const int minX = std::max(0, static_cast<int>(std::floor(barCenterX - halfW - 3.0f)));
    const int maxX = std::min(SPLASH_WIDTH - 1, static_cast<int>(std::ceil(barCenterX + halfW + 3.0f)));
    const int minY = std::max(0, static_cast<int>(std::floor(barCenterY - halfH - 3.0f)));
    const int maxY = std::min(SPLASH_HEIGHT - 1, static_cast<int>(std::ceil(barCenterY + halfH + 3.0f)));

    for (int y = minY; y <= maxY; ++y) {
        const float py = static_cast<float>(y) + 0.5f;
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float trackD = roundedBoxSdf(px - barCenterX, py - barCenterY, halfW, halfH, radius);
            const float trackCov = clamp01(0.5f - trackD / 1.2f);
            if (trackCov <= 0.001f) {
                continue;
            }

            std::uint32_t& dst = pixels[y * SPLASH_WIDTH + x];

            // Dark translucent glass track
            dst = compositeOverPremultiplied(dst, 0.03f, 0.11f, 0.22f, trackCov * 0.72f);

            // Track crisp rim
            const float border = smoothstep(-2.0f, -0.4f, trackD);
            if (border > 0.01f) {
                dst = compositeOverPremultiplied(dst, 0.45f, 0.88f, 1.00f, trackCov * border * 0.45f);
            }

            // Inner glowing aqua progress fill
            const float innerHalfH = halfH - 2.0f;
            const float fillWidth = std::max(innerHalfH * 2.0f, fillRight - fillLeft);
            const float fillCenterX = fillLeft + fillWidth * 0.5f;
            const float fillD = roundedBoxSdf(
                px - fillCenterX,
                py - barCenterY,
                fillWidth * 0.5f,
                innerHalfH,
                innerHalfH);
            const float fillCov = clamp01(0.5f - fillD / 1.1f);
            if (fillCov > 0.001f) {
                const float t = clamp01((px - fillLeft) / fillMaxWidth);
                float r = lerp(0.18f, 0.40f, t);
                float g = lerp(0.78f, 0.96f, t);
                float b = lerp(0.98f, 0.86f, t);

                // Upper capsule gloss
                const float upperGloss = smoothstep(barCenterY + 1.0f, barCenterY - innerHalfH, py) * 0.42f;
                r = lerp(r, 1.0f, upperGloss);
                g = lerp(g, 1.0f, upperGloss);
                b = lerp(b, 1.0f, upperGloss);

                // Animated diagonal shimmer pulse
                const float shimmerDist = std::abs((px - shimmerX) + (py - barCenterY) * 1.4f);
                const float shimmer = std::exp(-(shimmerDist * shimmerDist) / 220.0f) * 0.55f;
                r = lerp(r, 1.0f, shimmer);
                g = lerp(g, 1.0f, shimmer);
                b = lerp(b, 1.0f, shimmer);

                dst = compositeOverPremultiplied(dst, r, g, b, fillCov);
            }
        }
    }
}

std::wstring utf8ToWide(std::string_view text) {
    if (text.empty()) {
        return {};
    }
    const int required = MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0);
    if (required <= 0) {
        return {};
    }
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        result.data(),
        required);
    return result;
}

struct SplashResources {
    HWND hwnd = nullptr;
    HDC memDC = nullptr;
    HBITMAP dibBitmap = nullptr;
    HBITMAP oldDibBitmap = nullptr;
    std::uint32_t* dibPixels = nullptr;

    HDC textDC = nullptr;
    HBITMAP textBitmap = nullptr;
    HBITMAP oldTextBitmap = nullptr;
    std::uint32_t* textPixels = nullptr;

    HFONT titleFont = nullptr;
    HFONT statusFont = nullptr;
    HFONT tabFont = nullptr;

    bool loadedMonoFont = false;
    bool loadedRegularFont = false;
    std::wstring monoFontPath;
    std::wstring regularFontPath;

    std::vector<std::uint32_t> basePixels;
    std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();
    float displayedProgress = 0.08f;

    std::mutex* sharedMutex = nullptr;
    std::wstring* sharedStatus = nullptr;
    float* sharedTargetProgress = nullptr;

    POINT windowPos{0, 0};
    SIZE windowSize{SPLASH_WIDTH, SPLASH_HEIGHT};

    void drawCenteredText(
        HFONT font,
        const std::wstring& text,
        int centerX,
        int centerY,
        int boxWidth,
        int boxHeight,
        float r,
        float g,
        float b,
        float alpha) {
        if (!textDC || !textPixels || !dibPixels || !font || text.empty()) {
            return;
        }

        const int clampedHeight = std::min(boxHeight, SCRATCH_TEXT_HEIGHT);
        const int clampedWidth = std::min(boxWidth, SPLASH_WIDTH);
        std::memset(
            textPixels,
            0,
            static_cast<std::size_t>(SPLASH_WIDTH * clampedHeight) * sizeof(std::uint32_t));

        HGDIOBJ previousFont = SelectObject(textDC, font);
        SetBkMode(textDC, TRANSPARENT);
        SetTextColor(textDC, RGB(255, 255, 255));

        RECT rect{0, 0, clampedWidth, clampedHeight};
        DrawTextW(
            textDC,
            text.c_str(),
            static_cast<int>(text.size()),
            &rect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        GdiFlush();
        SelectObject(textDC, previousFont);

        const int dstLeft = centerX - clampedWidth / 2;
        const int dstTop = centerY - clampedHeight / 2;

        for (int sy = 0; sy < clampedHeight; ++sy) {
            const int dy = dstTop + sy;
            if (dy < 0 || dy >= SPLASH_HEIGHT) {
                continue;
            }
            const std::uint32_t* srcRow = textPixels + sy * SPLASH_WIDTH;
            std::uint32_t* dstRow = dibPixels + dy * SPLASH_WIDTH;
            for (int sx = 0; sx < clampedWidth; ++sx) {
                const int dx = dstLeft + sx;
                if (dx < 0 || dx >= SPLASH_WIDTH) {
                    continue;
                }
                const std::uint32_t mask = srcRow[sx] & 0xFF;
                if (mask == 0) {
                    continue;
                }
                const float cov = (static_cast<float>(mask) / 255.0f) * alpha;
                dstRow[dx] = compositeOverPremultiplied(dstRow[dx], r, g, b, cov);
            }
        }
    }

    void renderFrame() {
        if (!hwnd || !memDC || !dibPixels) {
            return;
        }

        std::wstring statusText;
        float targetProgress = 0.08f;
        {
            std::lock_guard<std::mutex> lock(*sharedMutex);
            statusText = *sharedStatus;
            targetProgress = *sharedTargetProgress;
        }

        const auto now = std::chrono::steady_clock::now();
        const float elapsed = std::chrono::duration<float>(now - startTime).count();

        // Gently interpolate progress so the bar moves smoothly between init milestones
        const float gentleFloor = std::min(0.92f, 0.08f + elapsed * 0.14f);
        const float goal = std::max(targetProgress, gentleFloor);
        displayedProgress = lerp(displayedProgress, goal, 0.22f);

        std::memcpy(
            dibPixels,
            basePixels.data(),
            basePixels.size() * sizeof(std::uint32_t));

        drawProgressBar(dibPixels, displayedProgress, elapsed);

        // Center title ("Node_T") with soft dark drop shadow
        const std::wstring title = L"Node_T";
        drawCenteredText(
            titleFont,
            title,
            static_cast<int>(CENTER_X),
            static_cast<int>(CENTER_Y - 30.0f) + 2,
            240,
            56,
            0.02f,
            0.08f,
            0.18f,
            0.55f);
        drawCenteredText(
            titleFont,
            title,
            static_cast<int>(CENTER_X),
            static_cast<int>(CENTER_Y - 30.0f),
            240,
            56,
            0.96f,
            0.99f,
            1.00f,
            0.98f);

        // Animated dots appended to status text while loading
        const int dotCount = (static_cast<int>(elapsed * 3.0f) % 3) + 1;
        std::wstring animatedStatus = statusText;
        if (!animatedStatus.empty() && animatedStatus != L"Ready") {
            animatedStatus.append(static_cast<std::size_t>(dotCount), L'.');
        }
        drawCenteredText(
            statusFont,
            animatedStatus,
            static_cast<int>(CENTER_X),
            static_cast<int>(CENTER_Y + 42.0f) + 1,
            236,
            34,
            0.02f,
            0.08f,
            0.16f,
            0.50f);
        drawCenteredText(
            statusFont,
            animatedStatus,
            static_cast<int>(CENTER_X),
            static_cast<int>(CENTER_Y + 42.0f),
            236,
            34,
            0.85f,
            0.96f,
            1.00f,
            0.94f);

        // Subtle "next" label on the right convex tab matching in-game Node_T pieces
        drawCenteredText(
            tabFont,
            L"next",
            static_cast<int>(CENTER_X + TAB_CENTER_OFFSET_X),
            static_cast<int>(CENTER_Y),
            72,
            28,
            0.84f,
            0.97f,
            1.00f,
            0.78f);

        HDC screenDC = GetDC(nullptr);
        POINT srcPos{0, 0};
        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.BlendFlags = 0;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;
        UpdateLayeredWindow(
            hwnd,
            screenDC,
            &windowPos,
            &windowSize,
            memDC,
            &srcPos,
            0,
            &blend,
            ULW_ALPHA);
        ReleaseDC(nullptr, screenDC);
    }

    bool init(HWND targetWindow) {
        hwnd = targetWindow;

        RECT workArea{};
        if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0)) {
            windowPos.x = workArea.left + ((workArea.right - workArea.left) - SPLASH_WIDTH) / 2;
            windowPos.y = workArea.top + ((workArea.bottom - workArea.top) - SPLASH_HEIGHT) / 2;
        }

        HDC screenDC = GetDC(nullptr);
        memDC = CreateCompatibleDC(screenDC);
        textDC = CreateCompatibleDC(screenDC);
        ReleaseDC(nullptr, screenDC);
        if (!memDC || !textDC) {
            return false;
        }

        BITMAPINFO mainInfo{};
        mainInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        mainInfo.bmiHeader.biWidth = SPLASH_WIDTH;
        mainInfo.bmiHeader.biHeight = -SPLASH_HEIGHT; // top-down DIB
        mainInfo.bmiHeader.biPlanes = 1;
        mainInfo.bmiHeader.biBitCount = 32;
        mainInfo.bmiHeader.biCompression = BI_RGB;

        void* mainBits = nullptr;
        dibBitmap = CreateDIBSection(memDC, &mainInfo, DIB_RGB_COLORS, &mainBits, nullptr, 0);
        if (!dibBitmap || !mainBits) {
            return false;
        }
        dibPixels = static_cast<std::uint32_t*>(mainBits);
        oldDibBitmap = static_cast<HBITMAP>(SelectObject(memDC, dibBitmap));

        BITMAPINFO textInfo{};
        textInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        textInfo.bmiHeader.biWidth = SPLASH_WIDTH;
        textInfo.bmiHeader.biHeight = -SCRATCH_TEXT_HEIGHT; // top-down DIB
        textInfo.bmiHeader.biPlanes = 1;
        textInfo.bmiHeader.biBitCount = 32;
        textInfo.bmiHeader.biCompression = BI_RGB;

        void* textBits = nullptr;
        textBitmap = CreateDIBSection(textDC, &textInfo, DIB_RGB_COLORS, &textBits, nullptr, 0);
        if (!textBitmap || !textBits) {
            return false;
        }
        textPixels = static_cast<std::uint32_t*>(textBits);
        oldTextBitmap = static_cast<HBITMAP>(SelectObject(textDC, textBitmap));

        // Load bundled fonts privately if present; gracefully fall back to system fonts otherwise.
        const std::filesystem::path monoPath("assets/fonts/RobotoMono-Regular.ttf");
        const std::filesystem::path regularPath("assets/fonts/Roboto-Regular.ttf");
        std::error_code ec;
        if (std::filesystem::exists(monoPath, ec)) {
            monoFontPath = monoPath.wstring();
            loadedMonoFont = AddFontResourceExW(monoFontPath.c_str(), FR_PRIVATE, nullptr) > 0;
        }
        if (std::filesystem::exists(regularPath, ec)) {
            regularFontPath = regularPath.wstring();
            loadedRegularFont = AddFontResourceExW(regularFontPath.c_str(), FR_PRIVATE, nullptr) > 0;
        }

        const wchar_t* monoFace = loadedMonoFont ? L"Roboto Mono" : L"Consolas";
        const wchar_t* regularFace = loadedRegularFont ? L"Roboto" : L"Segoe UI";

        titleFont = CreateFontW(
            -38,
            0,
            0,
            0,
            FW_SEMIBOLD,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            FIXED_PITCH | FF_MODERN,
            monoFace);

        statusFont = CreateFontW(
            -17,
            0,
            0,
            0,
            FW_MEDIUM,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            VARIABLE_PITCH | FF_SWISS,
            regularFace);

        tabFont = CreateFontW(
            -15,
            0,
            0,
            0,
            FW_NORMAL,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            FIXED_PITCH | FF_MODERN,
            monoFace);

        buildBaseJigsawBuffer(basePixels);
        return true;
    }

    void cleanup() {
        if (titleFont) {
            DeleteObject(titleFont);
            titleFont = nullptr;
        }
        if (statusFont) {
            DeleteObject(statusFont);
            statusFont = nullptr;
        }
        if (tabFont) {
            DeleteObject(tabFont);
            tabFont = nullptr;
        }
        if (loadedMonoFont) {
            RemoveFontResourceExW(monoFontPath.c_str(), FR_PRIVATE, nullptr);
            loadedMonoFont = false;
        }
        if (loadedRegularFont) {
            RemoveFontResourceExW(regularFontPath.c_str(), FR_PRIVATE, nullptr);
            loadedRegularFont = false;
        }
        if (textDC) {
            if (oldTextBitmap) {
                SelectObject(textDC, oldTextBitmap);
                oldTextBitmap = nullptr;
            }
            if (textBitmap) {
                DeleteObject(textBitmap);
                textBitmap = nullptr;
            }
            DeleteDC(textDC);
            textDC = nullptr;
        }
        if (memDC) {
            if (oldDibBitmap) {
                SelectObject(memDC, oldDibBitmap);
                oldDibBitmap = nullptr;
            }
            if (dibBitmap) {
                DeleteObject(dibBitmap);
                dibBitmap = nullptr;
            }
            DeleteDC(memDC);
            memDC = nullptr;
        }
        dibPixels = nullptr;
        textPixels = nullptr;
    }
};

LRESULT CALLBACK splashWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* resources = reinterpret_cast<SplashResources*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (message) {
        case WM_NCCREATE: {
            const auto* createStruct = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(
                hwnd,
                GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(createStruct->lpCreateParams));
            return TRUE;
        }
        case WM_TIMER:
            if (wParam == ANIMATION_TIMER_ID && resources) {
                resources->renderFrame();
            }
            return 0;
        case WM_APP_UPDATE:
            if (resources) {
                resources->renderFrame();
            }
            return 0;
        case WM_APP_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_NCHITTEST:
            return HTTRANSPARENT;
        case WM_DESTROY:
            KillTimer(hwnd, ANIMATION_TIMER_ID);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

} // namespace

SplashScreen::SplashScreen() {
    m_Thread = std::thread(&SplashScreen::runWindowThread, this);

    std::unique_lock<std::mutex> lock(m_Mutex);
    m_ReadyCv.wait(lock, [this]() { return m_Ready; });
}

SplashScreen::~SplashScreen() {
    close();
}

void SplashScreen::setStatus(std::string_view status, float progress) {
    HWND hwnd = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_Mutex);
        if (m_Closed) {
            return;
        }
        m_StatusText = utf8ToWide(status);
        m_TargetProgress = clamp01(progress);
        hwnd = static_cast<HWND>(m_Hwnd);
    }
    if (hwnd) {
        PostMessageW(hwnd, WM_APP_UPDATE, 0, 0);
    }
}

void SplashScreen::close() {
    HWND hwnd = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_Mutex);
        if (m_Closed) {
            return;
        }
        m_Closed = true;
        m_CloseRequested.store(true, std::memory_order_release);
        hwnd = static_cast<HWND>(m_Hwnd);
    }

    if (hwnd) {
        PostMessageW(hwnd, WM_APP_CLOSE, 0, 0);
    }
    if (m_Thread.joinable()) {
        m_Thread.join();
    }
}

void SplashScreen::runWindowThread() {
    const HINSTANCE instance = GetModuleHandleW(nullptr);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.lpfnWndProc = splashWindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_APPSTARTING));
    windowClass.lpszClassName = SPLASH_WINDOW_CLASS;

    const ATOM classAtom = RegisterClassExW(&windowClass);

    SplashResources resources;
    resources.sharedMutex = &m_Mutex;
    resources.sharedStatus = &m_StatusText;
    resources.sharedTargetProgress = &m_TargetProgress;

    HWND hwnd = nullptr;
    if (classAtom != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
        hwnd = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            SPLASH_WINDOW_CLASS,
            L"Linked List Game",
            WS_POPUP,
            0,
            0,
            SPLASH_WIDTH,
            SPLASH_HEIGHT,
            nullptr,
            nullptr,
            instance,
            &resources);
    }

    if (!hwnd || !resources.init(hwnd)) {
        if (hwnd) {
            DestroyWindow(hwnd);
        }
        resources.cleanup();
        if (classAtom != 0) {
            UnregisterClassW(SPLASH_WINDOW_CLASS, instance);
        }
        {
            std::lock_guard<std::mutex> lock(m_Mutex);
            m_Ready = true;
        }
        m_ReadyCv.notify_all();
        return;
    }

    resources.renderFrame();
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);

    {
        std::lock_guard<std::mutex> lock(m_Mutex);
        m_Hwnd = hwnd;
        m_Ready = true;
    }
    m_ReadyCv.notify_all();

    if (m_CloseRequested.load(std::memory_order_acquire)) {
        DestroyWindow(hwnd);
    } else {
        SetTimer(hwnd, ANIMATION_TIMER_ID, ANIMATION_INTERVAL_MS, nullptr);
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    {
        std::lock_guard<std::mutex> lock(m_Mutex);
        m_Hwnd = nullptr;
    }
    resources.cleanup();
    if (classAtom != 0) {
        UnregisterClassW(SPLASH_WINDOW_CLASS, instance);
    }
}

} // namespace game::core

#else

namespace game::core {

SplashScreen::SplashScreen() = default;
SplashScreen::~SplashScreen() = default;
void SplashScreen::setStatus(std::string_view, float) {}
void SplashScreen::close() {}

} // namespace game::core

#endif
