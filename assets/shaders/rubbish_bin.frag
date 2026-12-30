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

uniform vec4 u_BinRect;    // body top-left x, body top y, top width, body height
uniform vec4 u_BodyColor;  // theme.workbench.rubbishBin.body
uniform vec4 u_LidColor;   // theme.workbench.rubbishBin.lid
uniform vec4 u_DetailColor;// theme.workbench.rubbishBin.detail
uniform vec4 u_GlowColor;  // theme.workbench.toolbox.errorGlow (rgb) + intensity (a)
uniform float u_OpenAmount;// 0.0 closed .. 1.0 hinged open

float dot2(vec2 v) {
    return dot(v, v);
}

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

float sdRoundedBox(vec2 p, vec2 halfSize, float radius) {
    float r = min(radius, min(halfSize.x, halfSize.y));
    vec2 q = abs(p) - (halfSize - vec2(r));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float sdTrapezoid(vec2 p, float rTop, float rBot, float he) {
    vec2 k1 = vec2(rBot, he);
    vec2 k2 = vec2(rBot - rTop, 2.0 * he);
    p.x = abs(p.x);
    vec2 ca = vec2(p.x - min(p.x, (p.y < 0.0) ? rTop : rBot), abs(p.y) - he);
    vec2 cb = p - k1 + k2 * clamp(dot(k1 - p, k2) / dot2(k2), 0.0, 1.0);
    float s = (cb.x < 0.0 && ca.y < 0.0) ? -1.0 : 1.0;
    return s * sqrt(min(dot2(ca), dot2(cb)));
}

vec4 blendOver(vec4 src, vec4 dstPremul) {
    vec3 rgb = src.rgb * src.a + dstPremul.rgb * (1.0 - src.a);
    float a = src.a + dstPremul.a * (1.0 - src.a);
    return vec4(rgb, a);
}

vec3 shadeBrushedMetal(vec3 baseColor, float nx, float brushedCoordY, float glowWrap, vec3 glowRgb) {
    float clampedNx = clamp(nx, -1.0, 1.0);
    float nz = sqrt(max(1.0 - clampedNx * clampedNx * 0.78, 0.06));
    vec3 N = normalize(vec3(clampedNx * 0.88, -0.10, nz));
    vec3 L = normalize(vec3(-0.56, -0.34, 0.84));
    vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));
    vec3 Lrim = normalize(vec3(0.84, 0.10, 0.44));

    float diff = clamp(dot(N, L), 0.0, 1.0);
    float rimDiff = clamp(dot(N, Lrim), 0.0, 1.0);
    float specBase = max(dot(N, H), 0.0);
    float specTight = specBase > 0.0001 ? pow(specBase, 22.0) : 0.0;
    float specBroad = specBase > 0.0001 ? pow(specBase, 5.0) : 0.0;

    // Fine brushed-steel horizontal sheen streaks
    float brush = (valueNoise(vec2(clampedNx * 6.0, brushedCoordY * 0.65)) - 0.5) * 0.07;

    // Subtle cool sky reflection on left, deeper metallic core on right
    vec3 color = baseColor * (0.64 + diff * 0.58 + rimDiff * 0.14 + brush);
    color += mix(baseColor, vec3(0.88, 0.94, 1.0), 0.65) * specBroad * 0.16;
    color += vec3(0.95, 0.98, 1.0) * specTight * 0.34;
    color = mix(color, mix(glowRgb, vec3(1.0), 0.25), glowWrap);
    return clamp(color, 0.0, 1.0);
}

void main() {
    float centerX = u_BinRect.x + u_BinRect.z * 0.5;
    float topY = u_BinRect.y;
    float halfTopW = u_BinRect.z * 0.5;
    float halfBotW = halfTopW * 0.84;
    float bodyH = u_BinRect.w;

    vec2 local = v_CanvasPos - vec2(centerX, topY);
    float aa = max(fwidth(local.x), 0.85);

    // Tapered body SDF + rolled top collar + bottom foot ring
    const float bodyCorner = 6.0;
    float dBodyCore = sdTrapezoid(
        local - vec2(0.0, bodyH * 0.5),
        halfTopW - bodyCorner,
        halfBotW - bodyCorner,
        bodyH * 0.5 - bodyCorner) - bodyCorner;
    float dTopCollar = sdRoundedBox(local - vec2(0.0, 5.0), vec2(halfTopW + 5.5, 6.0), 3.0);
    float dBotFoot = sdRoundedBox(local - vec2(0.0, bodyH - 4.0), vec2(halfBotW + 2.5, 5.5), 3.0);
    float dBody = min(dBodyCore, min(dTopCollar, dBotFoot));

    // Hinged lid + hollow D-arch handle (pivots smoothly upward from left hinge)
    vec2 hinge = vec2(-(halfTopW + 10.0), -2.0);
    float openAngle = u_OpenAmount * 0.23;
    float c = cos(openAngle);
    float s = sin(openAngle);
    vec2 relHinge = local - hinge;
    vec2 qLid = vec2(c * relHinge.x - s * relHinge.y, s * relHinge.x + c * relHinge.y) + hinge;

    float dLidSlab = sdRoundedBox(qLid - vec2(0.0, -8.5), vec2(halfTopW + 11.5, 8.5), 4.0);
    float dLidDome = sdRoundedBox(qLid - vec2(0.0, -16.5), vec2(halfTopW * 0.72, 3.5), 2.5);
    float dHandleOuter = sdRoundedBox(qLid - vec2(0.0, -24.0), vec2(31.0, 8.5), 5.0);
    float dHandleInner = sdRoundedBox(qLid - vec2(0.0, -21.5), vec2(21.5, 5.5), 3.0);
    float dHandle = max(dHandleOuter, -dHandleInner);
    float dLid = min(min(dLidSlab, dLidDome), dHandle);

    float dAll = min(dBody, dLid);

    vec4 accum = vec4(0.0);

    // 1. Grounded soft elliptical floor shadow under the bin
    vec2 shadowPos = (local - vec2(5.0, bodyH + 4.0)) / vec2(halfBotW + 22.0, 14.0);
    float shadowDist = length(shadowPos);
    float floorShadowT = clamp(1.0 - max(shadowDist - 0.55, 0.0) / 0.55, 0.0, 1.0);
    float floorShadowAlpha = floorShadowT * floorShadowT * 0.42;
    if (floorShadowAlpha > 0.001) {
        accum = blendOver(vec4(0.03, 0.05, 0.09, floorShadowAlpha), accum);
    }

    // Soft side drop shadow behind the whole bin
    float dSideShadow = sdTrapezoid(
        (local - vec2(8.0, bodyH * 0.5 + 8.0)),
        halfTopW - bodyCorner,
        halfBotW - bodyCorner,
        bodyH * 0.5 - bodyCorner) - bodyCorner;
    float sideShadowT = clamp(1.0 - max(dSideShadow + 1.0, 0.0) / 20.0, 0.0, 1.0);
    float sideShadowAlpha = sideShadowT * sideShadowT * 0.24;
    if (sideShadowAlpha > 0.001) {
        accum = blendOver(vec4(0.03, 0.05, 0.09, sideShadowAlpha), accum);
    }

    // 2. Smooth dual-lobe gradient danger glow hugging the bin & opening lid
    if (u_GlowColor.a > 0.001) {
        const float glowRadius = 34.0;
        float g = clamp(1.0 - max(dAll, 0.0) / glowRadius, 0.0, 1.0);
        if (g > 0.0001) {
            float glowAlpha = (pow(g, 1.8) * 0.65 + pow(g, 4.0) * 0.52) * u_GlowColor.a;
            glowAlpha = clamp(glowAlpha, 0.0, 1.0);
            if (glowAlpha > 0.001) {
                vec3 glowRgb = mix(u_GlowColor.rgb, vec3(1.0, 0.85, 0.80), pow(g, 4.2) * 0.32);
                accum = blendOver(vec4(glowRgb, glowAlpha), accum);
            }
        }
    }

    // 3. Dark recessed interior mouth (visible as the hinged lid opens)
    if (u_OpenAmount > 0.01) {
        vec2 mouthPos = (local - vec2(0.0, 0.0)) / vec2(halfTopW + 1.0, 12.0);
        float dMouth = (length(mouthPos) - 1.0) * 12.0;
        float mouthMask = 1.0 - smoothstep(-aa, aa, dMouth);
        if (mouthMask > 0.001) {
            float depthGrad = clamp(1.0 - length(mouthPos), 0.0, 1.0);
            vec3 cavityColor = mix(u_LidColor.rgb * 0.28, vec3(0.04, 0.05, 0.07), depthGrad);
            // Warm crimson inner glow rising from inside the open bin
            cavityColor = mix(cavityColor, u_GlowColor.rgb * 0.85, depthGrad * 0.55 * u_GlowColor.a);
            accum = blendOver(vec4(cavityColor, mouthMask), accum);
        }
    }

    // 4. Tapered brushed-metal bin body with 3D fluted ribs & rolled rims
    float bodyMask = 1.0 - smoothstep(-aa, aa, dBody);
    if (bodyMask > 0.001) {
        float tY = clamp(local.y / max(bodyH, 1.0), 0.0, 1.0);
        float halfWAtY = mix(halfTopW, halfBotW, tY);
        float nx = clamp(local.x / max(halfWAtY, 1.0), -1.0, 1.0);

        float edgeDist = max(-dBody, 0.0);
        float glowRim = u_GlowColor.a * smoothstep(10.0, 0.0, edgeDist) * 0.34;
        vec3 metalColor = shadeBrushedMetal(u_BodyColor.rgb, nx, local.y, glowRim, u_GlowColor.rgb);

        // Raised metallic top collar & bottom foot bands
        float collarMask = 1.0 - smoothstep(-aa, aa, dTopCollar);
        float footMask = 1.0 - smoothstep(-aa, aa, dBotFoot);
        if (collarMask > 0.001) {
            vec3 collarColor = shadeBrushedMetal(u_DetailColor.rgb * 0.92, nx, local.y, glowRim, u_GlowColor.rgb);
            float topBevel = 1.0 - smoothstep(0.0, 3.0, abs(local.y));
            collarColor += vec3(0.95, 0.98, 1.0) * topBevel * 0.16;
            metalColor = mix(metalColor, collarColor, collarMask);
        }
        if (footMask > 0.001) {
            vec3 footColor = shadeBrushedMetal(u_LidColor.rgb * 1.10, nx, local.y, glowRim, u_GlowColor.rgb);
            metalColor = mix(metalColor, footColor, footMask);
        }

        // Three 3D stamped vertical fluted ribs tapering along the bin
        float ribTop = 26.0;
        float ribBot = bodyH - 20.0;
        float ribHalfH = (ribBot - ribTop) * 0.5;
        float ribCenterY = (ribTop + ribBot) * 0.5;
        float ribCenterOffset = halfWAtY * 0.44;
        float ribHalfW = 6.2;

        float dRibLeft = sdRoundedBox(local - vec2(-ribCenterOffset, ribCenterY), vec2(ribHalfW, ribHalfH), 5.0);
        float dRibMid = sdRoundedBox(local - vec2(0.0, ribCenterY), vec2(ribHalfW, ribHalfH), 5.0);
        float dRibRight = sdRoundedBox(local - vec2(ribCenterOffset, ribCenterY), vec2(ribHalfW, ribHalfH), 5.0);
        float dRib = min(dRibLeft, min(dRibMid, dRibRight));

        // Pick local X relative to the nearest rib center for crisp 3D flute beveling
        float nearestCenterX = (dRibLeft <= dRibMid && dRibLeft <= dRibRight)
            ? -ribCenterOffset
            : (dRibRight < dRibMid ? ribCenterOffset : 0.0);
        float ribRelX = (local.x - nearestCenterX) / ribHalfW;

        float ribMask = 1.0 - smoothstep(-aa, aa, dRib);
        if (ribMask > 0.001) {
            vec3 ribBase = shadeBrushedMetal(u_DetailColor.rgb, nx, local.y, glowRim * 0.6, u_GlowColor.rgb);
            // Recessed groove shadow on left, caught metallic highlight on right
            float grooveShade = mix(0.68, 1.22, clamp(ribRelX * 0.5 + 0.5, 0.0, 1.0));
            float topRecess = 1.0 - smoothstep(0.0, 9.0, local.y - ribTop);
            ribBase *= grooveShade * (1.0 - topRecess * 0.18);
            metalColor = mix(metalColor, clamp(ribBase, 0.0, 1.0), ribMask * 0.92);
        }

        // Soft recessed shadow cast by the lid overhang onto the upper body
        float overhangShadow = (1.0 - smoothstep(10.0, 28.0, local.y)) * (1.0 - u_OpenAmount * 0.78);
        metalColor *= (1.0 - overhangShadow * 0.34);

        // Subtle dark metallic border outline for crisp silhouette separation
        float bodyRimDark = 1.0 - smoothstep(0.0, 1.8, edgeDist);
        metalColor *= (1.0 - bodyRimDark * 0.22);

        accum = blendOver(vec4(clamp(metalColor, 0.0, 1.0), bodyMask * u_BodyColor.a), accum);
    }

    // 5. Hinged 3D metallic lid + arched handle
    float lidMask = 1.0 - smoothstep(-aa, aa, dLid);
    if (lidMask > 0.001) {
        float lidNx = clamp(qLid.x / (halfTopW + 12.0), -1.0, 1.0);
        float lidEdgeDist = max(-dLid, 0.0);
        float lidGlowRim = u_GlowColor.a * smoothstep(9.0, 0.0, lidEdgeDist) * 0.38;

        vec3 lidBase = (dHandle < dLidSlab && dHandle < dLidDome)
            ? u_DetailColor.rgb * 0.92
            : u_LidColor.rgb * 1.18;
        vec3 lidColor = shadeBrushedMetal(lidBase, lidNx, qLid.y, lidGlowRim, u_GlowColor.rgb);

        // Bright chamfer highlight along the top bevel of the lid slab
        float slabTopCatch = 1.0 - smoothstep(0.0, 3.2, abs(qLid.y + 16.5));
        float slabRimCatch = 1.0 - smoothstep(0.0, 2.8, abs(qLid.y + 16.0));
        lidColor += vec3(0.95, 0.98, 1.0) * max(slabTopCatch, slabRimCatch) * 0.14;

        // Subtle dark underside rim on lid
        float lidUnderside = smoothstep(-5.0, 0.0, qLid.y);
        lidColor *= (1.0 - lidUnderside * 0.25);

        float lidRimDark = 1.0 - smoothstep(0.0, 1.6, lidEdgeDist);
        lidColor *= (1.0 - lidRimDark * 0.20);

        accum = blendOver(vec4(clamp(lidColor, 0.0, 1.0), lidMask * u_LidColor.a), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
