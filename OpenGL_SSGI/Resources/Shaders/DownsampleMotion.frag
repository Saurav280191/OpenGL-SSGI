/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : DownsampleMotion.frag
 * Description : Shader to reduce filtering artifacts / Ghosting
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
layout(location = 0) out vec2 outMotion;

uniform sampler2D u_MotionFull;
in vec2 v_TexCoord;

void main()
{
    // Sample full-res motion using nearest to avoid filtering artifacts
    vec2 m = texture(u_MotionFull, v_TexCoord).xy;
    outMotion = m;
}
