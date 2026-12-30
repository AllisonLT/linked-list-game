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

uniform vec4 u_ScrollRect;   // x, y, width, height
uniform vec4 u_PaperColor;   // theme.workbench.templateScroll.paper
uniform vec4 u_RollColor;    // theme.workbench.templateScroll.roll
uniform vec4 u_ShadowColor;  // theme.workbench.templateScroll.shadow
uniform vec4 u_InkColor;     // theme.workbench.templateScroll.text
uniform vec4 u_SealColor;    // theme.workbench.toolbox.error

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

float fbm(vec2 p) {
    float sum = 0.0;
    float amp = 0.5;
    mat2 rot = mat2(0.80, -0.60, 0.60, 0.80);
    for (int i = 0; i < 4; ++i) {
        sum += amp * valueNoise(p);
        p = rot * p * 2.03 + vec2(13.7, 29.3);
        amp *= 0.5;
    }
    return sum;
}

float sdRoundedBox(vec2 p, vec2 halfSize, float radius) {
    float r = min(radius, min(halfSize.x, halfSize.y));
    vec2 q = abs(p) - (halfSize - vec2(r));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

vec4 blendOver(vec4 src, vec4 dstPremul) {
    vec3 rgb = src.rgb * src.a + dstPremul.rgb * (1.0 - src.a);
    float a = src.a + dstPremul.a * (1.0 - src.a);
    return vec4(rgb, a);
}

float sdScrollPaper(vec2 local, float w, float h) {
    float leftWave = (valueNoise(vec2(local.y * 0.042, 1.7)) - 0.5) * 3.4 + sin(local.y * 0.031) * 1.1;
    float rightWave = (valueNoise(vec2(local.y * 0.042, 8.3)) - 0.5) * 3.4 + cos(local.y * 0.028) * 1.1;
    float halfW = (w - leftWave - rightWave) * 0.5;
    float centerX = leftWave + halfW;
    return sdRoundedBox(local - vec2(centerX, h * 0.5), vec2(halfW, h * 0.5), 3.0);
}

float sdRollCylinder(vec2 local, float w, float rollY) {
    return sdRoundedBox(local - vec2(w * 0.5, rollY), vec2(w * 0.5 + 8.0, 12.5), 6.0);
}

float sdRollFinials(vec2 local, float w, float rollY) {
    float symX = abs(local.x - w * 0.5);
    float dy = local.y - rollY;
    // Wooden dowel shaft extending beyond the rolled paper
    float dRod = sdRoundedBox(vec2(symX - (w * 0.5 + 12.0), dy), vec2(7.0, 4.8), 2.0);
    // Decorative collar ring
    float dCollar = sdRoundedBox(vec2(symX - (w * 0.5 + 10.5), dy), vec2(2.6, 7.2), 1.8);
    // Rounded turned finial knob at outer tip
    float dKnob = length(vec2(symX - (w * 0.5 + 18.5), dy)) - 6.4;
    return min(dRod, min(dCollar, dKnob));
}

void main() {
    float w = u_ScrollRect.z;
    float h = u_ScrollRect.w;
    vec2 local = v_CanvasPos - u_ScrollRect.xy;
    float aa = max(fwidth(local.x), 0.85);

    const float topRollY = 2.0;
    float botRollY = h - 2.0;

    float dPaper = sdScrollPaper(local, w, h);
    float dTopRoll = sdRollCylinder(local, w, topRollY);
    float dBotRoll = sdRollCylinder(local, w, botRollY);
    float dRolls = min(dTopRoll, dBotRoll);
    float dTopFinial = sdRollFinials(local, w, topRollY);
    float dBotFinial = sdRollFinials(local, w, botRollY);
    float dFinials = min(dTopFinial, dBotFinial);

    vec4 accum = vec4(0.0);

    // 1. Soft grounded warm drop shadows onto the wooden workbench
    vec2 shPaperLocal = local - vec2(9.0, 12.0);
    float dPaperShadow = sdScrollPaper(shPaperLocal, w, h);
    float paperShadowT = clamp(1.0 - max(dPaperShadow + 1.0, 0.0) / 18.0, 0.0, 1.0);
    float paperShadowAlpha = paperShadowT * paperShadowT * 0.42;

    vec2 shRollLocal = local - vec2(7.0, 10.0);
    float dRollShadow = min(
        min(sdRollCylinder(shRollLocal, w, topRollY), sdRollCylinder(shRollLocal, w, botRollY)),
        min(sdRollFinials(shRollLocal, w, topRollY), sdRollFinials(shRollLocal, w, botRollY)));
    float rollShadowT = clamp(1.0 - max(dRollShadow + 1.0, 0.0) / 16.0, 0.0, 1.0);
    float rollShadowAlpha = rollShadowT * rollShadowT * 0.48;

    float combinedShadow = max(paperShadowAlpha, rollShadowAlpha);
    if (combinedShadow > 0.001) {
        accum = blendOver(vec4(u_ShadowColor.rgb * 0.36, combinedShadow), accum);
    }

    // 2. Aged parchment sheet with fiber texture, curl shading, sepia border & ruled lines
    float paperMask = 1.0 - smoothstep(-aa, aa, dPaper);
    if (paperMask > 0.001) {
        vec2 uv = clamp(local / vec2(w, h), 0.0, 1.0);

        // Multi-scale handmade vellum/parchment fiber texture
        float mottle = fbm(local * 0.018 + vec2(3.2, 7.4)) - 0.5;
        float fineGrain = (valueNoise(local * 0.16) - 0.5) * 0.045;
        float crossFiber = (valueNoise(vec2(local.x * 0.04, local.y * 0.28)) - 0.5) * 0.03;

        vec3 paperColor = u_PaperColor.rgb * (1.0 + mottle * 0.09 + fineGrain + crossFiber);

        // Subtle warm aged toasted edge vignette along the deckled rim
        float edgeDist = max(-dPaper, 0.0);
        float edgeAge = smoothstep(26.0, 0.0, edgeDist);
        paperColor = mix(paperColor, u_RollColor.rgb * 0.94, edgeAge * 0.28);
        float deckleRim = 1.0 - smoothstep(0.0, 2.2, edgeDist);
        paperColor *= (1.0 - deckleRim * 0.14);

        // 3D unrolled paper curvature & cast shadows from top/bottom rolls
        float centerBulge = sin(uv.y * 3.14159);
        paperColor *= (0.94 + centerBulge * 0.08);
        // Subtle warm studio highlight across upper-left of sheet
        float sheetLight = smoothstep(1.0, 0.0, length((uv - vec2(0.32, 0.30)) * vec2(1.1, 0.9)));
        paperColor += vec3(1.0, 0.98, 0.92) * sheetLight * 0.045;

        float topCurlShadow = smoothstep(42.0, 10.0, local.y);
        float botCurlShadow = smoothstep(h - 42.0, h - 10.0, local.y);
        paperColor *= (1.0 - topCurlShadow * topCurlShadow * 0.28);
        paperColor *= (1.0 - botCurlShadow * botCurlShadow * 0.24);

        // Delicate double-line illuminated sepia ink frame
        vec2 frameCenter = vec2(w * 0.5, h * 0.5);
        vec2 outerFrameHalf = vec2(w * 0.5 - 14.0, h * 0.5 - 24.0);
        vec2 innerFrameHalf = vec2(w * 0.5 - 19.5, h * 0.5 - 29.5);
        float dOuterFrame = abs(sdRoundedBox(local - frameCenter, outerFrameHalf, 3.0));
        float dInnerFrame = abs(sdRoundedBox(local - frameCenter, innerFrameHalf, 2.0));
        float outerStroke = 1.0 - smoothstep(0.45, 1.35, dOuterFrame);
        float innerStroke = 1.0 - smoothstep(0.35, 1.15, dInnerFrame);
        paperColor = mix(paperColor, u_InkColor.rgb, outerStroke * 0.34);
        paperColor = mix(paperColor, u_InkColor.rgb, innerStroke * 0.20);

        // Tiny ornamental diamond studs in the 4 inner frame corners
        vec2 cornerOffset = abs(local - frameCenter) - (innerFrameHalf - vec2(7.0, 7.0));
        float dDiamond = abs(cornerOffset.x) + abs(cornerOffset.y) - 3.6;
        float diamondMask = 1.0 - smoothstep(-aa * 0.6, aa * 0.6, dDiamond);
        paperColor = mix(paperColor, u_InkColor.rgb, diamondMask * 0.38);

        // Faint ruled manuscript lines aligned beneath the 5 struct code lines
        if (local.x > 26.0 && local.x < w - 26.0 && local.y > 46.0 && local.y < 260.0) {
            float lineAlpha = 0.0;
            for (int i = 0; i < 5; ++i) {
                float ruleY = 76.0 + float(i) * 42.0;
                float dRule = abs(local.y - ruleY);
                lineAlpha = max(lineAlpha, 1.0 - smoothstep(0.35, 1.1, dRule));
            }
            float hFade = smoothstep(26.0, 44.0, local.x) * smoothstep(w - 26.0, w - 44.0, local.x);
            paperColor = mix(paperColor, u_InkColor.rgb, lineAlpha * hFade * 0.13);
        }

        // Ornamental horizontal filigree divider below the code block
        float divY = 278.0;
        float dDiv = abs(local.y - divY);
        float divStroke = 1.0 - smoothstep(0.4, 1.2, dDiv);
        float divFade = smoothstep(34.0, 96.0, local.x) * smoothstep(w - 34.0, w - 96.0, local.x);
        float divDiamond = 1.0 - smoothstep(-aa * 0.6, aa * 0.6, abs(local.x - w * 0.5) + abs(local.y - divY) - 4.5);
        paperColor = mix(paperColor, u_InkColor.rgb, max(divStroke * divFade * 0.28, divDiamond * 0.42));

        accum = blendOver(vec4(clamp(paperColor, 0.0, 1.0), paperMask * u_PaperColor.a), accum);

        // 3. Embossed crimson wax seal in the lower-right corner of the parchment
        vec2 sealCenter = vec2(w - 56.0, h - 62.0);
        vec2 sealRel = local - sealCenter;
        float sealAngle = atan(sealRel.y, sealRel.x);
        float scallop = sin(sealAngle * 7.0 + 0.4) * 1.15 + cos(sealAngle * 11.0 - 0.8) * 0.65;
        float dSeal = length(sealRel) - (19.5 + scallop);

        vec2 sealShRel = local - (sealCenter + vec2(3.0, 4.0));
        float dSealShadow = length(sealShRel) - 20.5;
        float sealShT = clamp(1.0 - max(dSealShadow, 0.0) / 8.0, 0.0, 1.0);
        if (sealShT > 0.001) {
            accum = blendOver(vec4(u_ShadowColor.rgb * 0.35, sealShT * sealShT * 0.42 * paperMask), accum);
        }

        float sealMask = 1.0 - smoothstep(-aa, aa, dSeal);
        if (sealMask > 0.001) {
            float r = length(sealRel);
            vec2 dir = r > 0.001 ? (sealRel / r) : vec2(0.0, -1.0);
            float lit = dot(dir, normalize(vec2(-0.60, -0.80)));

            // Raised outer wax rim + recessed stamped inner disc
            float rimLip = smoothstep(11.0, 15.5, r) * smoothstep(21.0, 16.5, r);
            float innerDisc = smoothstep(14.0, 12.2, r);
            vec3 wax = u_SealColor.rgb * (0.94 + lit * 0.20);
            wax *= (1.0 - innerDisc * 0.14);
            wax += vec3(1.0, 0.86, 0.82) * max(lit, 0.0) * rimLip * 0.28;
            wax *= (1.0 + min(lit, 0.0) * rimLip * 0.32);

            // Stamped inner ring and tiny diamond sigil
            float innerRing = 1.0 - smoothstep(0.6, 1.6, abs(r - 12.8));
            float sigil = 1.0 - smoothstep(-0.7, 0.7, abs(sealRel.x) + abs(sealRel.y) - 5.2);
            float sigilHole = 1.0 - smoothstep(-0.7, 0.7, abs(sealRel.x) + abs(sealRel.y) - 2.4);
            float emblem = max(innerRing * 0.6, max(sigil - sigilHole, 0.0));
            wax += vec3(1.0, 0.78, 0.74) * emblem * (0.14 + max(lit, 0.0) * 0.14);

            // Crisp glossy wax specular highlight near upper-left rim
            float waxSpec = smoothstep(6.0, 0.0, length(sealRel - vec2(-7.0, -8.5)));
            wax += vec3(1.0, 0.92, 0.90) * waxSpec * 0.26;

            float sealEdgeDark = 1.0 - smoothstep(0.0, 2.0, max(-dSeal, 0.0));
            wax *= (1.0 - sealEdgeDark * 0.26);

            accum = blendOver(vec4(clamp(wax, 0.0, 1.0), sealMask * paperMask), accum);
        }
    }

    // 4. Turned wooden rods & brass finials protruding from top and bottom rolls
    float finialMask = 1.0 - smoothstep(-aa, aa, dFinials);
    if (finialMask > 0.001) {
        float activeRollY = dTopFinial < dBotFinial ? topRollY : botRollY;
        float ny = clamp((local.y - activeRollY) / 7.0, -1.0, 1.0);
        float nz = sqrt(max(1.0 - ny * ny * 0.85, 0.08));
        vec3 N = normalize(vec3(0.0, ny * 0.85, nz));
        vec3 L = normalize(vec3(-0.30, -0.74, 0.64));
        vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));

        float diff = clamp(dot(N, L), 0.0, 1.0);
        float specBase = max(dot(N, H), 0.0);
        float spec = specBase > 0.0001 ? pow(specBase, 18.0) : 0.0;

        float symX = abs(local.x - w * 0.5);
        bool isKnob = symX > (w * 0.5 + 12.5);
        vec3 finialBase = isKnob ? (u_RollColor.rgb * vec3(1.08, 0.96, 0.76)) : (u_ShadowColor.rgb * 1.15);
        vec3 finialColor = finialBase * (0.52 + diff * 0.68) + vec3(1.0, 0.95, 0.84) * spec * (isKnob ? 0.42 : 0.22);
        float finRim = 1.0 - smoothstep(0.0, 1.6, max(-dFinials, 0.0));
        finialColor *= (1.0 - finRim * 0.25);

        accum = blendOver(vec4(clamp(finialColor, 0.0, 1.0), finialMask), accum);
    }

    // 5. 3D cylindrical parchment rolls at top & bottom of the scroll
    float rollMask = 1.0 - smoothstep(-aa, aa, dRolls);
    if (rollMask > 0.001) {
        float activeRollY = dTopRoll < dBotRoll ? topRollY : botRollY;
        float ny = clamp((local.y - activeRollY) / 12.5, -1.0, 1.0);
        float nz = sqrt(max(1.0 - ny * ny * 0.82, 0.08));
        vec3 N = normalize(vec3(0.0, ny * 0.84, nz));
        vec3 L = normalize(vec3(-0.26, -0.76, 0.66));
        vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));

        float diff = clamp(dot(N, L), 0.0, 1.0);
        float specBase = max(dot(N, H), 0.0);
        float spec = specBase > 0.0001 ? pow(specBase, 12.0) : 0.0;

        float rollGrain = (valueNoise(vec2(local.x * 0.06, local.y * 0.24)) - 0.5) * 0.06;
        vec3 rollBase = mix(u_RollColor.rgb, u_PaperColor.rgb, 0.34);
        vec3 rollColor = rollBase * (0.58 + diff * 0.60 + rollGrain);
        rollColor += vec3(1.0, 0.97, 0.90) * spec * 0.22;

        // Subtle horizontal parchment wrap seam along the front of the roll
        float seamY = dTopRoll < dBotRoll ? (topRollY + 5.5) : (botRollY - 5.5);
        float seamLine = 1.0 - smoothstep(0.0, 1.8, abs(local.y - seamY));
        rollColor *= (1.0 - seamLine * 0.16);

        // Tightly rolled dark end bands near the left/right edges of the cylinder
        float endDist = min(abs(local.x - (-8.0)), abs(local.x - (w + 8.0)));
        float endShade = 1.0 - smoothstep(0.0, 10.0, endDist);
        rollColor *= (1.0 - endShade * 0.22);

        // Crisp dark outline at outer silhouette
        float rollEdgeDark = 1.0 - smoothstep(0.0, 1.8, max(-dRolls, 0.0));
        rollColor *= (1.0 - rollEdgeDark * 0.24);

        accum = blendOver(vec4(clamp(rollColor, 0.0, 1.0), rollMask * u_RollColor.a), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
