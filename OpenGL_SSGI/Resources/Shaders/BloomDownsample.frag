/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : BloomDownsample.frag
 * Description : 13-tap bloom downsample (Jimenez, CoD: AW) with Karis average on the first mip
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

in vec2 v_TexCoord;
out vec3 FragColor;

uniform sampler2D u_Source;
uniform vec2 u_SrcTexelSize;
uniform int u_FirstMip;

float Luma(vec3 c)
{
	return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

float KarisWeight(vec3 c)
{
	return 1.0 / (1.0 + Luma(c));
}

void main()
{
	float x = u_SrcTexelSize.x;
	float y = u_SrcTexelSize.y;
	vec2 uv = v_TexCoord;

	vec3 a = texture(u_Source, uv + vec2(-2.0 * x,  2.0 * y)).rgb;
	vec3 b = texture(u_Source, uv + vec2( 0.0,      2.0 * y)).rgb;
	vec3 c = texture(u_Source, uv + vec2( 2.0 * x,  2.0 * y)).rgb;
	vec3 d = texture(u_Source, uv + vec2(-2.0 * x,  0.0)).rgb;
	vec3 e = texture(u_Source, uv).rgb;
	vec3 f = texture(u_Source, uv + vec2( 2.0 * x,  0.0)).rgb;
	vec3 g = texture(u_Source, uv + vec2(-2.0 * x, -2.0 * y)).rgb;
	vec3 h = texture(u_Source, uv + vec2( 0.0,     -2.0 * y)).rgb;
	vec3 i = texture(u_Source, uv + vec2( 2.0 * x, -2.0 * y)).rgb;
	vec3 j = texture(u_Source, uv + vec2(-x,  y)).rgb;
	vec3 k = texture(u_Source, uv + vec2( x,  y)).rgb;
	vec3 l = texture(u_Source, uv + vec2(-x, -y)).rgb;
	vec3 m = texture(u_Source, uv + vec2( x, -y)).rgb;

	vec3 result;

	// First mip: Karis average stops single bright pixels from creating flickering blobs
	if (u_FirstMip == 1)
	{
		vec3 g0 = (a + b + d + e) * 0.25;
		vec3 g1 = (b + c + e + f) * 0.25;
		vec3 g2 = (d + e + g + h) * 0.25;
		vec3 g3 = (e + f + h + i) * 0.25;
		vec3 g4 = (j + k + l + m) * 0.25;

		float w0 = 0.125 * KarisWeight(g0);
		float w1 = 0.125 * KarisWeight(g1);
		float w2 = 0.125 * KarisWeight(g2);
		float w3 = 0.125 * KarisWeight(g3);
		float w4 = 0.5 * KarisWeight(g4);

		result = (g0 * w0 + g1 * w1 + g2 * w2 + g3 * w3 + g4 * w4) / (w0 + w1 + w2 + w3 + w4);
	}
	else
	{
		result = e * 0.125;
		result += (a + c + g + i) * 0.03125;
		result += (b + d + f + h) * 0.0625;
		result += (j + k + l + m) * 0.125;
	}

	FragColor = max(result, vec3(0.0));
}