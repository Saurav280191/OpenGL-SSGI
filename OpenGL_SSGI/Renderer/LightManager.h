/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : LightManager.h
 * Description : Manages point, directional, and spot light in scene
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"
#include "Base.h"
#include "Sphere.h"
#include "Utility/Utility.h"
#include "ShaderProgram.h"

class Node;

class Light
{
public:
	enum LightType
	{
		POINT,
		DIRECTIONAL,
		SPOT
	};

	LightType mLightType = LightType::DIRECTIONAL;

	glm::vec3 mPosition = glm::vec3(0.0f);	// In DirectionalLight's case, position is only needed for GUI

	glm::vec3 mAmbientColor = glm::vec3(1.0f);
	glm::vec3 mDiffuseColor = glm::vec3(252.0f, 249.0f, 217.0f);
	glm::vec3 mSpecularColor = glm::vec3(1.0f);

	float mAmbientStrength = 1.0f;
	float mDiffuseStrength = 1.0f;
	float mSpecularStrength = 1.0f;

	float mIntensity = 1.0f;
	
	bool mCastShadow = true;
	float mShadowStrength = 1.0f;

	bool mShowGui = false;
	bool mEnabled = true;

	std::string mPositionKeyword = "";
	std::string mDiffuseColorKeyword = "";
	std::string mIntensityKeyword = "";
	std::string mCastShadowKeyword = "";
	std::string mShadowStrengthKeyword = "";

	virtual void Initialize() = 0;
	virtual void Update(float _deltaTime) = 0;
	virtual void Render(const Ref<ShaderProgram>& _shaderProgram) = 0;
	virtual void RenderGizmo(const Ref<ShaderProgram>& _shaderProgram) = 0;
	virtual void Delete() = 0;
};

class PointLight : public Light
{
public:
	PointLight();
	~PointLight();

	void Initialize() override;
	void Update(float _deltaTime) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void RenderGizmo(const Ref<ShaderProgram>& _shaderProgram) override;
	void Delete() override;
	
	void RenderRadiusGizmo(const Ref<ShaderProgram>& _shaderProgram);

	// Prepares the keywords to pass in shader. This helps in avoiding string concat on runtime.
	void SetLightIndex(int _lightIndex);
	void UpdateAttenutationParams();

	float mRange = 50.0f;// For ImGui

	// Attenuation variables(Passed to shader in Render function for attenuation calculation)
	float mConstant = 1.0f;
	float mLinear = 0.09f;
	float mQuadratic = 0.032f;

	float mNearPlane = 0.1f;
	float mFarPlane = 50.0f;

	float mLightSize = 0.1f;
	float mKernelScale = 0.6f;

private:
	Ref<Node> mLightSphereGui;

	Transform mLightRadiusGuiTransform;
	Mesh mLightRadiusGuiMesh;

	std::string mPositionKeyword = "";
	std::string mRangeKeyword;

	// Keywords to be passed to shader
	std::string mConstantKeyword = "";
	std::string mLinearKeyword = "";
	std::string mQuadraticKeyword = "";
};

class DirectionalLight : public Light
{
public:
	DirectionalLight();
	~DirectionalLight();

	glm::vec3 mDirection;
	glm::vec3 mEulerAngles;// EulerAngles for UI

	void Initialize() override;	
	void Update(float _deltaTime) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void RenderGizmo(const Ref<ShaderProgram>& _shaderProgram) override;
	void Delete() override;	

	void UpdateDirection();
	void SetLightIndex(int _lightIndex);
private:
	Transform mDirectionalGizmoTransform;
	Mesh mDirectionGizmoMesh;

	// Keywords to be passed to shader
	std::string mDirectionKeyword = "";
};

class SpotLight : public Light
{
public:
	SpotLight();
	~SpotLight();

	glm::vec3 mDirection;
	glm::vec3 mEulerAngles;// EulerAngles for UI

	float mRange = 50.0f;// For ImGui

	// Attenuation variables(Passed to shader in Render function for attenuation calculation)
	float mConstant = 1.0f;
	float mLinear = 0.09f;
	float mQuadratic = 0.032f;

	float mInnerCutOff;       
	float mOuterCutOff;  

	// Inherited via Light
	void Initialize() override;
	void Update(float _deltaTime) override;
	void Render(const Ref<ShaderProgram>& _shaderProgram) override;
	void RenderGizmo(const Ref<ShaderProgram>& _shaderProgram) override;
	void Delete() override;

	void UpdateAttenutationParams();

	void CreateSpotLightGizmoVertices(std::vector<Vertex>& _vertices, int _circleSegments, int _coneLines);

	void UpdateSpotlightGizmoMesh();
	
	// Prepares the keywords to pass in shader. This helps in avoiding string concat on runtime.
	void SetLightIndex(int _lightIndex);

	void UpdateDirection();
private:
	Transform mSpotLightGizmoTransform;
	Mesh mSpotLightGizmo;

	// Keywords to be passed to shader
	std::string mPositionKeyword = "";
	std::string mDirectionKeyword = "";
	std::string mConstantKeyword = "";
	std::string mLinearKeyword = "";
	std::string mQuadraticKeyword = "";
	std::string mInnerCutOffKeyword = "";
	std::string mOuterCutOffKeyword = "";
};

class LightManager
{
public:
	static LightManager* GetInstance();

	void InitializePointLights();
	void InitializeDirectionalLights();
	void InitializeSpotLights();

	// Initializes all the lights(Point lights, Directional Light, Spot Lights)
	void Initialize();
	// Update all the light tranforms(Point lights, Directional Light, Spot Lights)
	void Update(float _deltaTime);
	// Passed light info to shader 
	void Render(const Ref<ShaderProgram>& _shaderProgram);
	// Renders ImGui elements to select and manipulate light params
	void RenderGui();
	// Renders Gizmo for selecting light
	void RenderGizmo(const Ref<ShaderProgram>& _shaderProgram);
	// Input function
	void KeyCallback(int _key, int _action);
	// Deletes all the lights(Point lights, Directional Light, Spot Lights)
	void Delete();

#pragma region Functions to add lights
	// Used to add a new point light to mPointLights. 
	// If _pointLight is not null, it creates a duplicate of _pointLight.
	void AddPointLight(const Ref<PointLight>& _pointLight);

	// Used to add a new directional light to mDirectionalLights. 
	// If _directionLight is not null, it creates a duplicate of _directionLight.
	void AddDirectionalLight(const Ref<DirectionalLight>& _directionLight);
	
	// Used to add a new spot light to mSpotLights. 
	// If _spotLight is not null, it creates a duplicate of _spotLight.
	void AddSpotLight(const Ref<SpotLight>& _spotLight);
#pragma endregion

	// Function to click and select light from screen space
	void PickLights(glm::vec3 _rayOrigin, glm::vec3 _rayDir);
	// Return selected light index. -1 if not selection.
	int GetSelectedLightIndex();
	// Return model matrix using selected light's position and eulerAngle for ImGuizmo manipulator
	glm::mat4 GetSelectedLightModelMatrix();
	// Updates selected light's transform when ImGuizmo manipulator is used 
	void UpdateSelectedLightTransform(const glm::vec3& _translation, const glm::vec3& _eulerAngles);	

	size_t GetNumPointLights();
	size_t GetNumDirectionalLights();
	size_t GetNumSpotLights();

	const std::vector<Ref<PointLight>>& GetPointLights() const;

	const std::vector<Ref<DirectionalLight>>& GetDirectionalLights() const;

	void RemoveAllLights();
private:
	static LightManager* mInstance;
	
	// Separate vectors for lights to avoid dynamic casting
	// Point lights
	std::vector<Ref<PointLight>> mPointLights = {};
	// Directional light
	std::vector<Ref<DirectionalLight>> mDirectionalLights = {};
	// Spot lights
	std::vector<Ref<SpotLight>> mSpotLights = {};

	int mLightModel = 2;			// Blinn-Phong or Phong or Cook-Torrance (PBR)
	int mSelectedLightIndex = -1;	// Selected light via click or from Gui. -1 refers to no selection.

	// Variable to toggle all pointLights
	bool mPointLightsEnabled = true;
	// Variable to toggle directionalLight
	bool mDirectionalLightEnabled = true;
	// Variable to toggle all spotLights
	bool mSpotLightsEnabled = true;

	// Variable to toggle Gizmos for all the lights
	bool mLightGizmosEnabled = true;
};