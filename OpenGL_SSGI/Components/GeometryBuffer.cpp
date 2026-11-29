/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GeometryBuffer.cpp
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "GeometryBuffer.h"
#include "Application.h"

GeometryBuffer::GeometryBuffer():
	mFBO(0),
	mTexture_Normal(0),
	mTexture_Albedo(0),
	mTexture_SpecColor(0),
	mTexture_Depth(0),
	mTexture_Motion(0),
	mTexture_Emissive(0)
{

}

GeometryBuffer::~GeometryBuffer()
{
#ifdef _DEBUG 
	std::cout << "Destroying G-Buffer" << std::endl;
#endif 
	if (mFBO)
	{
		glDeleteFramebuffers(1, &mFBO);
	}
	
	if (mTexture_Normal)
	{
		glDeleteTextures(1, &mTexture_Normal);
	}

	if (mTexture_Depth)
	{
		glDeleteTextures(1, &mTexture_Depth);
	}

	if (mTexture_Albedo)
	{
		glDeleteTextures(1, &mTexture_Albedo);
	}

	if (mTexture_SpecColor)
	{
		glDeleteTextures(1, &mTexture_SpecColor);
	}

	if (mTexture_Motion)
	{
		glDeleteTextures(1, &mTexture_Motion);
	}

	if (mTexture_Emissive)
	{
		glDeleteTextures(1, &mTexture_Emissive);
	}

#ifdef _DEBUG 
	std::cout << "Destroyed G-Buffer!" << std::endl;
#endif 
}

// Create framebuffer with it's attachements
void GeometryBuffer::Initialize()
{
	glGenFramebuffers(1, &mFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);

	GLsizei width = Application::GetInstance()->GetWindowWidth();
	GLsizei height = Application::GetInstance()->GetWindowHeight();

	// Normal + shininess — 16-bit
	glGenTextures(1, &mTexture_Normal);
	glBindTexture(GL_TEXTURE_2D, mTexture_Normal);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mTexture_Normal, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	// Albedo (HDR) — 16-bit
	glGenTextures(1, &mTexture_Albedo);
	glBindTexture(GL_TEXTURE_2D, mTexture_Albedo);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, mTexture_Albedo, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	// Specular color (RGB). 8-bit
	glGenTextures(1, &mTexture_SpecColor);
	glBindTexture(GL_TEXTURE_2D, mTexture_SpecColor);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);			// Ensure no mipmapping
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, mTexture_SpecColor, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	// Motion texture (RG), 16-bit
	glGenTextures(1, &mTexture_Motion);
	glBindTexture(GL_TEXTURE_2D, mTexture_Motion);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, width, height, 0, GL_RG, GL_HALF_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);			// Ensure no mipmapping
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, mTexture_Motion, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	// Emissive (HDR) — 16-bit
	glGenTextures(1, &mTexture_Emissive);
	glBindTexture(GL_TEXTURE_2D, mTexture_Emissive);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT4, GL_TEXTURE_2D, mTexture_Emissive, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	
	// Define the color buffers as output targets from the fragment shader
	GLuint attachments[5] = { 
		GL_COLOR_ATTACHMENT0, 
		GL_COLOR_ATTACHMENT1,
		GL_COLOR_ATTACHMENT2, 
		GL_COLOR_ATTACHMENT3,
		GL_COLOR_ATTACHMENT4
	};

	glDrawBuffers(5, attachments);

	// Depth texture
	glGenTextures(1, &mTexture_Depth);
	glBindTexture(GL_TEXTURE_2D, mTexture_Depth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	// Ensure no mipmapping
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	// If sampling as regular sampler2D (not shadow compare):
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, mTexture_Depth, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "G-Buffer failed to initilize correctly!" << std::endl;
	}

	glBindTexture(GL_TEXTURE_2D, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GeometryBuffer::Bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
}

void GeometryBuffer::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GeometryBuffer::WriteDepth()
{
	GLsizei width = Application::GetInstance()->GetWindowWidth();
	GLsizei height = Application::GetInstance()->GetWindowHeight();

	glBindFramebuffer(GL_READ_FRAMEBUFFER, mFBO);
	
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);	// Write to default framebuffer
	
	glBlitFramebuffer(0, 0, width, height,		// Source
		0, 0, width, height,					// Destination
		GL_DEPTH_BUFFER_BIT, GL_NEAREST);		// Mask/Filter

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

GLuint GeometryBuffer::GetNormalTexture()
{
	return mTexture_Normal;
}

GLuint GeometryBuffer::GetAlbedoTexture()
{
	return mTexture_Albedo;
}

GLuint GeometryBuffer::GetDepthTexture()
{
	return mTexture_Depth;
}

GLuint GeometryBuffer::GetSpecColorTexture()
{
	return mTexture_SpecColor;
}

GLuint GeometryBuffer::GetMotionTexture()
{
	return mTexture_Motion;
}

GLuint GeometryBuffer::GetEmissiveTexture()
{
	return mTexture_Emissive;
}

GLuint GeometryBuffer::GetFBO()
{
	return mFBO;
}
