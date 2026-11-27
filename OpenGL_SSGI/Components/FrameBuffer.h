/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : FrameBuffer.h
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

struct FBAttachmentDesc {
	GLenum internalFormat; // GL_RGBA16F, GL_R16F, GL_RG16F, GL_RGBA8
	GLenum format;         // GL_RGBA, GL_RED, GL_RG
	GLenum type;           // GL_HALF_FLOAT, GL_FLOAT, GL_UNSIGNED_BYTE
	GLenum attachment = GL_COLOR_ATTACHMENT0;
	GLint  minFilter = GL_NEAREST;
	GLint  magFilter = GL_NEAREST;
	GLint  wrapS = GL_CLAMP_TO_EDGE;
	GLint  wrapT = GL_CLAMP_TO_EDGE;
	bool   isInteger = false; // For integer render targets (GL_R8UI etc.)
};


class FrameBuffer
{
public:
	FrameBuffer();
	~FrameBuffer();

	bool Initialize(GLsizei _width, GLsizei _height,
		const std::vector<FBAttachmentDesc>& _colorDescs,
		GLenum _depthInternalFormat = 0);

	void Bind();
	void Unbind();
	void Resize(GLsizei _width, GLsizei _height);

	GLuint GetFBO() const { return mFBO; }
	GLuint GetColorTexture(size_t _index) const;
	GLuint GetDepthTexture() { return mDepthTexture; };

	void CopyToFramebuffer(int _width, int _height, FrameBuffer& _dest);
private:
	// Deletes GL objects
	void Destroy();

	GLsizei mWidth = 0, mHeight = 0;
	GLuint mFBO = 0;
	GLuint mDepthTexture;

	// Texture Ids per colro attachment
	std::vector<GLuint> mColorTextures;
	// Stored descriptors
	std::vector<FBAttachmentDesc> mColorDescs;
};

