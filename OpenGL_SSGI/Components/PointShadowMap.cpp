/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : PointShadowMap.cpp
 * Description : Class to create PointShadowMap
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "PointShadowMap.h"
#include "Application.h"

PointShadowMap::PointShadowMap():
	mFBO(0),
	mDepthCubemap(0),
	mResolution(0)
{

}

PointShadowMap::~PointShadowMap()
{
#ifdef _DEBUG 
	std::cout << "Destroying PointShadowMap" << std::endl;
#endif 

	glDeleteFramebuffers(1, &mFBO);
	glDeleteTextures(1, &mDepthCubemap);

#ifdef _DEBUG 
	std::cout << "Destroyed PointShadowMap!" << std::endl;
#endif 
}

void PointShadowMap::Initialize(int _resolution)
{
	mResolution = _resolution;
	glGenTextures(1, &mDepthCubemap);
	glBindTexture(GL_TEXTURE_CUBE_MAP, mDepthCubemap);
	
	for (unsigned int i = 0; i < 6; ++i)
	{
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
			GL_DEPTH_COMPONENT32, _resolution, _resolution,
			0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	}

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_NONE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

	// Set border
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BORDER_COLOR, borderColor);

	// Generates and binds a Framebuffer Object (FBO)
	glGenFramebuffers(1, &mFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
	
	// Set the texture as framebuffer output
	glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, mDepthCubemap, 0);									

	glDrawBuffer(GL_NONE);// Specifies that no color buffer is draw to 
	glReadBuffer(GL_NONE);// Specifies that no color buffer is read from 
	
	// Check Framebuffer status and unbind (clean up)
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "Error: Shadow frambuffer failed to initialize correctly." << std::endl;
	}

	// Unbind
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PointShadowMap::Bind(int _faceIndex)
{
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_CUBE_MAP_POSITIVE_X + _faceIndex, mDepthCubemap, 0);

	glViewport(0, 0, mResolution, mResolution);
	glClear(GL_DEPTH_BUFFER_BIT);
}

void PointShadowMap::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, Application::GetInstance()->GetWindowWidth(), Application::GetInstance()->GetWindowHeight());
}