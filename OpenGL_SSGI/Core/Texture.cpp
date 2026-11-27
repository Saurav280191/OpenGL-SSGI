#include "Texture.h"
#include <string>
#include <stb_image.h>
#include "Application.h"

Texture::Texture():
	mPath(""),
	mChannel(3),
	mWidth(0),
	mHeight(0),
	mTextureId(0)
{

}

Texture::Texture(glm::vec2 _size, TextureDesc _textureDesc) :
	mPath(""),
	mChannel(3),
	mWidth(0),
	mHeight(0),
	mTextureId(0)
{
	CreateTexture(_size, _textureDesc);
}

Texture::~Texture()
{
#ifdef _DEBUG
	std::cout << "Deleted texture with path: " << mPath << std::endl;
#endif
}

bool Texture::Load(const std::string& _path, bool _srgb)
{
	FlipVertically(true);
	mPath = Application::GetInstance()->GetApplicationDir() + "/" + _path;

	int width, height, nrComponents;
	unsigned char* data = stbi_load(mPath.c_str(), &width, &height, &nrComponents, 0);
	if (!data)
	{
		std::cout << "Texture failed to load at path: " << mPath << std::endl;
		FlipVertically(false);
		return false;
	}

	GLenum format = GL_RGB;
	GLenum internalFormat = _srgb ? GL_SRGB8 : GL_RGB8;

	if (nrComponents == 1)
	{
		format = GL_RED;
		internalFormat = GL_R8;              // single channel is never sRGB
	}
	else if (nrComponents == 2)
	{
		format = GL_RG;
		internalFormat = GL_RG8;             // never sRGB
	}
	else if (nrComponents == 4)
	{
		format = GL_RGBA;
		internalFormat = _srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;   // alpha stays linear automatically
	}

	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_2D, mTextureId);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glBindTexture(GL_TEXTURE_2D, 0);
	stbi_image_free(data);
	FlipVertically(false);

	mWidth = width; 
	mHeight = height; 
	mChannel = nrComponents;
	return true;
}

bool Texture::Load(const std::string& _path, const TextureDesc& _desc)
{
	FlipVertically(true);
	mPath = Application::GetInstance()->GetApplicationDir() + "/" + _path;
	
	bool isHDR = _path.ends_with(".hdr");
	GLenum type = isHDR ? GL_FLOAT : GL_UNSIGNED_BYTE;
	
	int requestedChannels = (_desc.format == GL_RGBA) ? 4 : 3;

	void* data = nullptr;

	if (isHDR)
	{
		data = stbi_loadf(mPath.c_str(), &mWidth, &mHeight, &mChannel, requestedChannels);
	}
	else
	{
		data = stbi_load(mPath.c_str(), &mWidth, &mHeight, &mChannel, requestedChannels);
	}


	if (!data)
	{
		printf("Failed to load texture from: %s\n", mPath.c_str());
		return false;
	}

	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_2D, mTextureId);
	
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexImage2D(GL_TEXTURE_2D, 0, _desc.internalFormat, mWidth, mHeight, 0, _desc.format, type, data);

	ApplyTextureParams(GL_TEXTURE_2D, _desc);

	if (_desc.generateMipmaps)
		glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(data);
	FlipVertically(false);

	return true;
}

bool Texture::LoadFromMemory(const unsigned char* _data, int _width, int _height, int _channels)
{
	if (!_data)
	{
		return false;
	}

	//FlipImageVertically(const_cast<unsigned char*>(_data), _width, _height, _channels);

	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_2D, mTextureId);

	// Texture parameters
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Determine format
	GLint format = GL_RGB;
	
	if (_channels == 4) 
		format = GL_RGBA;
	else if (_channels == 1) 
		format = GL_RED;

	// Upload pixel data
	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		format,
		_width,
		_height,
		0,
		format,
		GL_UNSIGNED_BYTE,
		_data
	);

	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	mWidth = _width;
	mHeight = _height;
	mChannel = _channels;

	return true;
}

bool Texture::LoadFromMemory(const unsigned char* _data, int _width, int _height, int _channels, GLint _internalFormat, GLenum _format)
{
	if (!_data)
	{
		return false;
	}

	//FlipImageVertically(const_cast<unsigned char*>(_data), _width, _height, _channels);

	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_2D, mTextureId);

	// Texture parameters
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Upload pixel data
	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		_internalFormat,
		_width,
		_height,
		0,
		_format,
		GL_UNSIGNED_BYTE,
		_data
	);

	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	mWidth = _width;
	mHeight = _height;
	mChannel = _channels;

	return true;
}

void Texture::CreateTexture(glm::vec2 _size, const TextureDesc& _desc)
{
	glGenTextures(1, &mTextureId);

	glBindTexture(GL_TEXTURE_2D, mTextureId);
	glTexImage2D(GL_TEXTURE_2D, 0, _desc.internalFormat, (GLsizei)_size.x, (GLsizei)_size.y, 0, _desc.format, GL_FLOAT, 0);

	if (_desc.internalFormat == GL_RG16F)
	{
		std::cout << "Internal format is GL_RG16F" << std::endl;
	}
	
	if (_desc.format == GL_RG)
	{
		std::cout << "Format is GL_RG" << std::endl;
	}

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, _desc.wrapS);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, _desc.wrapT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, _desc.minFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, _desc.magFilter);

	if (_desc.generateMipmaps)
	{
		glGenerateMipmap(GL_TEXTURE_2D);
	}

	mWidth = (int)_size.x;
	mHeight = (int)_size.y;
	mChannel = 2;
}

void Texture::CreateCubemap(uint32_t _size, GLint _minFilter, GLint _magFilter, bool _generateMipmap)
{
		glGenTextures(1, &mTextureId);
		glBindTexture(GL_TEXTURE_CUBE_MAP, mTextureId);

		// Allocate each face
		for (uint32_t i = 0; i < 6; ++i)
		{
			glTexImage2D(
				GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
				0,
				GL_RGB16F,
				_size,
				_size,
				0,
				GL_RGB,           
				GL_FLOAT,              
				nullptr	// No CPU data
			);
		}

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, _minFilter);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, _magFilter);

		if (_generateMipmap)
		{
			glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
		}

		//glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Texture::FlipImageVertically(unsigned char* _data, int _width, int _height, int _channels)
{
	int stride = _width * _channels;
	std::vector<unsigned char> row(stride);

	for (int y = 0; y < _height / 2; y++)
	{
		unsigned char* rowTop = _data + y * stride;
		unsigned char* rowBottom = _data + (_height - y - 1) * stride;

		memcpy(row.data(), rowTop, stride);
		memcpy(rowTop, rowBottom, stride);
		memcpy(rowBottom, row.data(), stride);
	}
}

void Texture::ApplyTextureParams(GLenum _target, const TextureDesc& _desc)
{
	glTexParameteri(_target, GL_TEXTURE_WRAP_S, _desc.wrapS);
	glTexParameteri(_target, GL_TEXTURE_WRAP_T, _desc.wrapT);
	glTexParameteri(_target, GL_TEXTURE_MIN_FILTER, _desc.minFilter);
	glTexParameteri(_target, GL_TEXTURE_MAG_FILTER, _desc.magFilter);
}

bool Texture::LoadCubeTexture(std::vector<std::string>& _filePaths)
{
	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_CUBE_MAP, mTextureId);
	stbi_set_flip_vertically_on_load(false);

	int imageWidth;
	int imageHeight;
	int imageComponents;

	for (int i = 0; i < 6; ++i)
	{
		// Load each image separately
		unsigned char* imageData = stbi_load(_filePaths[i].c_str(), &imageWidth, &imageHeight, &imageComponents, 0);
		
		if (!imageData)
		{
			std::cout << "Unable to load image from: " << _filePaths[i].c_str() << std::endl;
			return false;
		}

		// Set loadedComponents according to channels
		GLint loadedComponents = (imageComponents == 4) ? GL_RGBA : GL_RGB;

		// Populate the textures with the image data
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
			0, loadedComponents, imageWidth, imageHeight, 0,
			loadedComponents, GL_UNSIGNED_BYTE, imageData);

		// Free image
		stbi_image_free(imageData);
	}

	// Set Texture Wrapping
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	
	// Set Texture Filtering
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Generate mipmaps after all faces are loaded
	glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
	
	// Unbind after complete setup
	glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

	return true;
}

void Texture::FlipVertically(bool _flip)
{
	stbi_set_flip_vertically_on_load(_flip);
}

void Texture::Bind()
{
	glBindTexture(GL_TEXTURE_2D, mTextureId);
}

void Texture::Unbind()
{
	glBindTexture(GL_TEXTURE_2D, 0);
}

bool Texture::SetPixels(uint8_t* _pixels, int _width, int _height, int _channel)
{
	if (!_pixels)
	{
		printf("Failed to set pixels for texture: Pixel data is null\n");
		return false;
	}

	// Generate and bind OpenGL texture
	glGenTextures(1, &mTextureId);
	glBindTexture(GL_TEXTURE_2D, mTextureId);

	// Store metadata
	mPath.clear();
	mWidth = _width;
	mHeight = _height;
	mChannel = _channel;

	// Choose format and internal format
	GLenum format = GL_RED;
	GLenum internalFormat = GL_R8;

	switch (_channel)
	{
	case 1:
		format = GL_RED;
		internalFormat = GL_R8;
		break;
	case 3:
		format = GL_RGB;
		internalFormat = GL_RGB8;
		break;
	case 4:
		format = GL_RGBA;
		internalFormat = GL_RGBA8;
		break;
	default:
		printf("Unsupported channel count: %d\n", _channel);
		glBindTexture(GL_TEXTURE_2D, 0);
		return false;
	}

	// Upload pixel data to GPU
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, mWidth, mHeight, 0, format, GL_UNSIGNED_BYTE, _pixels);

	// Texture parameters
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	// Generate mipmaps
	glGenerateMipmap(GL_TEXTURE_2D);

	// Optional: copy data to local memory for later use
	size_t size = static_cast<size_t>(_width) * _height * _channel;
	unsigned char* data = new uint8_t[size];
	memcpy(data, _pixels, size);

	// Unbind texture
	glBindTexture(GL_TEXTURE_2D, 0);

	return true;
}

GLuint Texture::GetId()
{
	return mTextureId;
}
