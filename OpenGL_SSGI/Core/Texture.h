#pragma once
#include "afx.h"

struct TextureDesc
{
	GLenum wrapS = GL_REPEAT;
	GLenum wrapT = GL_REPEAT;

	GLenum minFilter = GL_LINEAR;
	GLenum magFilter = GL_LINEAR;

	GLint internalFormat = GL_RGBA;
	GLenum format = GL_RGBA;

	bool generateMipmaps = false;
	
	TextureDesc(GLenum _wrapS, GLenum _wrapT, 
		GLenum _minFilter, GLenum _magFilter, 
		GLint _internalFormat, GLenum _format, 
		bool _generateMipmaps)
	{
		wrapS = _wrapS;
		wrapT = _wrapT;

		minFilter = _minFilter;
		magFilter = _magFilter;

		internalFormat = _internalFormat;
		format = _format;

		generateMipmaps = _generateMipmaps;
	}
};

// Texture Descriptors
struct TexturePresets
{
	// PBR presets
	static TextureDesc Albedo() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_RGBA, GL_RGBA, true }; }
	static TextureDesc Roughness() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_R8, GL_RED, true }; }
	static TextureDesc Normal() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_RGB8, GL_RGB, true }; }
	static TextureDesc AO() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_R8, GL_RED, true }; }
	static TextureDesc Metallic() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_R8, GL_RED, true }; }

	// Not part of PBR
	static TextureDesc HDR() { return { GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR, GL_RGB16F, GL_RGB, false }; }
	static TextureDesc Specular() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_RGB8, GL_RGB, true }; }
	static TextureDesc Reflection() { return { GL_REPEAT, GL_REPEAT, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, GL_RGB8, GL_RGB, true }; }
};

class Texture
{
public:
	Texture();
	Texture(glm::vec2 _size, TextureDesc _textureDesc);
	~Texture();

	bool Load(const std::string& _path, bool _srgb = false);

	bool Load(const std::string& _path, const TextureDesc& _desc);
	bool LoadFromMemory(const unsigned char* _data, int _width, int _height, int _channels);
	bool LoadFromMemory(const unsigned char* _data, int _width, int _height, int _channels, GLint _internalFormat, GLenum _format);

	void CreateTexture(glm::vec2 _size, const TextureDesc& _desc);
	void CreateCubemap(uint32_t _size, GLint _minFilter, GLint _magFilter, bool _generateMipmap);

	bool LoadCubeTexture(std::vector<std::string>& _filePaths);
	void FlipVertically(bool _flip);
	void Bind();
	void Unbind();

	bool SetPixels(uint8_t* _pixels, int _width, int _height, int _channel);

	GLuint GetId();
private:
	void FlipImageVertically(unsigned char* _data, int _width, int _height, int _channels);
	void ApplyTextureParams(GLenum _target, const TextureDesc& _desc);

	std::string mPath;
	int mWidth;
	int mHeight;
	int mChannel;

	GLuint mTextureId;
};