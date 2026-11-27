/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShaderProgram.h
 * Description : Shader class header
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include <fstream>
#include "Texture.h"

class ShaderProgram
{
public:	
	ShaderProgram(std::string _shaderProgramName, const char* _vertexShaderFilepath, const char* _fragmentShaderFilepath);
	ShaderProgram(std::string _shaderProgramName, const char* _computeShaderFilepath);
	~ShaderProgram();

	void Enable();
	void Disable();

	void SetInt(const char* _uniformName, int _value);
	void SetBool(const char* _uniformName, bool _value);
	void SetFloat(const char* _uniformName, float _value);
	void SetVec2(const char* _uniformName, glm::vec2 _value);
	void SetVec3(const char* _uniformName, glm::vec3 _value);
	void SetVec4(const char* _uniformName, glm::vec4 _value);

	void SetMat4(const char* _uniformName, glm::mat4 _value);
	// Passes the texture to texture slot
	void SetTexture2D(int _textureSlot, Texture* _texture);
	// Passes the cubemap to texture slot
	void SetCubeMap(int _textureSlot, Texture* _texture);
	// Passes the texture to texture slot and set slot id at uniform sampler's location  
	void SetTextureForUniformSampler(const char* _uniformName, GLenum _textureSlot, Texture* _texture);
	// Passes the CubeMap to texture slot and set slot id at uniform sampler's location  
	void SetCubeMapForUniformSampler(const char* _samplerName, GLenum _textureSlot, Texture* _texture);
	// Passes the CubeMap to texture slot and set slot id at uniform sampler's location  
	void SetCubeMapForUniformSampler(const char* _samplerName, GLenum _textureSlot, GLuint _textureId);
	// Passes the texture Id to texture slot and set slot id at uniform sampler's location  
	void SetTextureForUniformSampler(const char* _samplerName, GLenum _textureSlot, GLuint _textureId);
private:
	GLuint CreateShader(GLenum _shaderType, const char* _shaderName);
	std::string ReadShaderFile(const char* _filename);
	void PrintErrorDetails(bool _isShader, GLuint _id, const char* _name);

	GLuint mShaderProgramId;
	std::string mShaderProgramName;
};