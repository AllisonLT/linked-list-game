#version 330 core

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

in vec2 v_CanvasPos;
out vec4 fragmentColor;

uniform vec4 u_Endpoints;   // sourceX, sourceY, destX, destY
uniform vec4 u_AccentColor; // printed arrow ink / highlight tint
uniform vec4 u_GlowColor;   // rgb + glow intensity
uniform float u_CutGuide;   // 1.0 when hovered with Scissors, else 0.0

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash12(i);
    float b = hash12(i + vec2(1.0, 0.0));
    float c = hash12(i + vec2(0.0, 1.0));
    float d = hash12(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

vec4 blendOver(vec4 src, vec4 dstPremul) {
    vec3 rgb = src.rgb * src.a + dstPremul.rgb * (1.0 - src.a);
    float a = src.a + dstPremul.a * (1.0 - src.a);
    return vec4(rgb, a);
}

float sdBox2D(vec2 p, vec2 halfSize) {
    vec2 d = abs(p) - halfSize;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0);
}

float sdArrowHead(vec2 q, float headLen, float headHalfW) {
    q.y = abs(q.y);
    vec2 tip = vec2(headLen, 0.0);
    vec2 shoulder = vec2(0.0, headHalfW);
    vec2 e = tip - shoulder;
    vec2 w = q - shoulder;
    float t = clamp(dot(w, e) / max(dot(e, e), 0.0001), 0.0, 1.0);
    float dDiag = length(q - (shoulder + e * t));
    float dBase = length(q - vec2(0.0, clamp(q.y, 0.0, headHalfW)));
    float dist = min(dDiag, dBase);
    float crossSign = e.x * w.y - e.y * w.x;
    bool inside = (q.x >= 0.0) && (crossSign <= 0.0);
    return inside ? -dist : dist;
}

float sdTapeArrow(vec2 uv, float totalLen, float tapeHalfW, float headLen, float headHalfW) {
    float shaftEnd = totalLen - headLen;

    // Subtle serrated dispenser tear edge at the tail (u ~ 0) + slight organic hand-stuck wave
    float tearSaw = abs(fract((uv.y + tapeHalfW) / 5.2) - 0.5) * 4.4;
    float edgeRipple = sin(uv.x * 0.055 + 0.6) * 0.35;

    float dShaft = 1000.0;
    if (shaftEnd > 2.0) {
        float startU = tearSaw;
        float endU = shaftEnd + 2.5;
        float halfLen = max((endU - startU) * 0.5, 0.5);
        float midU = (startU + endU) * 0.5;
        dShaft = sdBox2D(vec2(uv.x - midU, uv.y - edgeRipple), vec2(halfLen, tapeHalfW));
    }

    float dHead = sdArrowHead(vec2(uv.x - shaftEnd, uv.y), headLen, headHalfW);
    return min(dShaft, dHead) - 1.1;
}

void main() {
    vec2 src = u_Endpoints.xy;
    vec2 dst = u_Endpoints.zw;
    vec2 delta = dst - src;
    float totalLen = length(delta);
    if (totalLen < 6.0) {
        discard;
    }

    vec2 dir = delta / totalLen;
    vec2 perp = vec2(-dir.y, dir.x);

    float tapeHalfW = 10.5;
    float headLen = min(33.0, totalLen * 0.58);
    float headHalfW = min(20.5, max(14.5, headLen * 0.64));
    float shaftEnd = totalLen - headLen;

    vec2 rel = v_CanvasPos - src;
    vec2 uv = vec2(dot(rel, dir), dot(rel, perp));
    float dTape = sdTapeArrow(uv, totalLen, tapeHalfW, headLen, headHalfW);
    float aa = max(fwidth(dTape), 0.8);

    vec4 accum = vec4(0.0);

    // 1. Delicate contact shadow under the translucent tape strip
    vec2 shRel = (v_CanvasPos - vec2(2.5, 4.0)) - src;
    vec2 shUv = vec2(dot(shRel, dir), dot(shRel, perp));
    float dShadow = sdTapeArrow(shUv, totalLen, tapeHalfW, headLen, headHalfW);
    float shT = clamp(1.0 - max(dShadow + 0.5, 0.0) / 6.5, 0.0, 1.0);
    float shAlpha = shT * shT * 0.16;
    if (shAlpha > 0.001) {
        accum = blendOver(vec4(0.05, 0.08, 0.12, shAlpha), accum);
    }

    // 2. Smooth gradient glow (Scissors cut-target warning or active tape preview)
    if (u_GlowColor.a > 0.001) {
        const float glowRadius = 24.0;
        float g = clamp(1.0 - max(dTape, 0.0) / glowRadius, 0.0, 1.0);
        if (g > 0.0001) {
            float glowAlpha = (pow(g, 1.8) * 0.62 + pow(g, 4.0) * 0.48) * u_GlowColor.a;
            glowAlpha = clamp(glowAlpha, 0.0, 1.0);
            if (glowAlpha > 0.001) {
                vec3 glowRgb = mix(u_GlowColor.rgb, vec3(1.0), pow(g, 4.2) * 0.35);
                accum = blendOver(vec4(glowRgb, glowAlpha), accum);
            }
        }
    }

    // 3. Half-transparent frosted white tape strip with arrow-shaped tip
    float tapeMask = 1.0 - smoothstep(-aa, aa, dTape);
    if (tapeMask > 0.001) {
        float edgeDist = max(-dTape, 0.0);

        // Frosted white Scotch/matte-cellophane tape base
        vec3 baseTape = vec3(0.95, 0.97, 0.99);
        if (u_CutGuide > 0.5) {
            baseTape = mix(baseTape, u_AccentColor.rgb, 0.32);
        }

        // Ultra-subtle frosted matte adhesive grain + lengthwise stretch streaks
        float frostGrain = (valueNoise(vec2(uv.x * 0.14, uv.y * 0.22)) - 0.5) * 0.06;
        float stretchStreak = (valueNoise(vec2(uv.x * 0.018, uv.y * 0.60)) - 0.5) * 0.05;

        // Soft glossy cellophane sheen across the width + diagonal studio light reflection bands
        float acrossT = clamp(uv.y / max(tapeHalfW, 1.0), -1.0, 1.0);
        float sheenX = (acrossT + 0.35) * 2.3;
        float sheenBand = exp(-(sheenX * sheenX)) * 0.22;
        float diagGlintWave = sin((uv.x * 0.048 + uv.y * 0.085) + 0.9);
        float diagGlint = smoothstep(0.68, 0.98, diagGlintWave) * 0.18;

        // Slight milky frost build-up right near the cut borders & serrated tail
        float borderBand = 1.0 - smoothstep(0.0, 3.0, edgeDist);
        float outerHairline = 1.0 - smoothstep(0.0, 1.35, edgeDist);
        float topRimCatch = smoothstep(2.6, 0.0, edgeDist) * smoothstep(0.35, -0.85, acrossT);

        vec3 tapeColor = baseTape + vec3(frostGrain + stretchStreak);
        tapeColor = mix(tapeColor, vec3(1.0), clamp(sheenBand + diagGlint + topRimCatch * 0.45, 0.0, 0.65));
        // Subtle cool-grey hairline at the very outer rim so translucent white tape reads clearly on light backgrounds too
        tapeColor = mix(tapeColor, vec3(0.62, 0.69, 0.78), outerHairline * 0.55);

        // Subtle fold crease where the arrow-shaped tip flares out from the strip
        if (shaftEnd > 4.0) {
            float crease = 1.0 - smoothstep(0.0, 2.5, abs(uv.x - shaftEnd));
            tapeColor = mix(tapeColor, vec3(1.0), crease * 0.16);
        }

        // Dotted scissors snip-guide line across the middle when targeted with Scissors
        float cutAlphaBoost = 0.0;
        if (u_CutGuide > 0.5 && shaftEnd > 18.0) {
            float midU = shaftEnd * 0.5;
            float dCutLine = abs(uv.x - midU);
            float dash = step(0.42, fract((uv.y + tapeHalfW) / 6.0));
            float cutStroke = (1.0 - smoothstep(0.8, 1.9, dCutLine)) * dash;
            tapeColor = mix(tapeColor, vec3(0.95, 0.16, 0.12), cutStroke * 0.90);
            cutAlphaBoost = cutStroke * 0.45;
        }

        // Glow light-wrap along tape edge when glowing
        if (u_GlowColor.a > 0.001) {
            float rimWrap = smoothstep(6.5, 0.0, edgeDist);
            tapeColor = mix(
                tapeColor,
                mix(u_GlowColor.rgb, vec3(1.0), 0.35),
                rimWrap * 0.42 * u_GlowColor.a);
        }

        // True half-transparent tape body (~0.46 alpha), slightly more opaque on frosted cut borders and specular glints
        float tapeAlpha = clamp(
            0.46 + borderBand * 0.24 + sheenBand * 0.20 + diagGlint * 0.18 + cutAlphaBoost,
            0.0,
            0.90);
        accum = blendOver(vec4(clamp(tapeColor, 0.0, 1.0), tapeMask * tapeAlpha), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
