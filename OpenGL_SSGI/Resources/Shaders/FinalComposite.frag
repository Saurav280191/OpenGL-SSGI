/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : FinalComposite.frag
 * Description : Combines direct + indirect lighting, applies exposure, ACES tone mapping and gamma
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
uniform sampler2D u_DirectLighting;
uniform sampler2D u_IndirectGI;

uniform int         u_GiEnabled;
uniform float       u_Exposure;   // 1.0 = no change
uniform int         u_DebugView;  // 1 = show only the u_IndirectGI texture (debug views)

uniform sampler2D   u_Emissive;
uniform float       u_EmissiveScale;

uniform int u_EmissiveInGI;

in vec2 v_TexCoord;

out vec3 FragColor;

// ACES filmic curve (Krzysztof Narkowicz fit).
// Rolls off highlights smoothly and keeps colours saturated,
// unlike Reinhard x / (x + 1) which washes bright colours out.
vec3 ACESFilm(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 indirect = texture(u_IndirectGI, v_TexCoord).rgb;

    // Debug views: show the debug texture on its own (gamma only, no exposure / tone mapping)
    if (u_DebugView != 0)
    {
        FragColor = pow(clamp(indirect, 0.0, 1.0), vec3(1.0 / 2.2));
        return;
    }

    if (u_GiEnabled == 0)
    {
        indirect = vec3(0.0);
    }

    vec3 emissive = texture(u_Emissive, v_TexCoord).rgb * u_EmissiveScale;
    vec3 color = texture(u_DirectLighting, v_TexCoord).rgb + indirect
           + (u_EmissiveInGI == 1 ? vec3(0.0) : emissive);

    // Exposure (linear)
    color *= u_Exposure;

    // Tone map, then gamma (only ONE gamma step in the whole pipeline)
    color = ACESFilm(color);
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = color;
}