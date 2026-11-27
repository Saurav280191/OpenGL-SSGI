/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ATrousFilter.frag
 * Description : Edge-aware A-Trous wavelet filter (SVGF-style edge-stopping)
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

uniform sampler2D u_InputTex;
uniform sampler2D u_TextureNormal;
uniform sampler2D u_TextureDepth;

// Variance (r) produced by VarianceUpdate.frag
uniform sampler2D u_Variance;
uniform bool      u_UseVariance;

uniform vec2  u_ScreenSize;
uniform int   u_StepWidth;

// Edge-stopping parameters (SVGF-style)
uniform float u_SigmaL;   // Luminance: larger = more blur across brightness changes      (start ~4.0)
uniform float u_SigmaN;   // Normal:    power on dot(n, n'); larger = sharper normal edges (start ~128.0)
uniform float u_SigmaD;   // Depth:     relative depth tolerance; smaller = sharper edges  (start ~0.05)

uniform float u_Near;
uniform float u_Far;

// Luminance clamp: stops very bright samples from bleeding
uniform float u_MaxLuminance;   // e.g. 6.0
uniform float u_VarianceScale;  // e.g. 1.0

in vec2 v_TexCoord;
out vec3 FragColor;

// 1D B3-spline weights. 2D weight = k[|x|] * k[|y|]
// (same as the old 5x5 /256 table, just smaller)
const float kWeights[3] = float[](3.0 / 8.0, 1.0 / 4.0, 1.0 / 16.0);

float Luminance(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

float LinearizeDepth(float d)
{
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * u_Near * u_Far) / (u_Far + u_Near - zNdc * (u_Far - u_Near));
}

void main()
{
    vec2 uv = v_TexCoord;

    float centerDepthRaw = texture(u_TextureDepth, uv).r;
    vec3  centerColour   = texture(u_InputTex, uv).rgb;

    // Sky / no geometry: nothing to filter
    if (centerDepthRaw >= 1.0)
    {
        FragColor = vec3(0.0);
        return;
    }

    vec3  centerNormal = normalize(texture(u_TextureNormal, uv).xyz);
    float centerDepth  = LinearizeDepth(centerDepthRaw);
    float centerLum    = Luminance(centerColour);

    // Luminance edge-stopping scaled by local noise (variance).
    // Noisy pixels -> wider tolerance (more blur). Converged pixels -> keep detail.
    float lumDenom;
    if (u_UseVariance)
    {
        float variance = max(texture(u_Variance, uv).r, 0.0) * u_VarianceScale;
        lumDenom = u_SigmaL * sqrt(variance) + 0.01;
    }
    else
    {
        lumDenom = u_SigmaL * 0.25;
    }

    // Depth tolerance grows with distance and with the step width
    float depthDenom = u_SigmaD * centerDepth * float(u_StepWidth) + 1e-4;

    vec2 texel = 1.0 / u_ScreenSize;

    // Start with the centre sample
    float centerKernel = kWeights[0] * kWeights[0];
    vec3  accumColour  = centerColour * centerKernel;
    float accumWeight  = centerKernel;

    for (int y = -2; y <= 2; y++)
    {
        for (int x = -2; x <= 2; x++)
        {
            if (x == 0 && y == 0)
            {
                continue;
            }

            vec2 sampleUV = uv + vec2(x, y) * texel * float(u_StepWidth);

            if (any(lessThan(sampleUV, vec2(0.0))) || any(greaterThan(sampleUV, vec2(1.0))))
            {
                continue;
            }

            float sampleDepthRaw = texture(u_TextureDepth, sampleUV).r;
            if (sampleDepthRaw >= 1.0)
            {
                continue;   // never pull sky into a surface
            }

            vec3  sampleColour = texture(u_InputTex, sampleUV).rgb;
            vec3  sampleNormal = normalize(texture(u_TextureNormal, sampleUV).xyz);
            float sampleDepth  = LinearizeDepth(sampleDepthRaw);

            // Depth: relative difference in linear depth
            float wD = exp(-abs(centerDepth - sampleDepth) / depthDenom);

            // Normal: cosine raised to a high power -> drops fast across edges
            float wN = pow(max(dot(centerNormal, sampleNormal), 0.0), u_SigmaN);

            // Luminance: scaled by variance
            float wL = exp(-abs(centerLum - Luminance(sampleColour)) / lumDenom);

            float kernelWeight = kWeights[abs(x)] * kWeights[abs(y)];
            float weight = kernelWeight * wD * wN * wL;

            // Luminance clamp: reduce the weight of very bright samples
            float lum = Luminance(sampleColour);
            if (lum > u_MaxLuminance)
            {
                weight *= u_MaxLuminance / (lum + 1e-6);
            }

            accumColour += sampleColour * weight;
            accumWeight += weight;
        }
    }

    FragColor = accumColour / max(accumWeight, 1e-6);
}