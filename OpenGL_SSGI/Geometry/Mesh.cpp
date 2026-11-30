/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : Mesh.cpp
 * Description : Author : Saurav Sikarwar
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "Mesh.h"
#include "Application.h"

const GLenum ALBEDO_MAP_TEXTURE_SLOT = 3;
const GLenum NORMAL_MAP_TEXTURE_SLOT = 4;
const GLenum METALLIC_MAP_TEXTURE_SLOT = 5;
const GLenum ROUGHNESS_MAP_TEXTURE_SLOT = 6;
const GLenum METALLICROUGHNESS_MAP_TEXTURE_SLOT = 7;
const GLenum AO_MAP_TEXTURE_SLOT = 8;
const GLenum OPACITY_MAP_TEXTURE_SLOT = 9;

Mesh::Mesh() :
	mVertexArray(new VertexArray()),
	mVBO(0),
	mInstanceVBO(0),
	mEBO(0),
	mMaterial(),
	mGlDrawMode(GL_TRIANGLES),
	mShow(true),
	mDynamicDrawing(false)
{

}

Mesh::~Mesh()
{
#ifdef _DEBUG
	std::cout << "Deleting mesh" << std::endl;
#endif

	if (mVertexArray)
	{
		delete mVertexArray;
		mVertexArray = nullptr;
	}

	if (mVBO)
	{
		glDeleteBuffers(1, &mVBO);
		mVBO = 0;
	}

	if (mEBO)
	{
		glDeleteBuffers(1, &mEBO);
		mEBO = 0;
	}
#ifdef _DEBUG
	std::cout << "Deleted mesh!" << std::endl;
#endif
}

void Mesh::Create(std::vector<Vertex>& _vertices, std::vector<GLuint>& _indices, int _numInstances)
{
	// Generate VAO
	mVertexArray->Generate();
	// Bind VAO
	mVertexArray->Bind();

	mVertices = _vertices;
	mIndices = _indices;

	// Generate, Bind, and Create Vertex Buffer Data
	// Reserve ID for the buffer
	glGenBuffers(1, &mVBO);
	// Activate buffer
	glBindBuffer(GL_ARRAY_BUFFER, mVBO);
	// Allocate memory for vertex on VRAM 
	glBufferData(GL_ARRAY_BUFFER, mVertices.size() * sizeof(Vertex), mVertices.data(), mDynamicDrawing ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

	// Setup EBO to draw using indices
	// Reserve ID for the buffer
	glGenBuffers(1, &mEBO);
	// Activate buffer
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEBO);
	// Allocate memory for indices on VRAM 
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, mIndices.size() * sizeof(unsigned int), mIndices.data(), GL_STATIC_DRAW);

	// Enable VertexAttribArrays at location 0, and 1
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glEnableVertexAttribArray(2);
	glEnableVertexAttribArray(3);
	//glEnableVertexAttribArray(4);

	// Tell GPU how to interpret vertex data stored in VBO
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, position));
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, normal));
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, uv));
	glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, tangent));
	//glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, bitangent));

	// Setup InstancedVBO to draw multiple instances
	if (_numInstances > 1)
	{
		// Reserve ID for the buffer
		glGenBuffers(1, &mInstanceVBO);

		// Activate buffer
		glBindBuffer(GL_ARRAY_BUFFER, mInstanceVBO);

		// Allocate memory on VRAM for _numInstances model matrices (instance transforms)
		glBufferData(GL_ARRAY_BUFFER, _numInstances * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);

		// Set attribute pointers for matrix (each column is a vec4, needing 4 attributes)
		std::size_t vec4Size = sizeof(glm::vec4);

		for (GLuint i = 0; i < 3; i++)
		{
			glEnableVertexAttribArray(3 + i); // Attribute locations 3, 4, 5
			glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (GLvoid*)(i * vec4Size));
			glVertexAttribDivisor(3 + i, 1); // Advance per instance
		}
	}

	mVertexArray->UnBind();
}

void Mesh::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	if (!mShow || mMaterial.opacity < 0.5f)
	{
		return;
	}

	// Bind VAO
	mVertexArray->Bind();

	// Pass Colors to shader
	_shaderProgram->SetVec3("u_Material.albedoColor", mMaterial.albedoColor);

	// Pass shininess to shader
	_shaderProgram->SetFloat("u_Material.shininess", mMaterial.shininess);

	// Pass Transparency to shader
	_shaderProgram->SetFloat("u_Material.opacity", mMaterial.opacity);

	// Pass emissiveColor to shader
	_shaderProgram->SetVec3("u_Material.emissiveColor", mMaterial.emissiveColor);

	// Bind textures
	{
		// Diffuse Texture (For terrain there are multiple diffuse texture and are passed from terrain class)
		if (mMaterial.albedoMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_AlbedoMap", ALBEDO_MAP_TEXTURE_SLOT, mMaterial.albedoMap);

			// Pass DiffuseTexture info
			_shaderProgram->SetBool("u_Material.hasAlbedoMap", true);
			_shaderProgram->SetVec2("u_Material.albedoTextureOffset", mMaterial.albedoTextureOffset);
			_shaderProgram->SetVec2("u_Material.albedoTextureTiling", mMaterial.albedoTextureTiling);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasAlbedoMap", false);
		}

		// Normal map
		if (mMaterial.normalMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_NormalMap", NORMAL_MAP_TEXTURE_SLOT, mMaterial.normalMap);

			// Pass Normal info
			_shaderProgram->SetBool("u_Material.hasNormalMap", true);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasNormalMap", false);
		}

		// Metallic Texture
		if (mMaterial.metallicMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_MetallicMap", METALLIC_MAP_TEXTURE_SLOT, mMaterial.metallicMap);

			// Pass RoughnessTexture info
			_shaderProgram->SetBool("u_Material.hasMetallicMap", true);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasMetallicMap", false);
		}

		// Roughness Texture
		if (mMaterial.roughnessMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_RoughnessMap", ROUGHNESS_MAP_TEXTURE_SLOT, mMaterial.roughnessMap);

			// Pass RoughnessTexture info
			_shaderProgram->SetBool("u_Material.hasRoughnessMap", true);			
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasRoughnessMap", false);
		}

		// Metallic Roughness Texture
		if (mMaterial.metallicRoughnessMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_MetallicRoughnessMap", METALLICROUGHNESS_MAP_TEXTURE_SLOT, mMaterial.metallicRoughnessMap);

			// Pass MetallicRoughnessTexture info
			_shaderProgram->SetBool("u_Material.hasMetallicRoughnessMap", true);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasMetallicRoughnessMap", false);
		}

		//// AO Texture
		if (mMaterial.aoMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_AoMap", AO_MAP_TEXTURE_SLOT, mMaterial.aoMap);

			// Pass AoTexture info
			_shaderProgram->SetBool("u_Material.hasAoMap", true);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasAoMap", false);
		}

		//// Opacity Texture
		if (mMaterial.opacityMap)
		{
			_shaderProgram->SetTextureForUniformSampler("u_OpacityMap", OPACITY_MAP_TEXTURE_SLOT, mMaterial.opacityMap);

			// Pass AoTexture info
			_shaderProgram->SetBool("u_Material.hasOpacityMap", true);
		}
		else
		{
			_shaderProgram->SetBool("u_Material.hasOpacityMap", false);
		}
	}

	// Draw Elements
	if (_modelMatrices.empty())
	{
		glDrawElements(mGlDrawMode, static_cast<GLsizei>(mIndices.size()), GL_UNSIGNED_INT, 0);
	}
	else
	{
		glBindBuffer(GL_ARRAY_BUFFER, mInstanceVBO);
		glBufferSubData(GL_ARRAY_BUFFER, 0, _modelMatrices.size() * sizeof(glm::mat4), _modelMatrices.data());
		glDrawElementsInstanced(mGlDrawMode, static_cast<GLsizei>(mIndices.size()), GL_UNSIGNED_INT, 0, (GLsizei)_modelMatrices.size());
	}

	mVertexArray->UnBind();
}

void Mesh::Delete()
{
#ifdef _DEBUG
	std::cout << "Deleting mesh data" << std::endl;
#endif

	if (mVBO)
		glDeleteBuffers(1, &mVBO);

	if (mEBO)
		glDeleteBuffers(1, &mEBO);

	if (mInstanceVBO)
		glDeleteBuffers(1, &mInstanceVBO);

	if (mVertexArray)
	{
		delete mVertexArray;
		mVertexArray = nullptr;
	}

#ifdef _DEBUG
	std::cout << "Deleted mesh data!" << std::endl;
#endif
}

std::vector<Vertex>& Mesh::GetVertices()
{
	return mVertices;
}

std::vector<GLuint>& Mesh::GetIndices()
{
	return mIndices;
}

void Mesh::ChangeDrawMode(DrawMode _drawMode)
{
	switch (_drawMode)
	{
	case DrawMode::TRIANGLES:
		mGlDrawMode = GL_TRIANGLES;
		break;
	case DrawMode::LINES:
		mGlDrawMode = GL_LINES;
		break;
	case DrawMode::LINE_LOOP:
		mGlDrawMode = GL_LINE_LOOP;
		break;
	case DrawMode::LINE_STRIP:
		mGlDrawMode = GL_LINE_STRIP;
		break;
	default:
		mGlDrawMode = GL_TRIANGLES;
		break;
	}

	mGlDrawMode = _drawMode;
}

void Mesh::Show()
{
	mShow = true;
}

void Mesh::Hide()
{
	mShow = false;
}

void Mesh::EnableDynamicDraw()
{
	mDynamicDrawing = true;
}

void Mesh::UpdateMeshVertices(std::vector<Vertex> _vertices)
{
	glBindBuffer(GL_ARRAY_BUFFER, mVBO);
	glBufferSubData(GL_ARRAY_BUFFER, 0, _vertices.size() * sizeof(Vertex), _vertices.data());
}

Material* Mesh::GetMaterial()
{
	return &mMaterial;
}

VertexArray* Mesh::GetVertexArray()
{
	return mVertexArray;
}

unsigned int Mesh::GetInstanceVBO()
{
	return mInstanceVBO;
}

void Mesh::ComputeTangents(std::vector<Vertex>& _vertices, std::vector<GLuint>& _indices)
{
	const float EPSILON = 1e-8f;

	// Temporary accumulators
	std::vector<glm::vec3> tan1(_vertices.size(), glm::vec3(0.0f));
	std::vector<glm::vec3> tan2(_vertices.size(), glm::vec3(0.0f));

	// ---------------------------------------------
	// Accumulate per-triangle tangents
	// ---------------------------------------------
	for (size_t i = 0; i + 2 < _indices.size(); i += 3)
	{
		uint32_t i0 = _indices[i];
		uint32_t i1 = _indices[i + 1];
		uint32_t i2 = _indices[i + 2];

		const glm::vec3& p0 = _vertices[i0].position;
		const glm::vec3& p1 = _vertices[i1].position;
		const glm::vec3& p2 = _vertices[i2].position;

		const glm::vec2& uv0 = _vertices[i0].uv;
		const glm::vec2& uv1 = _vertices[i1].uv;
		const glm::vec2& uv2 = _vertices[i2].uv;

		glm::vec3 edge1 = p1 - p0;
		glm::vec3 edge2 = p2 - p0;
		glm::vec2 dUV1 = uv1 - uv0;
		glm::vec2 dUV2 = uv2 - uv0;

		float denom = dUV1.x * dUV2.y - dUV2.x * dUV1.y;
		if (fabs(denom) < EPSILON)
			continue;

		float r = 1.0f / denom;

		glm::vec3 T = (edge1 * dUV2.y - edge2 * dUV1.y) * r;
		glm::vec3 B = (edge2 * dUV1.x - edge1 * dUV2.x) * r;

		tan1[i0] += T;
		tan1[i1] += T;
		tan1[i2] += T;

		tan2[i0] += B;
		tan2[i1] += B;
		tan2[i2] += B;
	}

	// ---------------------------------------------
	// Orthonormalize and compute handedness
	// ---------------------------------------------
	for (size_t i = 0; i < _vertices.size(); ++i)
	{
		Vertex& v = _vertices[i];

		glm::vec3 N = glm::normalize(v.normal);
		glm::vec3 T = tan1[i];

		// Handle degenerate tangents
		if (glm::length2(T) < EPSILON)
		{
			glm::vec3 up = fabs(N.z) < 0.999f
				? glm::vec3(0.0f, 0.0f, 1.0f)
				: glm::vec3(1.0f, 0.0f, 0.0f);

			T = glm::normalize(glm::cross(up, N));
		}
		else
		{
			// Gram-Schmidt orthogonalization
			T = glm::normalize(T - N * glm::dot(N, T));
		}

		glm::vec3 B = tan2[i];

		// Handedness (mirrored UVs fix)
		float handedness = (glm::dot(glm::cross(N, T), B) < 0.0f) ? 1.0f : -1.0f;

		v.tangent = glm::vec4(T, handedness);
	}
}