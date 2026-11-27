/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : TemporalShader.frag
 * Description : Shader to handle Temporal accumulation pass
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

uniform sampler2D u_CurrentSSGI;
uniform sampler2D u_HistorySSGI;
uniform sampler2D u_Depth;
uniform sampler2D u_HistoryDepth;
uniform sampler2D u_MotionVec;
uniform sampler2D u_Variance;

uniform mat4 u_PrevViewProj;
uniform mat4 u_InvViewProjMatrix;

uniform float u_Alpha;
uniform float u_DepthDiffThreshold;
uniform float u_ClampEpsilon;

in vec2 v_TexCoord;
out vec3 FragColor;

vec3 ReconstructWorld(vec2 uv, float depth, mat4 invVP)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = invVP * clip;
    return world.xyz / world.w;
}

void main()
{
    vec2 uv = v_TexCoord;

    float currentDepth = texture(u_Depth, uv).r;
    vec3 current = texture(u_CurrentSSGI, uv).rgb;

    vec2 motion = texture(u_MotionVec, uv).xy;
    vec2 prevUV_fromMotion = uv - motion;

    vec3 worldPos = ReconstructWorld(uv, currentDepth, u_InvViewProjMatrix);
    vec4 prevClip = u_PrevViewProj * vec4(worldPos, 1.0);
    prevClip /= prevClip.w;
    vec2 prevUV_fromWorld = prevClip.xy * 0.5 + 0.5;

    bool motionValid = all(greaterThanEqual(prevUV_fromMotion, vec2(0.0))) &&
                       all(lessThanEqual(prevUV_fromMotion, vec2(1.0)));

    vec2 prevUV = motionValid ? prevUV_fromMotion : prevUV_fromWorld;

    bool validHistory = false;
    vec3 history = vec3(0.0);

    if (all(greaterThanEqual(prevUV, vec2(0.0))) &&
        all(lessThanEqual(prevUV, vec2(1.0))))
    {
        float historyDepth = texture(u_HistoryDepth, prevUV).r;
        if (abs(historyDepth - currentDepth) <= u_DepthDiffThreshold)
        {
            history = texture(u_HistorySSGI, prevUV).rgb;
            validHistory = true;
        }
    }

    vec2 texel = 1.0 / vec2(textureSize(u_CurrentSSGI, 0));
    vec3 minN = vec3(1e9);
    vec3 maxN = vec3(-1e9);

    for (int y = -1; y <= 1; y++)
    for (int x = -1; x <= 1; x++)
    {
        vec3 s = texture(u_CurrentSSGI, uv + vec2(x, y) * texel).rgb;
        minN = min(minN, s);
        maxN = max(maxN, s);
    }

    float var = texture(u_Variance, uv).r;
    float scaledEps = u_ClampEpsilon * (1.0 + var * 4.0);

    float alpha = validHistory ? u_Alpha : 1.0;
    vec3 color = mix(history, current, alpha);

    color = clamp(color, minN - scaledEps, maxN + scaledEps);

    FragColor = color;
}
