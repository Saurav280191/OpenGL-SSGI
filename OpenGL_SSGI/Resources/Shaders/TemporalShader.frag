/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : TemporalShader.frag
 * Description : Temporal accumulation: depth reprojection, plane-distance disocclusion, variance-clamped history, Karis-weighted blend.
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

uniform sampler2D u_CurrentSSGI;
uniform sampler2D u_HistorySSGI;
uniform sampler2D u_Depth;
uniform sampler2D u_HistoryDepth;
uniform sampler2D u_Normal;

uniform mat4 u_PrevViewProj;
uniform mat4 u_InvViewProjMatrix;
uniform mat4 u_PrevInvViewProjMatrix;

uniform float u_Alpha;
uniform float u_DepthDiffThreshold;
uniform float u_ClampGamma;

uniform float u_OutlierScale;

in vec2 v_TexCoord;
out vec3 FragColor;

vec3 ReconstructWorld(vec2 uv, float depth, mat4 invVP)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = invVP * clip;
    return world.xyz / world.w;
}

float Luminance(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

void main()
{
    vec2 uv = v_TexCoord;

    float currentDepth = texture(u_Depth, uv).r;
    
    if (currentDepth >= 1.0)
    {
        FragColor = vec3(0.0);
        return;
    }

    vec3 current = texture(u_CurrentSSGI, uv).rgb;

    // Camera reprojection: where was this surface last frame?
    vec3 worldPos = ReconstructWorld(uv, currentDepth, u_InvViewProjMatrix);
    vec4 prevClip = u_PrevViewProj * vec4(worldPos, 1.0);
    vec2 prevUV   = (prevClip.xy / prevClip.w) * 0.5 + 0.5;

    bool validHistory = false;
    vec3 history = vec3(0.0);

    if (all(greaterThanEqual(prevUV, vec2(0.0))) && all(lessThanEqual(prevUV, vec2(1.0))))
    {
        // Disocclusion: is the history pixel the same surface?
        float historyDepth = texture(u_HistoryDepth, prevUV).r;
        vec3  historyWorld = ReconstructWorld(prevUV, historyDepth, u_PrevInvViewProjMatrix);
        vec3  N         = normalize(texture(u_Normal, uv).xyz);
        float planeDist = abs(dot(historyWorld - worldPos, N));

        if (planeDist <= u_DepthDiffThreshold)
        {
            history = texture(u_HistorySSGI, prevUV).rgb;
            validHistory = true;
        }
    }

    vec2 texel = 1.0 / vec2(textureSize(u_CurrentSSGI, 0));
    vec3 m1 = vec3(0.0);
    vec3 m2 = vec3(0.0);

    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            vec3 s = texture(u_CurrentSSGI, uv + vec2(x, y) * texel).rgb;
            m1 += s;
            m2 += s * s;
        }
    }

    m1 /= 9.0;
    m2 /= 9.0;
    vec3 sigma = sqrt(max(m2 - m1 * m1, vec3(0.0)));

    if (validHistory && dot(sigma, sigma) > 1e-8)
    {
        vec3 boxMin = m1 - u_ClampGamma * sigma;
        vec3 boxMax = m1 + u_ClampGamma * sigma;
        history = clamp(history, boxMin, boxMax);
    }

    float alpha = validHistory ? u_Alpha : 1.0;

    // Karis weighting: compress bright outliers before blending, then expand back
    vec3 currentW = current / (1.0 + Luminance(current) / u_OutlierScale);
    vec3 historyW = history / (1.0 + Luminance(history) / u_OutlierScale);
    vec3 blended  = mix(historyW, currentW, alpha);

    FragColor = blended / max(1.0 - Luminance(blended) / u_OutlierScale, 1e-4);
}
