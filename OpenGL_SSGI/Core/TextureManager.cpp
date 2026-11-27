#include "TextureManager.h"

TextureManager* TextureManager::mInstance = nullptr;

TextureManager* TextureManager::GetInstance()
{
	if (!mInstance)
		mInstance = new TextureManager();
	
	return mInstance;
}

Texture* TextureManager::LoadTexture(std::string _textureName, const std::string& _path, const TextureDesc& _desc)
{
	if(mTextureMap.find(_textureName) != mTextureMap.end())
	{
		std::cout << "Texture with name: " << _textureName << " already registered!\n";
		return mTextureMap[_textureName];
	}

	Texture* texture = new Texture();
	
	if (texture->Load(_path, _desc))
	{
		mTextureMap.insert({_textureName, texture});

#ifdef _DEBUG
	std::cout << "Registered new texture with name: " << _textureName << "\n";
#endif
		return texture;
	}
	else
	{
		return nullptr;
	}
}

void TextureManager::AddTexture(std::string _textureName, Texture* _texture)
{
	mTextureMap.insert({ _textureName, _texture });
}

Texture* TextureManager::GetLoadedTexture(std::string _textureName)
{
	if (mTextureMap.find(_textureName) != mTextureMap.end())
	{
		return mTextureMap[_textureName];
	}
	else
	{
		std::cout << "Could not find a registerd texture with name: " << _textureName << "\n";
		return nullptr;
	}
}

void TextureManager::UnbindAllTextures()
{
	for (auto&[name, texture] : mTextureMap)
	{
#ifdef _DEBUG
		std::cout << "Unbinding texture named: " << name << "\n";
#endif
		texture->Unbind();
	}
}
