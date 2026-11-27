/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Unlit.frag
 * Description : Unlit Fragment shader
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

    vec2 albedoTextureOffset;
    vec2 albedoTextureTiling;

    float shininess;
    float opacity;
};

uniform Material u_Material;

uniform sampler2D u_AlbedoMap;

in vec3 v_FragPos;
in vec3 v_Normal;
in vec2 v_TexCoord;

out vec4 FinalColor;

void main()
{
    vec3 color = u_Material.albedoColor;

    if (u_Material.hasAlbedoMap == 1)
    {
        vec2 uv = v_TexCoord * u_Material.albedoTextureTiling +
                  u_Material.albedoTextureOffset;

        // sRGB → linear conversion (same as PBR)
        vec3 texColor = pow(texture(u_AlbedoMap, uv).rgb, vec3(2.2));
        color *= texColor;
    }

    FinalColor = vec4(color, u_Material.opacity);
}
