/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShaderLoader.cpp
 * Description : Helper class source to create shaders
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "ShaderLoader.h" 

Ref<ShaderProgram> ShaderLoader::CreateProgram(std::string _shaderProgramName, const char* _vertexShaderFilepath, const char* _fragmentShaderFilepath)
{
	Ref<ShaderProgram> shaderProgram = CreateRef<ShaderProgram>(_shaderProgramName, _vertexShaderFilepath, _fragmentShaderFilepath);
	return shaderProgram;
}

Ref<ShaderProgram> ShaderLoader::CreateProgram(std::string _shaderProgramName, const char* _computeShaderFilepath)
{
	Ref<ShaderProgram> shaderProgram = CreateRef<ShaderProgram>(_shaderProgramName, _computeShaderFilepath);
	return shaderProgram;
}