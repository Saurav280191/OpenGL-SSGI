/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ScreenSpace.vert
 * Description : ScreenSpace Vertex shader
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
layout(location = 0) in vec3 position;
layout(location = 2) in vec2 uv;

out vec2 v_TexCoord;

void main()
{
    gl_Position = vec4(position, 1.0);
    v_TexCoord = uv;
}
