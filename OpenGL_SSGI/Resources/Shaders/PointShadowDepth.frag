/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PointShadowDepth.frag
 * Description : Shader to handle PointShadows
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
in vec3 FragPos;

uniform vec3 u_LightPos;
uniform float u_FarPlane;

void main()
{
    float dist = length(FragPos - u_LightPos);
    gl_FragDepth = dist / u_FarPlane;
}
