/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : FinalComposite.frag
 * Description : Combines direct, indirect and emissive lighting into an HDR image (no tone mapping)
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
uniform sampler2D u_DirectLighting;
uniform sampler2D u_IndirectGI;

uniform int         u_GiEnabled;
uniform int         u_DebugView;  // 1 = show only the u_IndirectGI texture (debug views)

uniform sampler2D   u_Emissive;
uniform float       u_EmissiveScale;

uniform int u_EmissiveInGI;

in vec2 v_TexCoord;

out vec3 FragColor;

void main()
{
    vec3 direct = texture(u_DirectLighting, v_TexCoord).rgb;
    vec3 indirect = texture(u_IndirectGI, v_TexCoord).rgb;

    if (u_DebugView != 0)
    {
        FragColor = clamp(indirect, 0.0, 1.0);
        return;
    }

    if (u_GiEnabled == 0)
    {
        indirect = vec3(0.0);
    }

    vec3 emissive = texture(u_Emissive, v_TexCoord).rgb * u_EmissiveScale;
    vec3 color = direct + indirect + (u_EmissiveInGI == 1 ? vec3(0.0) : emissive);

    FragColor = color;
}