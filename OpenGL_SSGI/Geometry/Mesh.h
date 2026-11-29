/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Mesh.h
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Base.h"
// Header for Vertex Array
#include "VertexArray.h"
// Header for setting texture
#include "Texture.h"
#include "ShaderProgram.h"

struct Vertex
{
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 uv;
	glm::vec4 tangent;
	//glm::vec3 bitangent;

	Vertex():
		position(0.0f),
		normal(0.0f),
		uv(0.0f),
		tangent(0.0f) 
	{

	}
	
	Vertex(glm::vec3 _position, glm::vec3 _normal, glm::vec2 _uv) : 
		position(_position),
		normal(_normal),
		uv(_uv),
		tangent(0.0f)
	{

	}


	Vertex(glm::vec3 _position, glm::vec3 _normal, glm::vec2 _uv, glm::vec4 _tangent) :
		position(_position),
		normal(_normal),
		uv(_uv),
		tangent(_tangent)
	{

	}
};

enum DrawMode
{
	TRIANGLES,
	LINES,
	LINE_LOOP,
	LINE_STRIP
};

struct Material
{
	// Colors
	glm::vec3 albedoColor = glm::vec3(1.0f);		

	// Textures
	Texture* albedoMap = nullptr;
	Texture* normalMap = nullptr;					
	Texture* metallicMap = nullptr;					
	Texture* roughnessMap = nullptr;					
	Texture* metallicRoughnessMap = nullptr;					
	Texture* aoMap = nullptr;					
	Texture* opacityMap = nullptr;					
	
	// Texture offsets and tiling
	glm::vec2 albedoTextureOffset = glm::vec2(0.0f);
	glm::vec2 albedoTextureTiling = glm::vec2(1.0f);	

	float shininess = 32.0f;
	float opacity = 1.0f;
	
	glm::vec3 emissiveColor = glm::vec3(0.0f);

#pragma region Ambient Functions

	void SetAlbedoColor(glm::vec3 _color)
	{
		albedoColor = _color;
	}

	void SetAlbedoColor(float _r, float _g, float _b)
	{
		albedoColor = glm::vec3(_r, _g, _b);
	}

	void SetAlbedoColor32(float _r, float _g, float _b)
	{
		albedoColor = glm::vec3(_r / 256.0f, _g / 256.0f, _b / 256.0f);
	}

	void SetAlbedoMap(Texture* _texture)
	{
		albedoMap = _texture;
	}

	void SetAlbedoTextureOffset(float _offsetX, float _offsetY)
	{
		albedoTextureOffset = { _offsetX, _offsetY };
	}

	void SetAlbedoTextureTiling(float _tilingX, float _tilingY)
	{
		albedoTextureTiling = { _tilingX, _tilingY };
	}
#pragma endregion

	void SetNormalMap(Texture* _texture)
	{
		normalMap = _texture;
	}

	void SetOpacity(float _opacity)
	{
		opacity = _opacity;
	}

	void SetOpacityMap(Texture* _texture)
	{
		opacityMap = _texture;
	}

	void SetEmissiveColor(glm::vec3 _emissiveColor)
	{
		emissiveColor = _emissiveColor;
	}

	void SetMetallicMap(Texture* _texture)
	{
		metallicMap = _texture;
	}

	void SetRoughnessMap(Texture* _texture)
	{
		roughnessMap = _texture;
	}
	
	void SetMetallicRoughnessMap(Texture* _texture)
	{
		metallicRoughnessMap = _texture;
	}

	void SetAoMap(Texture* _texture)
	{
		aoMap = _texture;
	}
};

class Mesh
{
public:
	Mesh();
	~Mesh();

	// Sets vertices, and indices for the mesh.
	// Sets up VBO, and EBO.
	void Create(std::vector<Vertex>& _vertices, std::vector<GLuint>& _indices, int _numInstances = 1);
	
	void ComputeTangents(std::vector<Vertex>& _vertices, std::vector<GLuint>& _indices);

	// Passes material info to shader and draw elements. If _modelMatrices.size() > 0 drawInstances will be used
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices = {});

	void Delete();

	std::vector<Vertex>& GetVertices();
	std::vector<GLuint>& GetIndices();

	void ChangeDrawMode(DrawMode _drawMode);

	// Funtions to show and hide mesh
	void Show();
	void Hide();

	// To update mesh later
	void EnableDynamicDraw();
	// Udpates vertices in mesh
	void UpdateMeshVertices(std::vector<Vertex> _vertices);

	// Returns the pointer for the attached material
	Material* GetMaterial();
	VertexArray* GetVertexArray();
	unsigned int GetInstanceVBO();
private:
	VertexArray* mVertexArray;			// Vertex Array for mesh

	std::vector<Vertex> mVertices;		// Vertices
	std::vector<GLuint> mIndices;		// Indices

	unsigned int mVBO;					// Vertex Buffer Object
	unsigned int mInstanceVBO;			// Instance Vertex Buffer Object
	unsigned int mEBO;					// Element Buffer Object

	Material mMaterial;					// Material for mesh
	
	bool mDynamicDrawing;				// If true, usage will be set to GL_DYNAMIC_DRAW while creating mesh
	GLenum mGlDrawMode;					// Default is GL_TRIANGLES
	bool mShow;							// Show the mesh when true
};