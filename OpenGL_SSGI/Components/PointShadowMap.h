/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PointShadowMap.h
 * Description : Class to create PointShadowMap
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

class PointShadowMap
{
public:
	PointShadowMap();
	~PointShadowMap();

	void Initialize(int _resolution);

	void Bind(int _faceIndex);
	void Unbind();

	GLuint GetCubemap() const { return mDepthCubemap; }
	GLuint GetFBO() const { return mFBO; }
private:
	GLuint mFBO;
	GLuint mDepthCubemap;
	int mResolution;
};