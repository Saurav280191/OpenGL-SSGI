/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GeometryPass.frag
 * Description : Writes normals, albedo, metallic/roughness/AO and emissive to the G-buffer, with alpha cutout
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

struct Material
{
    vec3 albedoColor;

    int hasAlbedoMap;
    int hasNormalMap;
    int hasMetallicMap;
    int hasRoughnessMap;
    int hasMetallicRoughnessMap;
    int hasAoMap;
    int hasOpacityMap;

    vec2 albedoTextureOffset;
    vec2 albedoTextureTiling;

    float shininess;
    float opacity;

    vec3 emissiveColor;
};

uniform Material u_Material;

uniform sampler2D u_AlbedoMap;
uniform sampler2D u_NormalMap;
uniform sampler2D u_MetallicMap;
uniform sampler2D u_RoughnessMap;
uniform sampler2D u_MetallicRoughnessMap;
uniform sampler2D u_AoMap;
uniform sampler2D u_OpacityMap;

in VS_OUT {
    vec2 TexCoord;
    vec3 Normal;
    mat3 TBN;
} fs_in;

layout(location = 0) out vec3 gNormal;
layout(location = 1) out vec3 gAlbedo;
layout(location = 2) out vec3 gMR_AO;
layout(location = 4) out vec4 gEmissive;

void main()
{
    // Alpha cutout (leaves, chains)
    if (u_Material.hasOpacityMap == 1)
    {
        if (texture(u_OpacityMap, fs_in.TexCoord).r < 0.5)
        {
            discard;
        }
    }

    // Emissive Color
    gEmissive = vec4(u_Material.emissiveColor, 1.0);

    // Base normal (geometry): plain vertex normal (always valid), not TBN[2]
    vec3 normalWS = normalize(fs_in.Normal);

    // Normal map
    if (u_Material.hasNormalMap == 1)
    {
         vec3 T = fs_in.TBN[0];
        vec3 B = fs_in.TBN[1];
        vec3 tangentNormal = texture(u_NormalMap, fs_in.TexCoord).rgb * 2.0 - 1.0;

        bool validTBN = !any(isnan(T)) && !any(isnan(B)) && dot(T, T) > 1e-4 && dot(B, B) > 1e-4;
        bool validMap = dot(tangentNormal, tangentNormal) > 0.01;

        if (validTBN && validMap)
        {
            vec3 mapped = mat3(normalize(T), normalize(B), normalWS) * tangentNormal;
            if (!any(isnan(mapped)) && dot(mapped, mapped) > 1e-6)
            {
                normalWS = normalize(mapped);
            }
        }
    }

    gNormal = normalWS;

    // Albedo
    vec3 albedo = u_Material.albedoColor;

    if (u_Material.hasAlbedoMap == 1)
    {
        vec2 uv = fs_in.TexCoord * u_Material.albedoTextureTiling + u_Material.albedoTextureOffset;
        albedo *= texture(u_AlbedoMap, uv).rgb;
    }

    gAlbedo = albedo;

    float metallic = 0.0;
    float roughness = 1.0;
    float ao = 1.0;

    if (u_Material.hasMetallicRoughnessMap == 1)
    {
        vec3 mr = texture(u_MetallicRoughnessMap, fs_in.TexCoord).rgb;
        ao = mr.r;
        roughness = mr.g;
        metallic = mr.b;
    }
    else
    {
        if (u_Material.hasMetallicMap == 1)
            metallic = texture(u_MetallicMap, fs_in.TexCoord).r;

        if (u_Material.hasRoughnessMap == 1)
            roughness = texture(u_RoughnessMap, fs_in.TexCoord).r;

        if (u_Material.hasAoMap == 1)
            ao = texture(u_AoMap, fs_in.TexCoord).r;
    }

    gMR_AO = vec3(metallic, roughness, ao);
}
