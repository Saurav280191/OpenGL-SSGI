/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PointShadowDepth.vert
 * Description : Shader to handle PointShadows
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
layout(location = 0) in vec3 a_Position;

uniform mat4 u_ModelMatrix;
uniform mat4 u_ShadowMatrices[6];

uniform int u_FaceIndex;
out vec3 FragPos;

void main()
{
    FragPos = vec3(u_ModelMatrix * vec4(a_Position, 1.0));
    gl_Position = u_ShadowMatrices[u_FaceIndex] * vec4(FragPos, 1.0);
}
