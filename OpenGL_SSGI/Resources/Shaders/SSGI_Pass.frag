/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : SSGI_Pass.frag
 * Description : Raw SSGI pass - cosine-weighted screen-space ray march, first-hit radiance
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

uniform sampler2D u_TextureNormal;          // World-space normal
uniform sampler2D u_TextureAlbedo;
uniform sampler2D u_TextureDepth;
uniform sampler2D u_TextureDirectLighting;  // Radiance gathered by the rays

uniform sampler2D u_BlueNoiseTex;           // Blue noise (linear, tiled)

uniform mat4 u_Proj;
uniform mat4 u_ViewMatrix;
uniform mat4 u_InvViewProjMatrix;

uniform vec2 u_ScreenSize;
uniform int  u_FrameIndex;

// Tweakable params
uniform int   u_NumRays;
uniform float u_GiStrength;     // 1.0 = physically based
uniform int   u_MaxSteps;
uniform float u_StepSize;       // Minimum step length (world units)
uniform float u_MaxDistance;    // Ray length (world units)
uniform float u_Thickness;      // Assumed surface thickness behind the depth buffer
uniform float u_Falloff;        // Optional artistic distance falloff (0 = none)

// Clamp very bright radiance samples (fireflies). Luminance-based so colour is kept.
const float FIREFLY_CLAMP = 10.0;

layout(location = 0) out vec3 FragColor;

float Luminance(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

vec2 ProjectToUV(vec3 viewPos)
{
    vec4 clip = u_Proj * vec4(viewPos, 1.0);
    clip /= clip.w;
    return clip.xy * 0.5 + 0.5;
}

vec3 ReconstructWorldPos(vec2 uv, float depth)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = u_InvViewProjMatrix * clip;
    return world.xyz / world.w;
}

// Cosine-weighted direction around N. With this pdf (cos/PI), the irradiance
// estimator simplifies to: outgoing = albedo * average(Li). No extra PI or cos needed.
vec3 CosineSampleHemisphere(vec3 N, vec2 xi)
{
    float phi      = xi.x * 6.28318530718;
    float cosTheta = sqrt(1.0 - xi.y);
    float sinTheta = sqrt(xi.y);

    vec3 T = normalize(abs(N.y) < 0.999 ? cross(vec3(0.0, 1.0, 0.0), N) : cross(vec3(1.0, 0.0, 0.0), N));
    vec3 B = cross(N, T);

    return normalize(T * (cos(phi) * sinTheta) + B * (sin(phi) * sinTheta) + N * cosTheta);
}

// March one ray. Returns the radiance of the FIRST surface it hits, or 0 for a miss.
vec3 TraceRay(vec3 originWS, vec3 dirWS, float jitter)
{
    // Make sure the steps actually reach u_MaxDistance
    float stepLen = max(u_StepSize, u_MaxDistance / float(u_MaxSteps));

    // Random start offset per pixel/frame hides step banding
    float t = stepLen * jitter;

    for (int i = 0; i < u_MaxSteps; i++)
    {
        t += stepLen;
        if (t > u_MaxDistance)
        {
            break;
        }

        vec3 sampleWS = originWS + dirWS * t;
        vec3 sampleVS = (u_ViewMatrix * vec4(sampleWS, 1.0)).xyz;

        // Behind the camera: stop
        if (sampleVS.z >= 0.0)
        {
            break;
        }

        vec2 sampleUV = ProjectToUV(sampleVS);

        // Left the screen: no information, treat as a miss
        if (any(lessThan(sampleUV, vec2(0.0))) || any(greaterThan(sampleUV, vec2(1.0))))
        {
            break;
        }

        float sceneDepth = texture(u_TextureDepth, sampleUV).r;

        // Sky: no surface here, keep marching
        if (sceneDepth >= 1.0)
        {
            continue;
        }

        vec3 sceneWS = ReconstructWorldPos(sampleUV, sceneDepth);
        vec3 sceneVS = (u_ViewMatrix * vec4(sceneWS, 1.0)).xyz;

        // View space looks down -Z. dz > 0 means the ray point is BEHIND the visible surface.
        float dz = sceneVS.z - sampleVS.z;

        if (dz > 0.0 && dz < u_Thickness)
        {
            vec3 hitNormal = normalize(texture(u_TextureNormal, sampleUV).xyz);

            // Hit the back side of a surface: ignore and keep going
            if (dot(hitNormal, dirWS) > 0.0)
            {
                continue;
            }

            vec3 Li = texture(u_TextureDirectLighting, sampleUV).rgb;

            // Firefly clamp on luminance (keeps hue)
            float lum = Luminance(Li);
            if (lum > FIREFLY_CLAMP)
            {
                Li *= FIREFLY_CLAMP / lum;
            }

            // First hit wins: this surface blocks everything behind it
            return Li * exp(-t * u_Falloff);
        }
    }

    return vec3(0.0);
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    vec2  uv    = (vec2(pixel) + 0.5) / u_ScreenSize;

    float depth = texture(u_TextureDepth, uv).r;

    // Sky / no geometry: no GI
    if (depth >= 1.0)
    {
        FragColor = vec3(0.0);
        return;
    }

    vec3 posWS    = ReconstructWorldPos(uv, depth);
    vec3 normalWS = normalize(texture(u_TextureNormal, uv).xyz);

    // Blue noise: exact texel (no filtering), tiled across the screen
    ivec2 noiseSize = textureSize(u_BlueNoiseTex, 0);
    vec4  noise     = texelFetch(u_BlueNoiseTex, pixel % noiseSize, 0);

    vec3 originWS = posWS + normalWS * 0.05;
    vec3 indirect = vec3(0.0);

    for (int r = 0; r < u_NumRays; r++)
    {
        // R2 low-discrepancy offsets: every ray AND every frame gets new directions,
        // so temporal accumulation converges over the full hemisphere
        float index = float(u_FrameIndex * u_NumRays + r);
        vec2  xi     = fract(noise.rg + index * vec2(0.7548776662, 0.5698402910));
        float jitter = fract(noise.b + index * 0.6180339887);

        vec3 rayDir = CosineSampleHemisphere(normalWS, xi);
        indirect += TraceRay(originWS, rayDir, jitter);
    }

    indirect /= float(u_NumRays);

    vec3 albedo = texture(u_TextureAlbedo, uv).rgb;

    // Indirect diffuse only
    FragColor = albedo * indirect * u_GiStrength;
}