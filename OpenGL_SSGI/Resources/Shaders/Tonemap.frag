/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Tonemap.frag
 * Description : Adds bloom, then applies exposure, ACES tone mapping and gamma
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core

in vec2 v_TexCoord;
out vec4 FragColor;

uniform sampler2D u_HdrColor;
uniform sampler2D u_Bloom;
uniform int u_DebugActive;
uniform int u_BloomEnabled;
uniform float u_BloomStrength;
uniform float u_Exposure;

vec3 ACES(vec3 x)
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
	vec3 color = texture(u_HdrColor, v_TexCoord).rgb;
	
	if (u_DebugActive == 1)
	{
		FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
		return;
	}

	if (u_BloomEnabled == 1)
	{
		vec3 bloom = texture(u_Bloom, v_TexCoord).rgb;
		color = mix(color, bloom, u_BloomStrength);
	}

	color *= u_Exposure;
	color = ACES(color);
	color = pow(color, vec3(1.0 / 2.2));
	FragColor = vec4(color, 1.0);
}