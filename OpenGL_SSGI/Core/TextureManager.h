#pragma once
#include "afx.h"
#include "unordered_map"
#include "Texture.h"

class TextureManager
{
public:
	static TextureManager* GetInstance();

	// Loads the texture and adds _textureName, Texture* pair to map
	Texture* LoadTexture(std::string _textureName, const std::string& _path, const TextureDesc& _desc);
	
	// Adds Texture name and ptr pair to map
	void AddTexture(std::string _textureName, Texture* _texture);

	// Returns a texture pointer with name _textureName
	Texture* GetLoadedTexture(std::string _textureName);

	void UnbindAllTextures();
private:
	static TextureManager* mInstance;

	std::unordered_map<std::string, Texture*> mTextureMap;
};