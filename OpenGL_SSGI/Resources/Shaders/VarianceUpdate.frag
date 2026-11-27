/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : VarianceUpdate.frag
 * Description : Shader to handle Variance update
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#version 460 core
layout(location = 0) out vec4 outMean;
layout(location = 1) out vec4 outMean2;
layout(location = 2) out float outVar;

uniform sampler2D u_RawSSGI;
uniform sampler2D u_MeanPrev;
uniform sampler2D u_Mean2Prev;
uniform float u_MeanAlpha;

in vec2 v_TexCoord;

void main()
{
    vec3 raw = texture(u_RawSSGI, v_TexCoord).rgb;

    vec3 meanPrev = texture(u_MeanPrev, v_TexCoord).rgb;
    vec3 mean2Prev = texture(u_Mean2Prev, v_TexCoord).rgb;

    vec3 mean = mix(meanPrev, raw, u_MeanAlpha);
    vec3 mean2 = mix(mean2Prev, raw * raw, u_MeanAlpha);

    vec3 variance = max(vec3(0.0), mean2 - mean * mean);

    outMean = vec4(mean, 0.0);
    outMean2 = vec4(mean2, 0.0);
    
    // Store a single-channel variance metric: average of RGB variance or luminance
    float varMetric = (variance.r + variance.g + variance.b) / 3.0;
    outVar = varMetric;
}
