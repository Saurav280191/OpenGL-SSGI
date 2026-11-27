/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShadowMap.cpp
 * Description : Class to create ShadowMaps
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "ShadowMap.h"
#include "Application.h"

ShadowMap::ShadowMap():
	mFBO(0),
	mShadowTexture(0),
	mResolution(0)
{

}

ShadowMap::~ShadowMap()
{
#ifdef _DEBUG 
	std::cout << "Destroying ShadowMap" << std::endl;
#endif 

	glDeleteFramebuffers(1, &mFBO);
	glDeleteTextures(1, &mShadowTexture);

#ifdef _DEBUG 
	std::cout << "Destroyed ShadowMap!" << std::endl;
#endif 
}

void ShadowMap::Initialize(int _resolution)
{
	mResolution = _resolution;

	// Store grey scale
	glGenTextures(1, &mShadowTexture);
	glBindTexture(GL_TEXTURE_2D, mShadowTexture);
	
	// Higher precision depth
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, _resolution, _resolution, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
	
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	
	// Set border
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	// Generates and binds a Framebuffer Object (FBO)
	glGenFramebuffers(1, &mFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
	
	// Set the texture as framebuffer output
	glFramebufferTexture2D(GL_FRAMEBUFFER,	// Target: Framebufer Type 
		GL_DEPTH_ATTACHMENT,				// Attachement Type 
		GL_TEXTURE_2D,						// Texture target type
		mShadowTexture,						// Texture ID
		0);									// Mipmap Level

	glDrawBuffer(GL_NONE);// Specifies that no color buffer is draw to 
	glReadBuffer(GL_NONE);// Specifies that no color buffer is read from 
	
	// Check Framebuffer status and unbind (clean up)
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "Error: Shadow frambuffer failed to initialize correctly." << std::endl;
	}

	// Unbind
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void ShadowMap::Bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, mResolution, mResolution);
}

void ShadowMap::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, Application::GetInstance()->GetWindowWidth(), Application::GetInstance()->GetWindowHeight());
}

const GLuint ShadowMap::GetShadowTextureId() const
{
	return mShadowTexture;
}
