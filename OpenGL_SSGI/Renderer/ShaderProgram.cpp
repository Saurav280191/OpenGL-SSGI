/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : ShaderProgram.cpp
 * Description : Shader class source
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "ShaderProgram.h" 
#include "Application.h"

ShaderProgram::ShaderProgram(std::string _shaderProgramName, const char* _vertexShaderFilepath, const char* _fragmentShaderFilepath):
	mShaderProgramId(0),
	mShaderProgramName(_shaderProgramName)
{
	std::string absoluteVertexShaderFilepath = (Application::GetInstance()->GetApplicationDir() + std::string("/") + std::string(_vertexShaderFilepath));
	std::string absoluteFragmentShaderFilepath = (Application::GetInstance()->GetApplicationDir() + std::string("/") + std::string(_fragmentShaderFilepath));

	_vertexShaderFilepath = absoluteVertexShaderFilepath.c_str();
	_fragmentShaderFilepath = absoluteFragmentShaderFilepath.c_str();

	// Create the shaders from the filepath
	GLuint vertexShaderID = CreateShader(GL_VERTEX_SHADER, _vertexShaderFilepath);
	GLuint fragmentShaderID = CreateShader(GL_FRAGMENT_SHADER, _fragmentShaderFilepath);

	// Create the program handle, attach the shaders and link it
	mShaderProgramId = glCreateProgram();
	glAttachShader(mShaderProgramId, vertexShaderID);
	glAttachShader(mShaderProgramId, fragmentShaderID);
	glLinkProgram(mShaderProgramId);

	// Check for link errors
	int link_result = 0;
	glGetProgramiv(mShaderProgramId, GL_LINK_STATUS, &link_result);

	if (link_result == GL_FALSE)
	{
		PrintErrorDetails(false, mShaderProgramId, mShaderProgramName.c_str());
		return;
	}

	glDeleteShader(vertexShaderID);
	glDeleteShader(fragmentShaderID);

#ifdef _DEBUG
	std::cout << "Created shader program named: " << _shaderProgramName << std::endl;
#endif
}

ShaderProgram::ShaderProgram(std::string _shaderProgramName, const char* _computeShaderFilepath) :
	mShaderProgramId(0),
	mShaderProgramName(_shaderProgramName)
{
	std::string absoluteComputeShaderFilepath = (Application::GetInstance()->GetApplicationDir() + std::string("/") + std::string(_computeShaderFilepath));
	GLuint computeShaderId = CreateShader(GL_COMPUTE_SHADER, absoluteComputeShaderFilepath.c_str());
	
	// Create the program, attach, link
	mShaderProgramId = glCreateProgram();
	glAttachShader(mShaderProgramId, computeShaderId);
	glLinkProgram(mShaderProgramId);

	// Check for link errors
	int link_result = 0;
	glGetProgramiv(mShaderProgramId, GL_LINK_STATUS, &link_result);

	if (link_result == GL_FALSE)
	{
		PrintErrorDetails(false, mShaderProgramId, mShaderProgramName.c_str());
		glDeleteShader(computeShaderId);
		return;
	}

	// Shader object no longer needed after linking
	glDeleteShader(computeShaderId);

#ifdef _DEBUG
	std::cout << "Created compute shader program: " << _shaderProgramName << std::endl;
#endif
}

ShaderProgram::~ShaderProgram()
{
	glDeleteProgram(mShaderProgramId);

#ifdef _DEBUG
	std::cout << "Deleted shader program named: " << mShaderProgramName << std::endl;
#endif
}

void ShaderProgram::Enable()
{
	glUseProgram(mShaderProgramId);
}

void ShaderProgram::Disable()
{
	glUseProgram(0);
}

void ShaderProgram::SetInt(const char* _uniformName, int _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform1i(location, static_cast<GLint>(_value));
}

void ShaderProgram::SetBool(const char* _uniformName, bool _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform1i(location, static_cast<GLint>(_value));
}

void ShaderProgram::SetFloat(const char* _uniformName, float _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform1f(location, static_cast<GLfloat>(_value));
}

void ShaderProgram::SetMat4(const char* _uniformName, glm::mat4 _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(_value));
}

void ShaderProgram::SetVec2(const char* _uniformName, glm::vec2 _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform2fv(location, 1, glm::value_ptr(_value));
}

void ShaderProgram::SetVec3(const char* _uniformName, glm::vec3 _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform3fv(location, 1, glm::value_ptr(_value));
}

void ShaderProgram::SetVec4(const char* _uniformName, glm::vec4 _value)
{
	GLint location = glGetUniformLocation(mShaderProgramId, _uniformName);
	glUniform4fv(location, 1, glm::value_ptr(_value));
}

void ShaderProgram::SetTexture2D(int _textureSlot, Texture* _texture)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_2D, _texture->GetId());
}

void ShaderProgram::SetCubeMap(int _textureSlot, Texture* _texture)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_CUBE_MAP, _texture->GetId());
}

void ShaderProgram::SetTextureForUniformSampler(const char* _samplerName, GLenum _textureSlot, Texture* _texture)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_2D, _texture->GetId());
	SetInt(_samplerName, _textureSlot);
}

void ShaderProgram::SetCubeMapForUniformSampler(const char* _samplerName, GLenum _textureSlot, Texture* _texture)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_CUBE_MAP, _texture->GetId());
	SetInt(_samplerName, _textureSlot);
}

void ShaderProgram::SetCubeMapForUniformSampler(const char* _samplerName, GLenum _textureSlot, GLuint _textureId)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_CUBE_MAP, _textureId);
	SetInt(_samplerName, _textureSlot);
}

void ShaderProgram::SetTextureForUniformSampler(const char* _samplerName, GLenum _textureSlot, GLuint _textureId)
{
	glActiveTexture(GL_TEXTURE0 + _textureSlot);
	glBindTexture(GL_TEXTURE_2D, _textureId);
	SetInt(_samplerName, _textureSlot);
}

GLuint ShaderProgram::CreateShader(GLenum _shaderType, const char* _shaderName)
{
	// Read the shader files and save the source code as strings
	std::string shaderSource = ReadShaderFile(_shaderName);

	// Populate the Shader Object (ID) and compile
	mShaderProgramId = glCreateShader(_shaderType);
	const char* shaderSourceCStr = shaderSource.c_str();
	int length = (int)shaderSource.size();
	glShaderSource(mShaderProgramId, 1, &shaderSourceCStr, &length);

	glCompileShader(mShaderProgramId);

	// Check for errors
	int compile_result = 0;
	glGetShaderiv(mShaderProgramId, GL_COMPILE_STATUS, &compile_result);

	if (compile_result == GL_FALSE)
	{
		PrintErrorDetails(true, mShaderProgramId, _shaderName);
		return 0;
	}

	return mShaderProgramId;
}

std::string ShaderProgram::ReadShaderFile(const char* _filename)
{
	// Open the file for reading
	std::ifstream file(_filename, std::ios::in);
	std::string shaderCode;

	// Ensure the file is open and readable
	if (!file.good()) 
	{
		std::cout << "Cannot read file:  " << _filename << std::endl;
		return "";
	}

	// Determine the size of of the file in characters and resize the string variable to accomodate
	file.seekg(0, std::ios::end);
	shaderCode.resize((unsigned int)file.tellg());

	// Set the position of the next character to be read back to the beginning
	file.seekg(0, std::ios::beg);
	// Extract the contents of the file and store in the string variable
	file.read(&shaderCode[0], shaderCode.size());
	file.close();
	return shaderCode;
}

void ShaderProgram::PrintErrorDetails(bool _isShader, GLuint _id, const char* _name)
{
	int infoLogLength = 0;
	// Retrieve the length of characters needed to contain the info log
	(_isShader == true) ? glGetShaderiv(_id, GL_INFO_LOG_LENGTH, &infoLogLength) : glGetProgramiv(_id, GL_INFO_LOG_LENGTH, &infoLogLength);
	std::vector<char> log(infoLogLength);

	// Retrieve the log info and populate log variable
	(_isShader == true) ? glGetShaderInfoLog(_id, infoLogLength, NULL, &log[0]) : glGetProgramInfoLog(_id, infoLogLength, NULL, &log[0]);
	std::cout << "Error compiling " << ((_isShader == true) ? "shader" : "program") << ": " << _name << std::endl;
	std::cout << &log[0] << std::endl;
}
