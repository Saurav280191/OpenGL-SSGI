/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : FrameBuffer.cpp
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Framebuffer.h"
#include "Application.h"

FrameBuffer::FrameBuffer():
	mFBO(0),
    mColorTextures({}),
    mDepthTexture(0)
{

}

FrameBuffer::~FrameBuffer()
{
#ifdef _DEBUG 
    std::cout << "Destroying Framebuffer!" << std::endl;
#endif 

    Destroy();

#ifdef _DEBUG 
	std::cout << "Destroyed Framebuffer!" << std::endl;
#endif 
}

bool FrameBuffer::Initialize(GLsizei _width, GLsizei _height, 
    const std::vector<FBAttachmentDesc>& _colorDescs, 
    GLenum _depthInternalFormat)
{
    // Destroy if previously created
    Destroy(); 

    mWidth = _width; 
    mHeight = _height;
    mColorDescs = _colorDescs;
    mColorTextures.resize(_colorDescs.size());

    glGenFramebuffers(1, &mFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, mFBO);

    // Create color textures
    for (size_t i = 0; i < _colorDescs.size(); ++i) 
    {
        const auto& d = _colorDescs[i];
        glGenTextures(1, &mColorTextures[i]);
        glBindTexture(GL_TEXTURE_2D, mColorTextures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, d.internalFormat, _width, _height, 0, d.format, d.type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, d.minFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, d.magFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, d.wrapS);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, d.wrapT);

        GLenum attach = GL_COLOR_ATTACHMENT0 + (GLenum)i;
        glFramebufferTexture2D(GL_FRAMEBUFFER, attach, GL_TEXTURE_2D, mColorTextures[i], 0);
    }

    // Depth (optional)
    if (_depthInternalFormat != 0) 
    {
        glGenTextures(1, &mDepthTexture);
        glBindTexture(GL_TEXTURE_2D, mDepthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, _depthInternalFormat, _width, _height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, mDepthTexture, 0);
    }

    // Set draw buffers
    std::vector<GLenum> drawBuffers;
    
    for (size_t i = 0; i < mColorTextures.size(); ++i)
    {
        drawBuffers.push_back(GL_COLOR_ATTACHMENT0 + (GLenum)i);
    }

    glDrawBuffers((GLsizei)drawBuffers.size(), drawBuffers.data());

    bool ok = (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return ok;
}

void FrameBuffer::Bind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void FrameBuffer::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FrameBuffer::Resize(GLsizei _width, GLsizei _height)
{
    Initialize(_width, _height, mColorDescs, mDepthTexture ? GL_DEPTH_COMPONENT32F : 0);
}

GLuint FrameBuffer::GetColorTexture(size_t _index) const
{
    if (_index >= mColorTextures.size()) 
        return 0;

    return mColorTextures[_index];
}

void FrameBuffer::CopyToFramebuffer(int _width, int _height, FrameBuffer& _dest)
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, mFBO);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _dest.GetFBO());

    glBlitFramebuffer(
        0, 0, _width, _height,
        0, 0, _width, _height,
        GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT,
        GL_NEAREST
    );

    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
}

void FrameBuffer::Destroy()
{
    if (mFBO) 
    {
        glDeleteFramebuffers(1, &mFBO);
        mFBO = 0;
    }

    if (!mColorTextures.empty()) 
    {
        glDeleteTextures((GLsizei)mColorTextures.size(), mColorTextures.data());
        mColorTextures.clear();
    }

    if (mDepthTexture) 
    {
        glDeleteTextures(1, &mDepthTexture);
        mDepthTexture = 0;
    }
}