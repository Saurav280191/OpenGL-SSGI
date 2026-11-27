/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShadowMap.h
 * Description : Class to create ShadowMaps
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

class ShadowMap
{
public:
	ShadowMap();
	~ShadowMap();

	void Initialize(int _resolution);

	void Bind();
	void Unbind();

	const GLuint GetShadowTextureId() const;
private:
	GLuint mFBO;
	GLuint mShadowTexture;
	int mResolution;
};