/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Unlit.vert
 * Description : Unlit Vertex shader
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
layout(location = 0) in vec3 a_Position;	// Position
layout(location = 1) in vec3 a_Normal;		// Normal
layout(location = 2) in vec2 a_TexCoords;	// UV

uniform mat4 u_ModelMatrix;					// Model Matrix
uniform mat4 u_ViewMatrix;					// View Matrix
uniform mat4 u_ProjectionMatrix;			// Projection Matrix

out vec2 v_TexCoord;

void main()
{	
	gl_Position =  u_ProjectionMatrix * u_ViewMatrix * u_ModelMatrix * vec4(a_Position, 1.0f);
	v_TexCoord = a_TexCoords;
}