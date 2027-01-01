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

uniform vec4 u_PieceRect;    // x, y, width, height
uniform vec4 u_Sides;        // x: hasLeftCutout, y: hasRightTab
uniform vec4 u_PieceColor;   // r, g, b, a
uniform vec4 u_GlowColor;    // r, g, b, intensity
uniform float u_GlowRadius;  // canvas pixels
uniform float u_Elevation;   // 0.0 resting .. 1.0 hovered

const float OUTER_CORNER_RADIUS = 16.0;
const float INNER_CORNER_RADIUS = 2.0;
const float SEAM_HALF_WIDTH = 1.25;
const float PIECE_THICKNESS = 8.0;
const float BEVEL_WIDTH = 11.0;

float sdRoundedBox(vec2 p, vec2 halfSize, float radius) {
    vec2 q = abs(p) - (halfSize - vec2(radius));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}

float sdRoundedBox4(vec2 p, vec2 halfSize, vec4 radii) {
    // radii: x = bottom-right, y = top-right, z = bottom-left, w = top-left
    radii.xy = (p.x > 0.0) ? radii.xy : radii.zw;
    radii.x  = (p.y > 0.0) ? radii.x  : radii.y;
    vec2 q = abs(p) - (halfSize - vec2(radii.x));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radii.x;
}

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float smax(float a, float b, float k) {
    return -smin(-a, -b, k);
}

float sdJigsawTab(vec2 p) {
    float dNeck = sdRoundedBox(p - vec2(8.0, 0.0), vec2(14.0, 13.0), 4.0);
    float dKnob = length(p - vec2(32.0, 0.0)) - 26.0;
    return smin(dNeck, dKnob, 7.0);
}

float sdJigsawPiece(vec2 p) {
    vec2 center = u_PieceRect.xy + u_PieceRect.zw * 0.5;
    vec2 halfSize = u_PieceRect.zw * 0.5;
    vec2 rel = p - center;
    float leftR = u_Sides.x > 0.5 ? INNER_CORNER_RADIUS : OUTER_CORNER_RADIUS;
    float rightR = u_Sides.y > 0.5 ? INNER_CORNER_RADIUS : OUTER_CORNER_RADIUS;
    float d = sdRoundedBox4(rel, halfSize, vec4(rightR, rightR, leftR, leftR));
    if (u_Sides.y > 0.5) {
        float dRightTab = sdJigsawTab(rel - vec2(halfSize.x, 0.0));
        d = smin(d, dRightTab, 8.0);
    }
    if (u_Sides.x > 0.5) {
        float dLeftCutout = sdJigsawTab(rel - vec2(-halfSize.x, 0.0));
        d = smax(d, -dLeftCutout, 8.0);
    }
    return d + SEAM_HALF_WIDTH;
}

vec2 estimateNormal(vec2 p) {
    const float eps = 1.5;
    float dx = sdJigsawPiece(p + vec2(eps, 0.0)) - sdJigsawPiece(p - vec2(eps, 0.0));
    float dy = sdJigsawPiece(p + vec2(0.0, eps)) - sdJigsawPiece(p - vec2(0.0, eps));
    vec2 g = vec2(dx, dy);
    float len = length(g);
    return len > 0.0001 ? (g / len) : vec2(0.0, -1.0);
}

vec4 blendOver(vec4 src, vec4 dstPremul) {
    vec3 rgb = src.rgb * src.a + dstPremul.rgb * (1.0 - src.a);
    float a = src.a + dstPremul.a * (1.0 - src.a);
    return vec4(rgb, a);
}

void main() {
    vec2 p = v_CanvasPos;
    float dTop = sdJigsawPiece(p);
    float dBase = sdJigsawPiece(p - vec2(0.0, PIECE_THICKNESS));
    float dUnion = min(dTop, dBase);
    float aa = max(fwidth(dTop), 0.75);

    vec4 accum = vec4(0.0);

    // 1. Soft grounded 3D drop shadow
    vec2 shadowOffset = mix(vec2(4.0, 10.0), vec2(10.0, 18.0), u_Elevation);
    float shadowSoftness = mix(14.0, 26.0, u_Elevation);
    float dShadow = sdJigsawPiece(p - shadowOffset);
    float shadowT = clamp(1.0 - max(dShadow + 2.0, 0.0) / shadowSoftness, 0.0, 1.0);
    float shadowAlpha = shadowT * shadowT * mix(0.26, 0.38, u_Elevation);
    if (shadowAlpha > 0.001) {
        accum = blendOver(vec4(0.04, 0.08, 0.14, shadowAlpha), accum);
    }

    // 2. Smooth gradient hover glow
    if (u_GlowColor.a > 0.001 && u_GlowRadius > 0.5) {
        float g = clamp(1.0 - max(dUnion, 0.0) / u_GlowRadius, 0.0, 1.0);
        if (g > 0.0001) {
            float glowAlpha = (pow(g, 1.8) * 0.62 + pow(g, 4.0) * 0.50) * u_GlowColor.a;
            glowAlpha = clamp(glowAlpha, 0.0, 1.0);
            if (glowAlpha > 0.001) {
                vec3 glowRgb = mix(u_GlowColor.rgb, vec3(1.0), pow(g, 4.2) * 0.35);
                accum = blendOver(vec4(glowRgb, glowAlpha), accum);
            }
        }
    }

    // 3. Extruded 3D side wall (jigsaw piece thickness)
    float baseMask = 1.0 - smoothstep(-aa, aa, dBase);
    if (baseMask > 0.001) {
        float horizT = clamp((p.x - u_PieceRect.x) / (u_PieceRect.z + 58.0), 0.0, 1.0);
        vec3 sideColor = u_PieceColor.rgb * vec3(0.46, 0.48, 0.56) * mix(1.08, 0.82, horizT);
        float bottomCrease = smoothstep(2.5, 0.0, max(-dBase, 0.0));
        sideColor *= (1.0 - bottomCrease * 0.24);
        if (u_GlowColor.a > 0.001) {
            sideColor = mix(sideColor, u_GlowColor.rgb, 0.20 * u_GlowColor.a);
        }
        accum = blendOver(vec4(sideColor, baseMask * u_PieceColor.a), accum);
    }

    // 4. Main 3D jigsaw piece top face with beveled edge lighting
    float topMask = 1.0 - smoothstep(-aa, aa, dTop);
    if (topMask > 0.001) {
        vec2 uv = clamp((p - u_PieceRect.xy) / u_PieceRect.zw, 0.0, 1.0);
        float diagGrad = (uv.x * 0.45 + uv.y * 0.55) - 0.5;
        vec3 faceColor = u_PieceColor.rgb * (1.0 - diagGrad * 0.20);

        float sheen = smoothstep(0.68, 0.0, uv.x * 0.42 + uv.y * 0.88);
        faceColor = mix(faceColor, vec3(1.0), sheen * sheen * 0.13);

        float edgeDist = max(-dTop, 0.0);
        float bevelT = smoothstep(BEVEL_WIDTH, 0.0, edgeDist);
        vec2 grad = estimateNormal(p);
        vec3 N = normalize(vec3(grad * bevelT * 0.78, 1.0));
        vec3 L = normalize(vec3(-0.55, -0.78, 0.90));
        vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));

        float diffuseDelta = dot(N, L) - L.z;
        faceColor += vec3(1.0) * max(diffuseDelta, 0.0) * 0.40 * bevelT;
        faceColor *= 1.0 + min(diffuseDelta, 0.0) * 0.50 * bevelT;

        float specBase = max(dot(N, H), 0.0);
        float spec = specBase > 0.0001 ? pow(specBase, 26.0) * bevelT : 0.0;
        faceColor += vec3(1.0) * spec * 0.34;

        float rimT = smoothstep(2.2, 0.0, edgeDist);
        float rimLit = clamp(dot(grad, normalize(vec2(-0.55, -0.78))), 0.0, 1.0);
        faceColor = mix(faceColor, vec3(1.0), rimT * rimLit * 0.30);

        if (u_GlowColor.a > 0.001) {
            float rimWrap = smoothstep(10.0, 0.0, edgeDist);
            faceColor = mix(
                faceColor,
                mix(u_GlowColor.rgb, vec3(1.0), 0.30),
                rimWrap * 0.38 * u_GlowColor.a);
        }

        faceColor = clamp(faceColor, 0.0, 1.0);
        accum = blendOver(vec4(faceColor, topMask * u_PieceColor.a), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
