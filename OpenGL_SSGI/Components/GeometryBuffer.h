/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GeometryBuffer.h
 * Description : G-buffer setup: normal, albedo, metallic/roughness/AO, depth, motion and emissive targets
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

class GeometryBuffer
{
public:
	GeometryBuffer();
	~GeometryBuffer();

	void Initialize();
	void Bind();
	void Unbind();

	void WriteDepth();

	GLuint GetNormalTexture();
	GLuint GetAlbedoTexture();
	GLuint GetDepthTexture();
	GLuint GetSpecColorTexture();
	GLuint GetMotionTexture();
	GLuint GetEmissiveTexture();

	GLuint GetFBO();
private:
	GLuint mFBO;

	//GLuint mTexture_Position;
	GLuint mTexture_Normal;
	GLuint mTexture_Albedo;
	GLuint mTexture_Depth;
	GLuint mTexture_SpecColor;
	GLuint mTexture_Motion;
	GLuint mTexture_Emissive;
};