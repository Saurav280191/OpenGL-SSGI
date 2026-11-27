#include "Quad.h"

Quad::Quad(std::string _name):
	GameObject(_name)
{
	mMesh = new Mesh();
}

Quad::~Quad()
{
#ifdef _DEBUG
	std::cout << "Deleted Quad!" << std::endl;
#endif
}

void Quad::Initialize(int _numInstances)
{
	// Vertices to create Quad
	std::vector<Vertex> vertices = {
		// Position               // Normal               // UV
		{{-0.5f, -0.5f, 0.0f},    {0.0f, 0.0f, 1.0f},     {0.0f, 0.0f}},
		{{-0.5f,  0.5f, 0.0f},    {0.0f, 0.0f, 1.0f},     {0.0f, 1.0f}},
		{{ 0.5f,  0.5f, 0.0f},    {0.0f, 0.0f, 1.0f},     {1.0f, 1.0f}},
		{{ 0.5f, -0.5f, 0.0f},    {0.0f, 0.0f, 1.0f},     {1.0f, 0.0f}},
	};

	// Indices to create Quad
	std::vector<GLuint> indices = {
		0, 2, 1,
		0, 3, 2
	};

	// Compute tangents
	mMesh->ComputeTangents(vertices, indices);

	// Create mesh for Quad
	mMesh->Create(vertices, indices, _numInstances);
}

void Quad::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	mMesh->Render(_shaderProgram);
}

void Quad::Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices)
{
	mMesh->Render(_shaderProgram, _modelMatrices);
}