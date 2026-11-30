#include "LightManager.h"
#include "Application.h"
#include "Factory.h"
#include "Node.h"
#include <string>

#pragma region PointLight functions

PointLight::PointLight()
{
	mLightType = LightType::POINT;

	mIntensity = 1.0f;
	mRange = 50.0f;
	
	mCastShadow = true;
	mShadowStrength = 1.0f;

	UpdateAttenutationParams();
}

PointLight::~PointLight()
{
	std::cout << "Deleting point light\n";
	Delete();
	std::cout << "Deleted point light!\n";
}

void PointLight::Initialize()
{

#if _DEBUG
	mLightSphereGui = Factory::GetInstance()->InstantiatePrimitive(PrimitiveType::SPHERE, "LightGizmoSphere");
	mLightSphereGui->GetTransform().SetScale(glm::vec3(0.5f));
#endif

	// Initialize mLightRadiusGuiMesh
	{
		const int numSegments = 64;
		const float radius = 1.0f;

		std::vector<Vertex> vertices;
		std::vector<GLuint> indices;

		// Horizontal ring
		for (int i = 0; i <= numSegments; ++i)
		{
			float angle = i * 2.0f * glm::pi<float>() / numSegments;
			float x = cos(angle) * radius;
			float z = sin(angle) * radius;
			glm::vec3 position = glm::vec3(x, 0.0f, z);

			vertices.push_back({ position, glm::vec3(0,1,0), glm::vec2(0,0) });

			if (i > 0)
			{
				indices.push_back(i - 1);
				indices.push_back(i);
			}
		}

		// Vertical ring
		int baseIndex = (int)vertices.size();

		for (int i = 0; i <= numSegments; ++i)
		{
			float angle = i * 2.0f * glm::pi<float>() / numSegments;
			float y = cos(angle) * radius;
			float z = sin(angle) * radius;
			glm::vec3 position = glm::vec3(0.0f, y, z);

			vertices.push_back({ position, glm::vec3(1,0,0), glm::vec2(0,0) });

			if (i > 0)
			{
				indices.push_back(baseIndex + i - 1);
				indices.push_back(baseIndex + i);
			}
		}

		// Create mesh
		mLightRadiusGuiMesh.Create(vertices, indices);
		mLightRadiusGuiMesh.ChangeDrawMode(DrawMode::LINES);
	}
}

void PointLight::Update(float _deltaTime)
{
	if (mShowGui && mEnabled)
	{
		Material* material = mLightSphereGui->GetAttachedGameObject()->GetMesh()->GetMaterial();
		material->SetAlbedoColor(mDiffuseColor * mIntensity);
		material->SetOpacity(0.5f);

		mLightSphereGui->GetTransform().SetPosition(mPosition);
		mLightSphereGui->Update(_deltaTime);

		mLightRadiusGuiMesh.GetMaterial()->SetAlbedoColor(mDiffuseColor * mIntensity);
		mLightRadiusGuiTransform.SetPosition(mPosition);
		mLightRadiusGuiTransform.SetScale(mRange);
		mLightRadiusGuiTransform.Update(_deltaTime);
	}
}

void PointLight::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	if (!mEnabled)
	{
		_shaderProgram->SetFloat(mIntensityKeyword.c_str(), 0.0f);
		return;
	}

	// Final PBR light color = diffuseColor * diffuseStrength * intensity
	glm::vec3 finalColor = mDiffuseColor * mDiffuseStrength * mIntensity;

	_shaderProgram->SetVec3(mPositionKeyword.c_str(), mPosition);
	_shaderProgram->SetVec3(mDiffuseColorKeyword.c_str(), finalColor);
	_shaderProgram->SetFloat(mIntensityKeyword.c_str(), mIntensity);
	_shaderProgram->SetFloat(mRangeKeyword.c_str(), mRange);

	// Send shadow params
	_shaderProgram->SetInt(mCastShadowKeyword.c_str(), mCastShadow);
	_shaderProgram->SetFloat(mShadowStrengthKeyword.c_str(), mShadowStrength);
}

void PointLight::RenderGizmo(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled && mShowGui)
	{
		mLightSphereGui->Render(_shaderProgram);
	}
}

void PointLight::RenderRadiusGizmo(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled && mShowGui)
	{
		// Pass model matrix to shader
		_shaderProgram->SetMat4("u_ModelMatrix", mLightRadiusGuiTransform.GetModelMatrix());
		mLightRadiusGuiMesh.Render(_shaderProgram);
	}
}

void PointLight::Delete()
{
	if (mLightSphereGui)
	{
		mLightSphereGui->Delete();
		mLightSphereGui = nullptr;
	}
	mLightRadiusGuiMesh.Delete();
}

void PointLight::SetLightIndex(int _lightIndex)
{
	std::string i = std::to_string(_lightIndex);
	std::string base = "u_PointLights[" + i + "].";

	mPositionKeyword = base + "position";
	mDiffuseColorKeyword = base + "color";
	mIntensityKeyword = base + "intensity";
	mRangeKeyword = base + "range";
	mCastShadowKeyword = base + "castShadow";
	mShadowStrengthKeyword = base + "shadowStrength";
}

void PointLight::UpdateAttenutationParams()
{
	// Heuristic to make the attenuation curve reach ~Threshold (0.01 in this case)
	// Refer -> https://wiki.ogre3d.org/tiki-index.php?page=-Point+Light+Attenuation
	mConstant = 1.0f;
	mLinear = 4.5f / mRange;
	mQuadratic = 75.0f / (mRange * mRange);
}

#pragma endregion

#pragma region DirectionalLight functions

DirectionalLight::DirectionalLight()
{
	mLightType = LightType::DIRECTIONAL;
	mDirection = glm::vec3(0.0f, 0.0f, 1.0f);
	mEulerAngles = glm::vec3(0.0f, 0.0f, 0.0f);
	mCastShadow = true;
	mShadowStrength = 1.0f;
}

DirectionalLight::~DirectionalLight()
{
	std::cout << "Deleting directional light\n";
}

void DirectionalLight::Initialize()
{
	mLightType = LightType::DIRECTIONAL;

	// Gizmos Mesh
	{
		std::vector<Vertex> gizmoVertices;
		std::vector<unsigned int> gizmoIndices;

		// Direction Light Gizmo Circle 
		const int circleSegments = 32;
		const float radius = 1.0f;
		const glm::vec3 dummyNormal = glm::vec3(0.0f, 1.0f, 0.0f);
		const glm::vec2 dummyUV = glm::vec2(0.0f);

		for (int i = 0; i < circleSegments; ++i)
		{
			float angle = 2.0f * glm::pi<float>() * i / circleSegments;
			glm::vec3 vertex = glm::vec3(radius * cos(angle), radius * sin(angle), 0.0f);

			gizmoVertices.push_back({ vertex, dummyNormal, dummyUV });

			gizmoIndices.push_back(i);
			gizmoIndices.push_back((i + 1) % circleSegments);
		}

		const float arrowHeadLength = 0.15f;

		// Direction Light Gizmo Line 
		glm::vec3 center(0.0f, 0.0f, 0.0f);
		glm::vec3 tip(0.0f, 0.0f, -2.0f);

		// Calculate left and right points for arrowhead wings
		glm::vec3 dir = glm::normalize(tip - center);
		glm::vec3 up(0.0f, 0.0f, 1.0f);

		// Cross to get right vector perpendicular to dir and up
		glm::vec3 right = glm::normalize(glm::cross(dir, up));
		glm::vec3 left = -right;

		// Calculate wing points
		glm::vec3 wing1 = tip + arrowHeadLength * (glm::cos(glm::radians(20.0f)) * -dir + glm::sin(glm::radians(20.0f)) * left);
		glm::vec3 wing2 = tip + arrowHeadLength * (glm::cos(glm::radians(20.0f)) * -dir + glm::sin(glm::radians(20.0f)) * right);

		// Add the direction line vertices
		gizmoVertices.push_back({ center, dummyNormal, dummyUV });
		gizmoVertices.push_back({ tip, dummyNormal, dummyUV });

		// Add arrowhead vertices
		gizmoVertices.push_back({ wing1, dummyNormal, dummyUV });
		gizmoVertices.push_back({ wing2, dummyNormal, dummyUV });

		// Indices for direction line
		gizmoIndices.push_back(circleSegments);
		gizmoIndices.push_back(circleSegments + 1);

		// Indices for arrow wings
		gizmoIndices.push_back(circleSegments + 1);
		gizmoIndices.push_back(circleSegments + 2);
		gizmoIndices.push_back(circleSegments + 1);
		gizmoIndices.push_back(circleSegments + 3);

		mDirectionGizmoMesh.Create(gizmoVertices, gizmoIndices);
		mDirectionGizmoMesh.ChangeDrawMode(DrawMode::LINES);
	}
}

void DirectionalLight::Update(float _deltaTime)
{
	if (mEnabled)
	{
		UpdateDirection();

		if (mShowGui)
		{
			mDirectionGizmoMesh.GetMaterial()->SetAlbedoColor(mDiffuseColor * mIntensity);
			mDirectionalGizmoTransform.SetPosition(mPosition);
			mDirectionalGizmoTransform.SetEulerAngles(mEulerAngles);
			mDirectionalGizmoTransform.Update(_deltaTime);
		}
	}
}

void DirectionalLight::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled)
	{
		_shaderProgram->SetVec3(mDirectionKeyword.c_str(), mDirection);	
		_shaderProgram->SetVec3(mDiffuseColorKeyword.c_str(), mDiffuseColor);
		_shaderProgram->SetFloat(mIntensityKeyword.c_str(), mIntensity);
		
		// Send shadow params
		_shaderProgram->SetInt(mCastShadowKeyword.c_str(), mCastShadow);
		_shaderProgram->SetFloat(mShadowStrengthKeyword.c_str(), mShadowStrength);
	}
	else
	{
		_shaderProgram->SetFloat(mIntensityKeyword.c_str(), 0.0f);
	}
}

void DirectionalLight::RenderGizmo(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled && mShowGui)
	{
		_shaderProgram->SetMat4("u_ModelMatrix", mDirectionalGizmoTransform.GetModelMatrix());
		mDirectionGizmoMesh.Render(_shaderProgram);
	}
}

void DirectionalLight::Delete()
{
	mDirectionGizmoMesh.Delete();
}

void DirectionalLight::UpdateDirection()
{
	glm::mat4 rotation = glm::yawPitchRoll(glm::radians(mEulerAngles.y), glm::radians(mEulerAngles.x), glm::radians(mEulerAngles.z));
	mDirection = glm::normalize(glm::vec3(rotation * glm::vec4(0, 0, -1, 0)));
}

void DirectionalLight::SetLightIndex(int _lightIndex)
{
	std::string lightIndexStr = std::to_string(_lightIndex);
	std::string lightName = "u_DirectionalLights[" + lightIndexStr + "].";

	mDirectionKeyword = lightName + "direction";
	mDiffuseColorKeyword = lightName + "color";

	mIntensityKeyword = lightName + "intensity";

	mCastShadowKeyword = lightName + "castShadow";
	mShadowStrengthKeyword = lightName + "shadowStrength";
}

#pragma endregion

#pragma region SpotLight functions

SpotLight::SpotLight()
{
	mLightType = LightType::SPOT;

	mIntensity = 1.0f;
	mRange = 50.0f;

	UpdateAttenutationParams();
}

SpotLight::~SpotLight()
{
	std::cout << "Deleting spot light\n";
}

void SpotLight::Initialize()
{
	mLightType = LightType::SPOT;

	// SpotLight Gizmo
	{
		std::vector<Vertex> vertices;
		std::vector<GLuint> indices;

		int coneLines = 4;
		int circleSegments = 36;

		CreateSpotLightGizmoVertices(vertices, circleSegments, coneLines);

		// Inner Circle Lines
		int baseInner = 0;

		for (int i = 0; i < circleSegments; ++i)
		{
			indices.push_back(baseInner + i);
			indices.push_back(baseInner + (i + 1) % circleSegments);
		}

		// Outer Circle Lines
		int baseOuter = baseInner + circleSegments;

		for (int i = 0; i < circleSegments; ++i)
		{
			indices.push_back(baseOuter + i);
			indices.push_back(baseOuter + (i + 1) % circleSegments);
		}

		// Cone Lines (each pair is one line)
		int baseConeLines = baseOuter + circleSegments;

		for (int i = 0; i < coneLines; ++i)
		{
			int start = baseConeLines + i * 2;
			indices.push_back(start);
			indices.push_back(start + 1);
		}

		mSpotLightGizmo.EnableDynamicDraw();
		mSpotLightGizmo.Create(vertices, indices);
		mSpotLightGizmo.ChangeDrawMode(DrawMode::LINES);
	}
}

void SpotLight::UpdateDirection()
{
	glm::mat4 rotation = glm::yawPitchRoll(glm::radians(mEulerAngles.y), glm::radians(mEulerAngles.x), glm::radians(mEulerAngles.z));
	// Heads in +Z direction
	mDirection = glm::normalize(glm::vec3(rotation * glm::vec4(0, 0, 1, 0)));
}

void SpotLight::Update(float _deltaTime)
{
	if (mShowGui && mEnabled)
	{
		mSpotLightGizmo.GetMaterial()->SetAlbedoColor(mDiffuseColor * mIntensity);
		mSpotLightGizmoTransform.SetPosition(mPosition);
		mSpotLightGizmoTransform.SetEulerAngles(mEulerAngles);
		mSpotLightGizmoTransform.Update(_deltaTime);
	}
}

void SpotLight::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled)
	{
		_shaderProgram->SetVec3(mPositionKeyword.c_str(), mPosition);
		_shaderProgram->SetVec3(mDirectionKeyword.c_str(), mDirection);

		_shaderProgram->SetVec3(mDiffuseColorKeyword.c_str(), mDiffuseColor);

		_shaderProgram->SetFloat(mConstantKeyword.c_str(), mConstant);
		_shaderProgram->SetFloat(mLinearKeyword.c_str(), mLinear);
		_shaderProgram->SetFloat(mQuadraticKeyword.c_str(), mQuadratic);
		_shaderProgram->SetFloat(mIntensityKeyword.c_str(), mIntensity);

		_shaderProgram->SetFloat(mInnerCutOffKeyword.c_str(), cos(glm::radians(mInnerCutOff)));
		_shaderProgram->SetFloat(mOuterCutOffKeyword.c_str(), cos(glm::radians(mOuterCutOff)));
	}
	else
	{
		_shaderProgram->SetFloat(mIntensityKeyword.c_str(), 0.0f);
	}
}

void SpotLight::RenderGizmo(const Ref<ShaderProgram>& _shaderProgram)
{
	if (mEnabled && mShowGui)
	{
		//mLightSphereGui.Render(_shaderProgramId);
		_shaderProgram->SetMat4("u_ModelMatrix", mSpotLightGizmoTransform.GetModelMatrix());
		mSpotLightGizmo.Render(_shaderProgram);
	}
}

void SpotLight::Delete()
{
	mSpotLightGizmo.Delete();
}

void SpotLight::UpdateAttenutationParams()
{
	// Heuristic to make the attenuation curve reach ~Threshold (0.01 in this case)
	// Refer -> https://wiki.ogre3d.org/tiki-index.php?page=-Point+Light+Attenuation
	mConstant = 1.0f;
	mLinear = 4.5f / mRange;
	mQuadratic = 75.0f / (mRange * mRange);
}

void SpotLight::CreateSpotLightGizmoVertices(std::vector<Vertex>& _vertices, int _circleSegments, int _coneLines)
{
	_vertices.clear();

	// Tip of cone
	glm::vec3 coneTip(0.0f, 0.0f, 0.0f);

	// Gizmo parameters
	float innerRadius = tan(glm::radians(mInnerCutOff)) * mRange;
	float outerRadius = tan(glm::radians(mOuterCutOff)) * mRange;

	// Directional vectors
	glm::vec3 direction(0.0f, 0.0f, 1.0f);
	glm::vec3 up(0.0f, 1.0f, 0.0f);
	glm::vec3 right = glm::normalize(glm::cross(direction, up));
	up = glm::normalize(glm::cross(right, direction));

	// Inner Circle
	for (int i = 0; i < _circleSegments; ++i) {
		float angle = glm::two_pi<float>() * i / _circleSegments;
		glm::vec3 offset = cos(angle) * right + sin(angle) * up;
		glm::vec3 pos = coneTip + direction * mRange + offset * innerRadius;
		_vertices.push_back({ pos, glm::vec3(0.0f), glm::vec2(0.0f) });
	}

	// Outer Circle
	for (int i = 0; i < _circleSegments; ++i)
	{
		float angle = glm::two_pi<float>() * i / _circleSegments;
		glm::vec3 offset = cos(angle) * right + sin(angle) * up;
		glm::vec3 pos = coneTip + direction * mRange + offset * outerRadius;
		_vertices.push_back({ pos, glm::vec3(0.0f), glm::vec2(0.0f) });
	}

	// Cone direction lines
	for (int i = 0; i < _coneLines; ++i)
	{
		float angle = glm::two_pi<float>() * i / _coneLines;
		glm::vec3 offset = cos(angle) * right + sin(angle) * up;
		glm::vec3 outerPos = coneTip + direction * mRange + offset * outerRadius;

		_vertices.push_back({ coneTip, glm::vec3(0.0f), glm::vec2(0.0f) });		// Line start
		_vertices.push_back({ outerPos, glm::vec3(0.0f), glm::vec2(0.0f) });	// Line end
	}
}

void SpotLight::UpdateSpotlightGizmoMesh()
{
	std::vector<Vertex> vertices;
	CreateSpotLightGizmoVertices(vertices, 36, 4);
	mSpotLightGizmo.UpdateMeshVertices(vertices);
}

void SpotLight::SetLightIndex(int _lightIndex)
{
	std::string lightIndexStr = std::to_string(_lightIndex);
	std::string lightName = "u_SpotLights[" + lightIndexStr + "].";

	mPositionKeyword = lightName + "position";

	mIntensityKeyword = lightName + "intensity";

	mConstantKeyword = lightName + "constant";
	mLinearKeyword = lightName + "linear";
	mQuadraticKeyword = lightName + "quadratic";

	mDirectionKeyword = lightName + "direction";

	mInnerCutOffKeyword = lightName + "innerCutOff";
	mOuterCutOffKeyword = lightName + "outerCutOff";
}

#pragma endregion

#pragma region LightManager

LightManager* LightManager::mInstance = nullptr;

LightManager* LightManager::GetInstance()
{
	if (!mInstance)
		mInstance = new LightManager();

	return mInstance;
}

void LightManager::InitializePointLights()
{
	for (auto& pointLight : mPointLights)
	{
		pointLight->Initialize();
	}
}

void LightManager::InitializeDirectionalLights()
{
	for (auto& directionalLight : mDirectionalLights)
	{
		directionalLight->Initialize();
	}
}

void LightManager::InitializeSpotLights()
{
	for (auto& spotLight : mSpotLights)
	{
		spotLight->Initialize();
	}
}

void LightManager::Initialize()
{
	InitializePointLights();
	InitializeDirectionalLights();
	InitializeSpotLights();
}

void LightManager::Update(float _deltaTime)
{
	for (auto& pointLight : mPointLights)
	{
		pointLight->Update(_deltaTime);
	}

	for (auto& directionalLight : mDirectionalLights)
	{
		directionalLight->Update(_deltaTime);
	}

	for (auto& spotLight : mSpotLights)
	{
		spotLight->Update(_deltaTime);
	}
}

void LightManager::RenderGizmo(const Ref<ShaderProgram>& _shaderProgram)
{
	// Point Lights
	for (int i = 0; i < mPointLights.size(); ++i)
	{
		mPointLights[i]->RenderGizmo(_shaderProgram);

		if (i == mSelectedLightIndex)
		{
			mPointLights[i]->RenderRadiusGizmo(_shaderProgram);
		}
	}

	// Directional Light
	for (int i = 0; i < mDirectionalLights.size(); ++i)
	{
		mDirectionalLights[i]->RenderGizmo(_shaderProgram);
	}

	// Spot Ligths
	for (int i = 0; i < mSpotLights.size(); ++i)
	{
		mSpotLights[i]->RenderGizmo(_shaderProgram);
	}
}

void LightManager::Render(const Ref<ShaderProgram>& _shaderProgram)
{
	// Pass Current Light Model
	_shaderProgram->SetInt("u_LightModel", mLightModel);

	// Pass Point Lights Info
	{
		for (int i = 0; i < mPointLights.size(); ++i)
		{
			std::string lightIndexStr = std::to_string(i);

			Ref<PointLight> pointLight = mPointLights[i];
			pointLight->Render(_shaderProgram);
		}

		_shaderProgram->SetInt("u_NumPointLights", (int)mPointLights.size());
	}

	// Pass Directional Lights Info
	{
		for (int i = 0; i < mDirectionalLights.size(); ++i)
		{
			std::string lightIndexStr = std::to_string(i);

			Ref<DirectionalLight> directionalLight = mDirectionalLights[i];
			directionalLight->Render(_shaderProgram);		
		}

		_shaderProgram->SetInt("u_NumDirectionalLights", (int)mDirectionalLights.size());
	}

	// Pass Spot Light Info
	{
		for (size_t i = 0; i < mSpotLights.size(); ++i)
		{
			std::string lightIndexStr = std::to_string(i);

			Ref<SpotLight> spotLight = mSpotLights[i];
			spotLight->Render(_shaderProgram);
		}

		_shaderProgram->SetInt("u_NumSpotLights", (int)mSpotLights.size());
	}
}

void LightManager::RenderGui()
{
	{
		ImGui::Separator();
		ImGui::Spacing();

		// compute sizes once (use signed ints for comparisons)
		int numPointLights = static_cast<int>(mPointLights.size());
		int numDirectionalLights = static_cast<int>(mDirectionalLights.size());
		int numSpotLights = static_cast<int>(mSpotLights.size());
		int total = numPointLights + numDirectionalLights + numSpotLights;
		
		// mSelectedLightIndex by default is -1 (no selection)
		if (mSelectedLightIndex > -1)
		{
			// guard: if selected index is out of range, reset and exit
			if (mSelectedLightIndex < 0 || mSelectedLightIndex >= total)
			{
				mSelectedLightIndex = -1;
				return;
			}

			// Point Lights
			if (mSelectedLightIndex < numPointLights)
			{
				int local = mSelectedLightIndex; // local index in point lights
				
				Ref<PointLight> pointLight = mPointLights[local];
				
				if (!pointLight) 
					return;

				ImGui::Checkbox("Enabled", &pointLight->mEnabled);
				ImGui::SameLine(200.0f);
				ImGui::Checkbox("ShowGui", &pointLight->mShowGui);

				std::string lightIndexStr = "Name: Light " + std::to_string(mSelectedLightIndex);
				ImGui::Text(lightIndexStr.c_str());
				ImGui::SameLine(); ImGui::Text("|");
				ImGui::SameLine(); ImGui::Text("Type: Point Light");

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::DragFloat3("Position", glm::value_ptr(pointLight->mPosition), 0.1f);

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::ColorEdit3("Color##DiffuseColor_Point", glm::value_ptr(pointLight->mDiffuseColor));

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Range");

				if (ImGui::DragFloat("##Range_Point", &pointLight->mRange, 0.1f, 0.5f, 50.0f))
				{
					pointLight->UpdateAttenutationParams();
				}

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Intensity");
				ImGui::DragFloat("##Intensity_Point", &pointLight->mIntensity, 0.1f, 0.1f, 10.0f);

				ImGui::Separator();
				
				ImGui::Text("LightSize");
				ImGui::DragFloat("##Light_Size", &pointLight->mLightSize, 0.1f, 0.0f, 100.0f);
				ImGui::Text("KernelScale");
				ImGui::DragFloat("##Kernel_Scale", &pointLight->mKernelScale, 0.1f, 0.0f, 100.0f);

				ImGui::Separator();

				if (ImGui::Button("Duplicate Point Light"))
				{
					Ref<PointLight> copy = CreateRef<PointLight>();
					copy->mPosition = pointLight->mPosition + glm::vec3(0.5f, 0.0f, 0.0f);
					copy->mDiffuseColor = pointLight->mDiffuseColor;
					copy->mDiffuseStrength = pointLight->mDiffuseStrength;
					copy->mIntensity = pointLight->mIntensity;
					copy->mRange = pointLight->mRange;
					copy->mNearPlane = pointLight->mNearPlane;
					copy->mFarPlane = pointLight->mFarPlane;
					copy->mLightSize = pointLight->mLightSize;
					copy->mKernelScale = pointLight->mKernelScale;
					copy->mCastShadow = false;
					copy->mShadowStrength = pointLight->mShadowStrength;
					copy->mShowGui = pointLight->mShowGui;
					copy->UpdateAttenutationParams();
					copy->Initialize();

					AddPointLight(copy);
					InitializePointLights();
				}

				ImGui::Spacing();
				ImGui::SameLine();

				ImGui::Text("Shadow");
				ImGui::Checkbox("Cast Shadow", &pointLight->mCastShadow);
				ImGui::Text("ShadowStrength");
				ImGui::DragFloat("##ShadowStrength", &pointLight->mShadowStrength, 0.01f, 0.1f, 1.5f);

				ImGui::Separator();
			}
			// Directional Lights
			else if (mSelectedLightIndex < numPointLights + numDirectionalLights)
			{
				int local = mSelectedLightIndex - numPointLights;
				Ref<DirectionalLight> directionalLight = mDirectionalLights[local];
				
				if (!directionalLight) 
					return;

				ImGui::Checkbox("Enabled", &directionalLight->mEnabled);
				ImGui::SameLine(200.0f);
				ImGui::Checkbox("ShowGui", &directionalLight->mShowGui);

				std::string lightIndexStr = "Name: Light " + std::to_string(mSelectedLightIndex);
				ImGui::Text(lightIndexStr.c_str());
				ImGui::SameLine(); ImGui::Text("|");
				ImGui::SameLine(); ImGui::Text("Type: Directional Light");

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::DragFloat3("Position", glm::value_ptr(directionalLight->mPosition), 0.1f);

				if (ImGui::DragFloat3("Rotation", glm::value_ptr(directionalLight->mEulerAngles), 0.1f))
				{
					directionalLight->UpdateDirection();
				}

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::ColorEdit3("Color##DiffuseColor_Dir", glm::value_ptr(directionalLight->mDiffuseColor));

				ImGui::Text("Intensity");
				ImGui::DragFloat("##Intensity_Dir", &directionalLight->mIntensity, 0.1f, 0.1f, 10.0f);

				ImGui::Text("Shadow");
				ImGui::Checkbox("Cast Shadow", &directionalLight->mCastShadow);
				ImGui::Text("ShadowStrength");
				ImGui::DragFloat("##ShadowStrength", &directionalLight->mShadowStrength, 0.01f, 0.1f, 1.5f);

				ImGui::Separator();
			}
			// Spot Lights
			else // mSelectedLightIndex
			{
				int local = mSelectedLightIndex - numPointLights - numDirectionalLights;
				Ref<SpotLight> spotLight = mSpotLights[local];
				
				if (!spotLight) 
					return;

				ImGui::Checkbox("Enabled", &spotLight->mEnabled);
				ImGui::SameLine(200.0f);
				ImGui::Checkbox("ShowGui", &spotLight->mShowGui);

				std::string lightIndexStr = "Name: Light " + std::to_string(mSelectedLightIndex);
				ImGui::Text(lightIndexStr.c_str());
				ImGui::SameLine(); ImGui::Text("|");
				ImGui::SameLine(); ImGui::Text("Type: Spot Light");

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::DragFloat3("Position", glm::value_ptr(spotLight->mPosition), 0.1f);

				if (ImGui::DragFloat3("Rotation", glm::value_ptr(spotLight->mEulerAngles), 0.1f))
				{
					spotLight->UpdateDirection();
				}

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::ColorEdit3("Color##DiffuseColor_Spot", glm::value_ptr(spotLight->mDiffuseColor));

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Range");
				if (ImGui::DragFloat("##Range_Spot", &spotLight->mRange, 0.1f, 0.0f, 100.0f))
				{
					spotLight->UpdateAttenutationParams();
					spotLight->UpdateSpotlightGizmoMesh();
				}

				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("CutOff Angles");
				if (ImGui::DragFloat("Inner", &spotLight->mInnerCutOff, 0.1f, 0.0f, spotLight->mOuterCutOff))
					spotLight->UpdateSpotlightGizmoMesh();
				if (ImGui::DragFloat("Outer", &spotLight->mOuterCutOff, 0.1f, spotLight->mInnerCutOff, 60.0f))
					spotLight->UpdateSpotlightGizmoMesh();

				ImGui::Text("Intensity");
				ImGui::DragFloat("##Intensity_Spot", &spotLight->mIntensity, 0.1f, 0.1f, 10.0f);

				ImGui::Spacing();
				ImGui::SameLine();
			}
		}

		// Prev / Next controls (safe wrap)
		if (ImGui::Button("Prev", ImVec2(100, 25)))
		{
			if (total == 0)
			{
				mSelectedLightIndex = -1;
			}
			else if (mSelectedLightIndex > 0)
			{
				mSelectedLightIndex--;
			}
			else
			{
				mSelectedLightIndex = total - 1;
			}
		}

		ImGui::SameLine();
		ImGui::Spacing();
		ImGui::SameLine();

		if (ImGui::Button("Next", ImVec2(100, 25)))
		{
			if (total == 0)
			{
				mSelectedLightIndex = -1;
			}
			else if (mSelectedLightIndex < total - 1)
			{
				mSelectedLightIndex++;
			}
			else
			{
				mSelectedLightIndex = 0;
			}
		}
	}
}

void LightManager::KeyCallback(int _key, int _action)
{
	if (_key == GLFW_KEY_8 && _action == GLFW_PRESS)
	{
		mPointLightsEnabled = !mPointLightsEnabled;

		for (auto& pointLight : mPointLights)
		{
			pointLight->mEnabled = mPointLightsEnabled;
		}
	}

	if (_key == GLFW_KEY_9 && _action == GLFW_PRESS)
	{
		mDirectionalLightEnabled = !mDirectionalLightEnabled;

		for (auto& directionalLight : mDirectionalLights)
		{
			directionalLight->mEnabled = mDirectionalLightEnabled;
		}
	}

	if (_key == GLFW_KEY_0 && _action == GLFW_PRESS)
	{
		mSpotLightsEnabled = !mSpotLightsEnabled;

		for (auto& spotLight : mSpotLights)
		{
			spotLight->mEnabled = mSpotLightsEnabled;
		}
	}

	if (_key == GLFW_KEY_G && _action == GLFW_PRESS)
		{
			mLightGizmosEnabled = !mLightGizmosEnabled;

			for (auto& pointLight : mPointLights)
			{
				pointLight->mShowGui = mLightGizmosEnabled;
			}

			for (auto& directionalLight : mDirectionalLights)
			{
				directionalLight->mShowGui = mLightGizmosEnabled;
			}

			for (auto& spotLight : mSpotLights)
			{
				spotLight->mShowGui = mLightGizmosEnabled;
			}
		}
}

void LightManager::Delete()
{
	std::cout << "Deleting Lights! " << std::endl;
	
	mPointLights.clear();
	mDirectionalLights.clear();
	mSpotLights.clear();

	std::cout << "Deleted Lights!" << std::endl;
}

#pragma region Functions to add lights

void LightManager::AddPointLight(const Ref<PointLight>& _pointLight)
{
	_pointLight->SetLightIndex((int)mPointLights.size());
	mPointLights.push_back(_pointLight);
}

void LightManager::AddDirectionalLight(const Ref<DirectionalLight>& _directionalLight)
{
	_directionalLight->SetLightIndex((int)mDirectionalLights.size());
	mDirectionalLights.push_back(_directionalLight);
}

void LightManager::AddSpotLight(const Ref<SpotLight>& _spotLight)
{
	_spotLight->SetLightIndex((int)mSpotLights.size());
	mSpotLights.push_back(_spotLight);
}

#pragma endregion

void LightManager::PickLights(glm::vec3 _rayOrigin, glm::vec3 _rayDir)
{
	bool pickedALight = false;

	// Check intersection with Point lights
	for (int i = 0; i < mPointLights.size(); ++i)
	{
		if (Utility::CheckIntersection(_rayOrigin, _rayDir, mPointLights[i]->mPosition, 0.5f))
		{
			mSelectedLightIndex = i;
			pickedALight = true;
			break;
		}
	}

	if (!Application::GetInstance()->IsDeferredRenderingEnabled())
	{
		for (int i = 0; i < mDirectionalLights.size(); ++i)
		{
			// Check intersection with Directional light
			if (Utility::CheckIntersection(_rayOrigin, _rayDir, mDirectionalLights[i]->mPosition, 0.5f))
			{
				mSelectedLightIndex = ((int)mPointLights.size()) + i;
				pickedALight = true;
			}
		}
	}

	// Check intersection with Spot lights
	for (int i = 0; i < mSpotLights.size(); ++i)
	{
		if (Utility::CheckIntersection(_rayOrigin, _rayDir, mSpotLights[i]->mPosition, 0.5f))
		{
			mSelectedLightIndex = ((int)mPointLights.size() + (int)mDirectionalLights.size()) + i;
			pickedALight = true;
			break;
		}
	}

	if (!pickedALight)
	{
		mSelectedLightIndex = -1;
	}
}

int LightManager::GetSelectedLightIndex()
{
	return mSelectedLightIndex;
}

glm::mat4 LightManager::GetSelectedLightModelMatrix()
{
	glm::vec3 lightPos(0.0f);
	glm::vec3 lightEulerAngles(0.0f);

	// Fetch light position
	{
		// mSelectedLightIndex by defautl is set to -1 (i.e. no selection)
		if (mSelectedLightIndex > -1)
		{
			// Point Lights
			if (mSelectedLightIndex < mPointLights.size())
			{
				lightPos = mPointLights[mSelectedLightIndex]->mPosition;
				lightEulerAngles = mPointLights[mSelectedLightIndex]->mPosition;
			}
			// Directional Light
			else if (mSelectedLightIndex < mDirectionalLights.size())
			{
				lightPos = mDirectionalLights[mSelectedLightIndex]->mPosition;
				lightEulerAngles = mDirectionalLights[mSelectedLightIndex]->mEulerAngles;
			}
			// Spot Lights
			else if(mSpotLights.size() > 0)
			{
				lightPos = mSpotLights[mSelectedLightIndex]->mPosition;
				lightEulerAngles = mSpotLights[mSelectedLightIndex]->mEulerAngles;
			}
		}
		else
		{
			std::cout << "Selected light index: " << mSelectedLightIndex << std::endl;
		}
	}

	// Model matrix from the selected light position
	glm::mat4 model = glm::translate(glm::mat4(1.0f), lightPos) * glm::toMat4(glm::quat(glm::radians(lightEulerAngles)));
	return model;
}

void LightManager::UpdateSelectedLightTransform(const glm::vec3& _translation, const glm::vec3& _eulerAngles)
{
	if (mSelectedLightIndex < 0)
		return;

	int numPointLights = static_cast<int>(mPointLights.size());
	int numDirectionalLights = static_cast<int>(mDirectionalLights.size());
	int numSpotLights = static_cast<int>(mSpotLights.size());
	int index = mSelectedLightIndex;

	// Point lights
	if (index < numPointLights)
	{
		if (mPointLights[index])
			mPointLights[index]->mPosition = _translation;
		
		return;
	}

	// Directional lights
	if (index < numPointLights + numDirectionalLights)
	{
		int local = index - numPointLights;
		
		if (local >= 0 && local < numDirectionalLights && mDirectionalLights[local])
		{
			Ref<DirectionalLight> directionalLight = mDirectionalLights[local];
			directionalLight->mPosition = _translation;
			directionalLight->mEulerAngles = _eulerAngles;
			directionalLight->UpdateDirection();
		}
		
		return;
	}

	// Spot lights
	if (index < numPointLights + numDirectionalLights + numSpotLights)
	{
		int local = index - numPointLights - numDirectionalLights;
		
		if (local >= 0 && local < numSpotLights && mSpotLights[local])
		{
			Ref<SpotLight> spotLight = mSpotLights[local];
			spotLight->mPosition = _translation;
			spotLight->mEulerAngles = _eulerAngles;
			spotLight->UpdateDirection();
		}

		return;
	}
}

size_t LightManager::GetNumPointLights()
{
	return mPointLights.size();
}

size_t LightManager::GetNumDirectionalLights()
{
	return mDirectionalLights.size();
}

size_t LightManager::GetNumSpotLights()
{
	return mSpotLights.size();
}

const std::vector<Ref<PointLight>>& LightManager::GetPointLights() const
{
	return mPointLights;
}

const std::vector<Ref<DirectionalLight>>& LightManager::GetDirectionalLights() const
{
	return mDirectionalLights;
}

void LightManager::RemoveAllLights()
{
	Delete();
}

#pragma endregion