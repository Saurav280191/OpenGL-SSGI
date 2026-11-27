#pragma once
#include "afx.h"

class VertexArray
{
public:
	VertexArray();
	~VertexArray();

	void Generate();
	void Bind();
	void UnBind();
private:
	unsigned int mVAO;	// Vertex Array Object
};