/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : BloomUpsample.frag
 * Description : 3x3 tent-filter bloom upsample, additively blended into the next larger mip
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

in vec2 v_TexCoord;
out vec3 FragColor;

uniform sampler2D u_Source;
uniform float u_FilterRadius;

void main()
{
	float x = u_FilterRadius;
	float y = u_FilterRadius;
	vec2 uv = v_TexCoord;

	vec3 a = texture(u_Source, uv + vec2(-x,   y)).rgb;
	vec3 b = texture(u_Source, uv + vec2( 0.0, y)).rgb;
	vec3 c = texture(u_Source, uv + vec2( x,   y)).rgb;
	vec3 d = texture(u_Source, uv + vec2(-x,   0.0)).rgb;
	vec3 e = texture(u_Source, uv).rgb;
	vec3 f = texture(u_Source, uv + vec2( x,   0.0)).rgb;
	vec3 g = texture(u_Source, uv + vec2(-x,  -y)).rgb;
	vec3 h = texture(u_Source, uv + vec2( 0.0, -y)).rgb;
	vec3 i = texture(u_Source, uv + vec2( x,  -y)).rgb;

	vec3 result = e * 4.0;
	result += (b + d + f + h) * 2.0;
	result += (a + c + g + i);
	FragColor = result / 16.0;
}