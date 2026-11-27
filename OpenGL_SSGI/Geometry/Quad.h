#pragma once
#include "afx.h"
#include "GameObject.h"

class Quad : public GameObject
{
public:
	Quad(std::string _name);
	~Quad();

	void Initialize(int _numInstances = 1) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram, const std::vector<glm::mat4>& _modelMatrices) override;
private:
};