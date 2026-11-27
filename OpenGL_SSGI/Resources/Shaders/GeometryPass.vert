/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GeometryPass.vert
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;
layout(location = 2) in vec2 a_TexCoord;
layout(location = 3) in vec3 a_Tangent;
layout(location = 4) in vec3 a_Bitangent;

uniform mat4 u_ModelMatrix;
uniform mat4 u_ViewMatrix;
uniform mat4 u_ProjectionMatrix;

out VS_OUT {
    vec2 TexCoord;
    vec3 Normal;
    mat3 TBN;
} vs_out;

void main()
{
    mat3 modelMatrix = mat3(u_ModelMatrix);

    vec3 T = normalize(modelMatrix * a_Tangent);
    vec3 B = normalize(modelMatrix * a_Bitangent);
    vec3 N = normalize(modelMatrix * a_Normal);
    
    // Orthonormalize T against N and recompute B
    T = normalize(T - N * dot(N, T));
    B = normalize(cross(N, T));

    vs_out.Normal = N;
    vs_out.TBN = mat3(T, B, N);    
    vs_out.TexCoord = a_TexCoord;

    gl_Position = u_ProjectionMatrix * u_ViewMatrix * u_ModelMatrix * vec4(a_Position, 1.0);
}