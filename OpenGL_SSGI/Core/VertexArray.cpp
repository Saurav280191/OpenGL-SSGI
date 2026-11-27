#include "VertexArray.h"

VertexArray::VertexArray():
	mVAO(0)
{

}

VertexArray::~VertexArray()
{
	glDeleteVertexArrays(1, &mVAO);

#ifdef _DEBUG
	std::cout << "Deleted Vertex Array\n";
#endif
}

void VertexArray::Generate()
{
	// Generate Vertex Array
	glGenVertexArrays(1, &mVAO);
}

void VertexArray::Bind()
{
	// Bind Vertex Array
	glBindVertexArray(mVAO);
}

void VertexArray::UnBind()
{
	glBindVertexArray(0);
}
