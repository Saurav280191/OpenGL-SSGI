/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShaderLoader.h
 * Description : Helper class header to create shaders
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "Base.h"
#include "ShaderProgram.h"

class ShaderLoader
{
public:	
	// Used to create a vertex and fragment shader pogram
	static Ref<ShaderProgram> CreateProgram(std::string _shaderProgramName, const char* _vertexShaderFilepath, const char* _fragmentShaderFilepath);
	
	// Used to create a compute shader pogram
	static Ref<ShaderProgram> CreateProgram(std::string _shaderProgramName, const char* _computeShaderFilepath);
};
