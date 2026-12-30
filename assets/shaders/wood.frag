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

uniform vec4 u_Rect;           // x, y, width, height
uniform vec4 u_BaseColor;      // r, g, b, a
uniform vec4 u_WoodParams;     // grainStrength, plankCount, seed, cornerRadius
uniform vec4 u_LightingParams; // bevelWidth, innerShadow, dropShadow, verticalGrain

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
        p = rot * p * 2.02 + vec2(17.1, 31.7);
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

void main() {
    vec2 p = v_CanvasPos;
    vec2 rectCenter = u_Rect.xy + u_Rect.zw * 0.5;
    vec2 halfSize = u_Rect.zw * 0.5;
    float grainStrength = u_WoodParams.x;
    float plankCount = max(u_WoodParams.y, 1.0);
    float seed = u_WoodParams.z;
    float cornerRadius = u_WoodParams.w;
    float bevelWidth = u_LightingParams.x;
    float innerShadow = u_LightingParams.y;
    float dropShadow = u_LightingParams.z;
    bool verticalGrain = u_LightingParams.w > 0.5;

    float d = sdRoundedBox(p - rectCenter, halfSize, cornerRadius);
    float aa = max(fwidth(d), 0.75);

    vec4 accum = vec4(0.0);

    // 1. Optional grounded outer drop shadow
    if (dropShadow > 0.001) {
        vec2 shadowOffset = vec2(7.0, 11.0);
        float shadowSoftness = 18.0;
        float dShadow = sdRoundedBox((p - shadowOffset) - rectCenter, halfSize, cornerRadius);
        float shadowT = clamp(1.0 - max(dShadow + 1.0, 0.0) / shadowSoftness, 0.0, 1.0);
        float shadowAlpha = shadowT * shadowT * 0.34 * dropShadow;
        if (shadowAlpha > 0.001) {
            accum = blendOver(vec4(0.04, 0.05, 0.08, shadowAlpha), accum);
        }
    }

    // 2. Procedural wooden panel body
    float mask = 1.0 - smoothstep(-aa, aa, d);
    if (mask > 0.001) {
        vec2 local = p - u_Rect.xy;
        vec2 uv = clamp(local / max(u_Rect.zw, vec2(1.0)), 0.0, 1.0);

        // Optional plank partitioning along the board height
        float plankIndex = 0.0;
        float plankTone = 1.0;
        float seamShade = 1.0;
        float seamHighlight = 0.0;
        if (plankCount > 1.5) {
            float plankCoord = uv.y * plankCount;
            plankIndex = floor(clamp(plankCoord, 0.0, plankCount - 1.0));
            float plankFrac = fract(plankCoord);
            float plankHeight = u_Rect.w / plankCount;
            float distTop = plankFrac * plankHeight;
            float distBottom = (1.0 - plankFrac) * plankHeight;

            float plankRand = hash12(vec2(plankIndex + seed * 13.7, seed * 3.1 + 1.9));
            plankTone = mix(0.94, 1.06, plankRand);

            // Recessed carpenter plank seam between adjacent boards
            if (plankIndex > 0.5) {
                float topSeam = 1.0 - smoothstep(0.0, 2.2, distTop);
                seamShade *= (1.0 - topSeam * 0.24);
                float lipCatch = smoothstep(1.2, 2.4, distTop) * (1.0 - smoothstep(2.4, 5.0, distTop));
                seamHighlight += lipCatch * 0.07;
            }
            if (plankIndex < plankCount - 1.5) {
                float botSeam = 1.0 - smoothstep(0.0, 2.4, distBottom);
                seamShade *= (1.0 - botSeam * 0.30);
            }
        }

        // Grain coordinate system (unique per plank so boards never tile)
        vec2 grainPos = verticalGrain ? local.yx : local.xy;
        float plankOffsetX = hash12(vec2(plankIndex * 7.3 + seed, 4.2)) * 280.0;
        float plankOffsetY = hash12(vec2(plankIndex * 11.1 + seed, 9.7)) * 120.0;
        vec2 gp = grainPos + vec2(plankOffsetX, plankOffsetY);

        // Domain-warped organic wood growth rings
        float warpLow = fbm(vec2(gp.x * 0.0042, gp.y * 0.022));
        float warpDetail = fbm(vec2(gp.x * 0.011, gp.y * 0.048) + vec2(5.3, 2.1));

        // Subtle occasional natural wood knots
        vec2 knotCell = floor(vec2(gp.x / 360.0, gp.y / 115.0));
        float knotChance = hash12(knotCell + vec2(seed * 2.7, 11.3));
        float knotWarp = 0.0;
        float knotDark = 0.0;
        if (knotChance > 0.68) {
            vec2 knotCenter = (knotCell + vec2(
                0.25 + 0.5 * hash12(knotCell + 1.3),
                0.28 + 0.44 * hash12(knotCell + 7.9))) * vec2(360.0, 115.0);
            vec2 kd = (gp - knotCenter) / vec2(44.0, 15.0);
            float kDist = length(kd);
            float kFalloff = smoothstep(1.35, 0.0, kDist);
            knotWarp = kFalloff * kFalloff * 2.4;
            knotDark = smoothstep(0.65, 0.0, kDist) * 0.16;
        }

        float ringInput = gp.y * 0.105 + warpLow * 7.5 + warpDetail * 2.2 + knotWarp;
        float ringWave = sin(ringInput * 3.14159) * 0.5 + 0.5;
        // Sharper latewood dark veins, wider warm earlywood bands
        float latewood = smoothstep(0.55, 0.96, ringWave);
        float earlywood = smoothstep(0.05, 0.55, ringWave);

        // Fine horizontal wood fiber pores/micro-streaks
        float fineFiber = valueNoise(vec2(gp.x * 0.032, gp.y * 0.46)) - 0.5;
        float mediumStreaks = valueNoise(vec2(gp.x * 0.0085, gp.y * 0.18)) - 0.5;

        // Combine wood grain tonal modulation around 1.0
        float grainMod = 1.0;
        grainMod += (earlywood - 0.5) * 0.09 * grainStrength;
        grainMod -= latewood * 0.15 * grainStrength;
        grainMod += mediumStreaks * 0.08 * grainStrength;
        grainMod += fineFiber * 0.065 * grainStrength;
        grainMod -= knotDark * grainStrength;

        // Subtle warm/cool hue shift between earlywood and latewood veins
        vec3 warmTint = mix(vec3(1.03, 0.99, 0.94), vec3(0.90, 0.86, 0.83), latewood);
        vec3 color = u_BaseColor.rgb * warmTint * grainMod * plankTone * seamShade;
        color += vec3(1.0, 0.94, 0.84) * seamHighlight;

        // Overhead workshop lighting (warm subtle pool upper-left, gentle edge falloff)
        vec2 lightDist = (uv - vec2(0.42, 0.28)) * vec2(1.0, 1.15);
        float lightFalloff = clamp(1.0 - dot(lightDist, lightDist) * 0.42, 0.86, 1.06);
        color *= lightFalloff;

        // 3D beveled perimeter rim lighting
        if (bevelWidth > 0.5) {
            float edgeDist = max(-d, 0.0);
            float bevelT = smoothstep(bevelWidth, 0.0, edgeDist);
            if (bevelT > 0.001) {
                float dLeft = local.x;
                float dRight = u_Rect.z - local.x;
                float dTop = local.y;
                float dBottom = u_Rect.w - local.y;
                float minH = min(dLeft, dRight);
                float minV = min(dTop, dBottom);
                vec2 edgeNormal = (minH < minV)
                    ? vec2(dLeft < dRight ? -1.0 : 1.0, 0.0)
                    : vec2(0.0, dTop < dBottom ? -1.0 : 1.0);
                float lit = dot(edgeNormal, normalize(vec2(-0.58, -0.82)));
                color += vec3(1.0, 0.95, 0.86) * max(lit, 0.0) * 0.16 * bevelT;
                color *= 1.0 + min(lit, 0.0) * 0.24 * bevelT;
            }
        }

        // Soft inner ambient-occlusion shadow for recessed tabletop / tray interiors
        if (innerShadow > 0.001) {
            float aoTop = 1.0 - smoothstep(0.0, 18.0, local.y);
            float aoLeft = 1.0 - smoothstep(0.0, 16.0, local.x);
            float aoBottom = 1.0 - smoothstep(0.0, 10.0, u_Rect.w - local.y);
            float aoRight = 1.0 - smoothstep(0.0, 10.0, u_Rect.z - local.x);
            float ao = clamp(aoTop * 0.24 + aoLeft * 0.18 + aoBottom * 0.10 + aoRight * 0.10, 0.0, 0.36);
            color *= (1.0 - ao * innerShadow);
        }

        color = clamp(color, 0.0, 1.0);
        accum = blendOver(vec4(color, mask * u_BaseColor.a), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
