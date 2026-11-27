/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ScreenSpaceRenderPass.frag
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
const float PI = 3.14159265;

const int MAX_POINT_LIGHTS = 16;

in vec2 v_TexCoord;

uniform sampler2D u_TextureNormal;
uniform sampler2D u_TextureAlbedo;
uniform sampler2D u_TextureDepth;
uniform sampler2D u_TextureMR_AO;

uniform vec3 u_SkyColor;
uniform float u_SkyIntensity;

// Point shadow map (cubemap)
uniform samplerCube u_PointShadowMap;
uniform float u_FarPlane;

uniform vec3 u_ViewPos;

uniform mat4 u_InvViewProjMatrix;

// Directional sun
uniform int             u_SunEnabled;
uniform vec3            u_SunDirection;    // direction the light travels (sun -> scene), normalized
uniform vec3            u_SunColor;
uniform float           u_SunIntensity;
uniform sampler2DShadow u_SunShadowMap;
uniform mat4            u_SunViewProj;
uniform float           u_SunShadowBias;
uniform float           u_SunNormalOffset;

// Point lights
struct PointLight 
{
    vec3 position;
    vec3 color;
    float intensity;
    float range;

    int castShadow;
    float shadowStrength;
};

uniform int u_NumPointLights;
uniform PointLight u_PointLights[MAX_POINT_LIGHTS];

uniform float u_LightSize;
uniform float u_KernelScale;
uniform float u_MaxShadowRadius;
uniform float u_SpecularScale;

out vec4 FragColor;

// Poisson disk samples (16)
const vec2 poissonDisk[16] = vec2[](
    vec2(-0.94201624, -0.39906216),
    vec2(0.94558609, -0.76890725),
    vec2(-0.094184101, -0.92938870),
    vec2(0.34495938, 0.29387760),
    vec2(-0.91588581, 0.45771432),
    vec2(-0.81544232, -0.87912464),
    vec2(-0.38277543, 0.27676845),
    vec2(0.97484398, 0.75648379),
    vec2(0.44323325, -0.97511554),
    vec2(0.53742981, -0.47373420),
    vec2(-0.26496911, -0.41893023),
    vec2(0.79197514, 0.19090188),
    vec2(-0.24188840, 0.99706507),
    vec2(-0.81409955, 0.91437590),
    vec2(0.19984126, 0.78641367),
    vec2(0.14383161, -0.14100790)
);

// Smooth, well-distributed per-pixel noise (Jimenez 2014)
float InterleavedGradientNoise(vec2 p)
{
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

// Vogel (golden-angle) spiral: evenly fills a disk for any sample count
vec2 VogelDisk(int i, int count, float rotation)
{
    float r     = sqrt((float(i) + 0.5) / float(count));
    float theta = float(i) * 2.39996323 + rotation;
    return r * vec2(cos(theta), sin(theta));
}

float ComputePointShadowPCF(vec3 worldPos, PointLight light)
{
    if (light.castShadow == 0)
    {
        return 0.0;
    }

    vec3  LtoFrag     = worldPos - light.position;
    float currentDist = length(LtoFrag);
    vec3  dir         = normalize(LtoFrag);

    vec3 up        = abs(dir.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent   = normalize(cross(up, dir));
    vec3 bitangent = cross(dir, tangent);

    float diskRadius = u_LightSize * (currentDist / light.range) * u_KernelScale;
    diskRadius = min(diskRadius, u_MaxShadowRadius);

    float bias = max(0.05 * (1.0 - clamp(light.shadowStrength, 0.0, 1.0)), 0.005);

    int   samples  = 64;
    float rotation = InterleavedGradientNoise(gl_FragCoord.xy) * 6.28318530718;
    float shadow   = 0.0;

    for (int i = 0; i < samples; ++i)
    {
        vec2 offset    = VogelDisk(i, samples, rotation) * diskRadius;
        vec3 sampleDir = normalize(dir + tangent * offset.x + bitangent * offset.y);

        float closestDepth = texture(u_PointShadowMap, sampleDir).r * u_FarPlane;

        if (currentDist - bias > closestDepth)
        {
            shadow += 1.0;
        }
    }

    shadow /= float(samples);
    return shadow * light.shadowStrength;
}

// Point light shadow (cubemap)
float ComputePointShadow(vec3 worldPos, PointLight light)
{
    if (light.castShadow == 0)
        return 0.0;

    vec3 lightToFrag = worldPos - light.position;
    float currentDist = length(lightToFrag);

    // Sample depth from cubemap (stored in [0, farPlane])
    float closestDepth = texture(u_PointShadowMap, normalize(lightToFrag)).r;
    closestDepth *= u_FarPlane;

    // Simple bias to reduce acne
    float bias = 0.05;
    float shadow = currentDist - bias > closestDepth ? 1.0 : 0.0;

    // Blend with shadowStrength
    return shadow * light.shadowStrength;
}

// PBR functions
float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a  = roughness * roughness;
    float a2 = a * a;

    float NdotH  = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return a2 / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    return NdotV / (NdotV * (1.0 - k) + k);
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);

    float ggx1 = GeometrySchlickGGX(NdotV, roughness);
    float ggx2 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

vec3 ReconstructWorldPos(vec2 uv, float depth)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = u_InvViewProjMatrix * clip;
    world /= world.w;
    return world.xyz;
}

// Cook-Torrance BRDF * NdotL for one light direction
vec3 EvaluateBRDF(vec3 N, vec3 V, vec3 L, vec3 albedo, float metallic, float roughness, vec3 F0)
{
    float NdotL = max(dot(N, L), 0.0);
    if (NdotL <= 0.0)
    {
        return vec3(0.0);
    }

    vec3 H = normalize(V + L);

    float D = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3  F = FresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3  specular = (D * G * F) / (4.0 * max(dot(N, V), 0.0) * NdotL + 0.001);
    specular *= u_SpecularScale;
    vec3  kD       = (1.0 - F) * (1.0 - metallic);
    vec3  diffuse  = kD * albedo / PI;

    return (diffuse + specular) * NdotL;
}

// Hardware PCF: each texture() call does the depth compare + bilinear filter.
// Returns 0 = lit, 1 = fully shadowed
float ComputeSunShadow(vec3 worldPos, vec3 N, vec3 L)
{
    vec3 offsetPos = worldPos + N * u_SunNormalOffset;

    vec4 lightClip = u_SunViewProj * vec4(offsetPos, 1.0);
    vec3 proj = (lightClip.xyz / lightClip.w) * 0.5 + 0.5;

    if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
    {
        return 0.0;
    }

    float NdotL = max(dot(N, L), 0.0);
    float bias  = max(u_SunShadowBias * (1.0 - NdotL), u_SunShadowBias * 0.1);

    vec2  texel = 1.0 / vec2(textureSize(u_SunShadowMap, 0));
    float lit   = 0.0;

    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            lit += texture(u_SunShadowMap, vec3(proj.xy + vec2(x, y) * texel, proj.z - bias));
        }
    }

    return 1.0 - (lit / 9.0);
}

void main()
{
    float depth = texture(u_TextureDepth, v_TexCoord).r;

    // Background (no geometry) — don't light it
    if (depth >= 1.0)
    {
        FragColor = vec4(u_SkyColor * u_SkyIntensity * 4.0, 1.0);
        return;
    }

    vec3  normal = texture(u_TextureNormal, v_TexCoord).xyz;
    vec3  albedo = texture(u_TextureAlbedo, v_TexCoord).rgb;
    vec3  mr_ao  = texture(u_TextureMR_AO,  v_TexCoord).rgb;

    vec3 worldPos = ReconstructWorldPos(v_TexCoord, depth);

    float metallic  = mr_ao.r;
    float roughness = mr_ao.g;
    float ao        = mr_ao.b;

    vec3 N  = normalize(normal);
    if (any(isnan(N)))
    {
        FragColor = vec4(1.0, 0.0, 1.0, 1.0);   // magenta = broken normal
        return;
    }

    vec3 V  = normalize(u_ViewPos - worldPos);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    vec3 Lo = vec3(0.0);

    // Point lights with cubemap shadows
    for (int i = 0; i < u_NumPointLights; i++)
    {
        PointLight light = u_PointLights[i];

        vec3  L    = normalize(light.position - worldPos);
        float dist = length(light.position - worldPos);

        float attenuation = clamp(1.0 - dist / light.range, 0.0, 1.0);
        attenuation *= attenuation;

        if (attenuation <= 0.0)
        {
            continue;
        }

        vec3 brdf = EvaluateBRDF(N, V, L, albedo, metallic, roughness, F0);
        if (dot(brdf, brdf) > 0.0)
        {
            float shadow = ComputePointShadowPCF(worldPos, light);
            Lo += (1.0 - shadow) * brdf * light.color * light.intensity * attenuation;
        }
    }

    // Directional sun
    if (u_SunEnabled != 0)
    {
        vec3 L = normalize(-u_SunDirection);
        vec3 brdf = EvaluateBRDF(N, V, L, albedo, metallic, roughness, F0);

        if (dot(brdf, brdf) > 0.0)
        {
            float shadow = ComputeSunShadow(worldPos, N, L);
            Lo += (1.0 - shadow) * brdf * u_SunColor * u_SunIntensity;
        }
    }

    float skyFactor  = 0.5 + 0.5 * N.y;        // 1 facing up, 0 facing down
    vec3 ambient = albedo * ao * u_SkyColor * skyFactor * u_SkyIntensity;
    FragColor = vec4(ambient + Lo, 1.0);
}