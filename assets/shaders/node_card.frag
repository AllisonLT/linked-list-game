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

uniform vec4 u_CardRect;
uniform vec3 u_DockCircle;
uniform vec3 u_SocketCircle;
uniform vec4 u_CardColor;
uniform vec4 u_GlowColor;
uniform float u_GlowRadius;
uniform vec4 u_SocketGlowColor;
uniform float u_SocketGlowRadius;
uniform float u_Elevation;

const float CORNER_RADIUS = 12.0;
const float CARD_THICKNESS = 7.0;
const float BEVEL_WIDTH = 12.0;

float sdRoundedBox(vec2 p, vec2 halfSize, float radius) {
    vec2 q = abs(p) - (halfSize - vec2(radius));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}

float sdNodeCard(vec2 p) {
    vec2 cardCenter = u_CardRect.xy + u_CardRect.zw * 0.5;
    vec2 cardHalf = u_CardRect.zw * 0.5;
    float dBox = sdRoundedBox(p - cardCenter, cardHalf, CORNER_RADIUS);
    float dDock = length(p - u_DockCircle.xy) - u_DockCircle.z;
    float dCard = max(dBox, -dDock);
    float dSocket = length(p - u_SocketCircle.xy) - u_SocketCircle.z;
    return min(dCard, dSocket);
}

vec2 estimateNormal(vec2 p) {
    const float eps = 1.5;
    float dx = sdNodeCard(p + vec2(eps, 0.0)) - sdNodeCard(p - vec2(eps, 0.0));
    float dy = sdNodeCard(p + vec2(0.0, eps)) - sdNodeCard(p - vec2(0.0, eps));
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
    float dTop = sdNodeCard(p);
    float dBase = sdNodeCard(p - vec2(0.0, CARD_THICKNESS));
    float dUnion = min(dTop, dBase);
    float aa = max(fwidth(dTop), 0.75);

    vec4 accum = vec4(0.0);

    // 1. Soft grounded 3D drop shadow (expands and softens when lifted/dragged)
    vec2 shadowOffset = mix(vec2(6.0, 12.0), vec2(12.0, 20.0), u_Elevation);
    float shadowSoftness = mix(18.0, 28.0, u_Elevation);
    float dShadow = sdNodeCard(p - shadowOffset);
    float shadowT = clamp(1.0 - max(dShadow + 2.0, 0.0) / shadowSoftness, 0.0, 1.0);
    float shadowAlpha = shadowT * shadowT * mix(0.36, 0.44, u_Elevation);
    if (shadowAlpha > 0.001) {
        accum = blendOver(vec4(0.03, 0.05, 0.10, shadowAlpha), accum);
    }

    // 2. Smooth gradient card glow (hover / selected / tape target)
    if (u_GlowColor.a > 0.001 && u_GlowRadius > 0.5) {
        float g = clamp(1.0 - max(dUnion, 0.0) / u_GlowRadius, 0.0, 1.0);
        if (g > 0.0001) {
            float glowAlpha = (pow(g, 1.8) * 0.65 + pow(g, 4.2) * 0.55) * u_GlowColor.a;
            glowAlpha = clamp(glowAlpha, 0.0, 1.0);
            if (glowAlpha > 0.001) {
                vec3 glowRgb = mix(u_GlowColor.rgb, vec3(1.0), pow(g, 4.5) * 0.35);
                accum = blendOver(vec4(glowRgb, glowAlpha), accum);
            }
        }
    }

    // 3. Smooth gradient output-socket glow (tape source)
    if (u_SocketGlowColor.a > 0.001 && u_SocketGlowRadius > 0.5) {
        float dSockTop = length(p - u_SocketCircle.xy) - u_SocketCircle.z;
        float dSockBase = length(p - vec2(0.0, CARD_THICKNESS) - u_SocketCircle.xy) - u_SocketCircle.z;
        float dSockUnion = min(dSockTop, dSockBase);
        float sg = clamp(1.0 - max(dSockUnion, 0.0) / u_SocketGlowRadius, 0.0, 1.0);
        if (sg > 0.0001) {
            float sockGlowAlpha = (pow(sg, 1.7) * 0.68 + pow(sg, 4.0) * 0.55) * u_SocketGlowColor.a;
            sockGlowAlpha = clamp(sockGlowAlpha, 0.0, 1.0);
            if (sockGlowAlpha > 0.001) {
                vec3 sockGlowRgb = mix(u_SocketGlowColor.rgb, vec3(1.0), pow(sg, 4.2) * 0.38);
                accum = blendOver(vec4(sockGlowRgb, sockGlowAlpha), accum);
            }
        }
    }

    // 4. Extruded 3D side wall (physical slab thickness)
    float baseMask = 1.0 - smoothstep(-aa, aa, dBase);
    if (baseMask > 0.001) {
        float horizT = clamp((p.x - u_CardRect.x) / (u_CardRect.z + u_SocketCircle.z), 0.0, 1.0);
        vec3 sideColor = u_CardColor.rgb * vec3(0.45, 0.47, 0.55) * mix(1.08, 0.82, horizT);
        float bottomCrease = smoothstep(2.5, 0.0, max(-dBase, 0.0));
        sideColor *= (1.0 - bottomCrease * 0.25);
        if (u_GlowColor.a > 0.001) {
            sideColor = mix(sideColor, u_GlowColor.rgb, 0.22 * u_GlowColor.a);
        }
        accum = blendOver(vec4(sideColor, baseMask * u_CardColor.a), accum);
    }

    // 5. Main 3D top face with directional lighting, beveled rim, gloss sheen, and socket ring
    float topMask = 1.0 - smoothstep(-aa, aa, dTop);
    if (topMask > 0.001) {
        vec2 uv = clamp((p - u_CardRect.xy) / u_CardRect.zw, 0.0, 1.0);
        float diagGrad = (uv.x * 0.45 + uv.y * 0.55) - 0.5;
        vec3 faceColor = u_CardColor.rgb * (1.0 - diagGrad * 0.22);

        // Subtle top-left satin specular sheen
        float sheen = smoothstep(0.68, 0.0, uv.x * 0.42 + uv.y * 0.88);
        faceColor = mix(faceColor, vec3(1.0), sheen * sheen * 0.14);

        // 3D beveled edge lighting from SDF gradient
        float edgeDist = max(-dTop, 0.0);
        float bevelT = smoothstep(BEVEL_WIDTH, 0.0, edgeDist);
        vec2 grad = estimateNormal(p);
        vec3 N = normalize(vec3(grad * bevelT * 0.78, 1.0));
        vec3 L = normalize(vec3(-0.55, -0.78, 0.90));
        vec3 H = normalize(L + vec3(0.0, 0.0, 1.0));

        float diffuseDelta = dot(N, L) - L.z;
        faceColor += vec3(1.0) * max(diffuseDelta, 0.0) * 0.42 * bevelT;
        faceColor *= 1.0 + min(diffuseDelta, 0.0) * 0.52 * bevelT;

        float specBase = max(dot(N, H), 0.0);
        float spec = specBase > 0.0001 ? pow(specBase, 26.0) * bevelT : 0.0;
        faceColor += vec3(1.0) * spec * 0.36;

        // Crisp top-left edge catchlight
        float rimT = smoothstep(2.2, 0.0, edgeDist);
        float rimLit = clamp(dot(grad, normalize(vec2(-0.55, -0.78))), 0.0, 1.0);
        faceColor = mix(faceColor, vec3(1.0), rimT * rimLit * 0.32);

        // Molded circular connector ring on the protruding next output socket
        float distFromSocket = length(p - u_SocketCircle.xy);
        float ringRadius = u_SocketCircle.z - 6.5;
        float ringDist = abs(distFromSocket - ringRadius);
        if (distFromSocket < u_SocketCircle.z - 2.0 && ringDist < 2.2) {
            vec2 sockDir = (p - u_SocketCircle.xy) / max(distFromSocket, 0.001);
            float sockLit = dot(sockDir, normalize(vec2(-0.55, -0.78)));
            float ringStrength = smoothstep(2.2, 0.0, ringDist);
            faceColor = mix(
                faceColor,
                sockLit > 0.0 ? vec3(1.0) : faceColor * 0.62,
                ringStrength * (sockLit > 0.0 ? 0.16 : 0.24));
        }

        // Subtle luminous rim wrap from active glow
        if (u_GlowColor.a > 0.001) {
            float rimWrap = smoothstep(11.0, 0.0, edgeDist);
            faceColor = mix(
                faceColor,
                mix(u_GlowColor.rgb, vec3(1.0), 0.30),
                rimWrap * 0.42 * u_GlowColor.a);
        }
        if (u_SocketGlowColor.a > 0.001) {
            float dSock = distFromSocket - u_SocketCircle.z;
            float sockRimWrap = smoothstep(10.0, 0.0, max(-dSock, 0.0)) * step(dSock, 0.5);
            faceColor = mix(
                faceColor,
                mix(u_SocketGlowColor.rgb, vec3(1.0), 0.35),
                sockRimWrap * 0.48 * u_SocketGlowColor.a);
        }

        faceColor = clamp(faceColor, 0.0, 1.0);
        accum = blendOver(vec4(faceColor, topMask * u_CardColor.a), accum);
    }

    if (accum.a <= 0.0005) {
        discard;
    }
    fragmentColor = vec4(accum.rgb / accum.a, accum.a);
}
