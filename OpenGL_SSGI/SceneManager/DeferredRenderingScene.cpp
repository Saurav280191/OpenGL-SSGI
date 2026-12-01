/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : DeferredRenderingScene.cpp
 * Description : Source to show DeferredRenderingScene with SSGI output
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#include "DeferredRenderingScene.h"
#include "Utility.h"
#include "Application.h"
#include "Screenshot.h"

#define NUM_INSTANCES 30

static std::string LampPresetText(size_t _index, const Ref<PointLight>& _lamp)
{
	std::string name = "lamps[" + std::to_string(_index) + "]";
	const char* n = name.c_str();

	char buf[1024];
	snprintf(buf, sizeof(buf),
		"%s->mEnabled = %s;\n"
		"%s->mPosition = glm::vec3(%.3ff, %.3ff, %.3ff);\n"
		"%s->mDiffuseColor = glm::vec3(%.3ff, %.3ff, %.3ff);\n"
		"%s->mRange = %.3ff;\n"
		"%s->mIntensity = %.3ff;\n"
		"%s->mLightSize = %.3ff;\n"
		"%s->mKernelScale = %.3ff;\n"
		"%s->mCastShadow = %s;\n"
		"%s->mShadowStrength = %.3ff;\n\n",
		n, _lamp->mEnabled ? "true" : "false",
		n, _lamp->mPosition.x, _lamp->mPosition.y, _lamp->mPosition.z,
		n, _lamp->mDiffuseColor.x, _lamp->mDiffuseColor.y, _lamp->mDiffuseColor.z,
		n, _lamp->mRange,
		n, _lamp->mIntensity,
		n, _lamp->mLightSize,
		n, _lamp->mKernelScale,
		n, _lamp->mCastShadow ? "true" : "false",
		n, _lamp->mShadowStrength);
	return buf;
}

DeferredRenderingScene::DeferredRenderingScene(std::string _name, int _index) : Scene(_name, _index),
mPrevCameraForward(0.0f),
mPrevCameraPos(0.0f),
mSmoothedAlpha(0.0f),
mSsgiW(0),
mSsgiH(0),
mUnlitShaderProgram(),
mPointShadowMappingShaderProgram(nullptr),
mGeometryPassShaderProgram(nullptr),
mScreenSpaceRenderPassShaderProgram(nullptr),
mSSGIShaderProgram(nullptr),
mFinalCompositeShader(nullptr),
mScreenQuadNode(nullptr),
mCurrViewProj(1.0f),
mGBuffer(),
mDirectLightingFB(),
mFrameIndex(0),
mPrevViewProj(glm::mat4(1.0f)),
mPrevInvViewProjMatrix(glm::mat4(1.0f)),
mPing(nullptr),
mPong(nullptr),
mDebugView(DebugView::NONE),
mDepthRange(5.0f),
// Common
mSSGIResolutionScale(0.5f),
mCameraCutThreshold(2.0f),
mTemporalIndex(0),
// SSGI Params
mGiStrength(1.0f),			// 1.0 = energy-correct with the cosine-weighted estimator
mMaxSteps(16),
mNumRays(4),
mStepSize(0.05f),			// Minimum step; real step = max(StepSize, MaxDistance / MaxSteps)
mMaxDistance(3.0f),
mThickness(0.15f),
mFalloff(0.0f),				// 0 = physically correct, raise only for style
mFireflyClamp(10.0f),
// Composite
mExposure(1.0f),
// Temporal Pass Params
mAlpha(0.1f),
mDepthDiffThreshold(0.1f),
mClampGamma(2.0f),
// A-Trous Params (SVGF-style meanings, see ATrousFilter.frag)
mATrousSigmaL(4.0f),		// Luminance tolerance, scaled by sqrt(variance)
mATrousSigmaN(128.0f),		// Power on dot(n, n')
mATrousSigmaD(0.05f),		// Relative linear-depth tolerance
mATrousNumPasses(3),
mMeanAlpha(0.08f),
// Sky Params
mSkyColor(0.55, 0.52, 0.48),
mSkyIntensity(0.1f),
// Shadow Params
mSunShadowBias(0.002f),
mSunNormalOffset(0.03f),
mSunOrthoSize(22.0f),
mSunTarget(0.0f, 6.0f, 0.0f),
mSunViewProj(1.0f),
mPathStart({0.0f, 0.0f, 0.0f}),
mPathEnd({0.0f, 0.0f, 0.0f}),
mShowEmissiveSpheres(false)
{
	Application::GetInstance()->EnableDeferredRendering();

	// Store for reseting
	mInitATrousSigmaL = mATrousSigmaL;
	mInitATrousSigmaN = mATrousSigmaN;
	mInitATrousSigmaD = mATrousSigmaD;
	mInitATrousNumPasses = mATrousNumPasses;

	mInitAlpha = mAlpha;
	mInitDepthDiffThreshold = mDepthDiffThreshold;
	mInitClampGamma = mClampGamma;
}

DeferredRenderingScene::~DeferredRenderingScene()
{
#ifdef _DEBUG
	std::cout << "Deleting Deferred Rendering scene" << std::endl;
#endif

	mSceneModel.first = nullptr;
	mSceneModel.second = nullptr;
	mSceneModel = {};

	mScreenQuadNode = nullptr;
	mEmissiveSphere = nullptr;

	mGpuProfiler.Shutdown();

	mUnlitShaderProgram = nullptr;
	mPointShadowMappingShaderProgram = nullptr;
	mGeometryPassShaderProgram = nullptr;
	mScreenSpaceRenderPassShaderProgram = nullptr;
	mSSGIShaderProgram = nullptr;
	mTemporalShaderProgram = nullptr;
	mFinalCompositeShader = nullptr;
	mATrousShaderProgram = nullptr;
	mVarianceShaderProgram = nullptr;
	mDownsampleMotionShaderProgram = nullptr;
	mDirShadowShaderProgram = nullptr;
	mTonemapShaderProgram = nullptr;

	DeleteBloomMips();
	mBloomDownShaderProgram = nullptr;
	mBloomUpShaderProgram = nullptr;
	
	LightManager::GetInstance()->RemoveAllLights();
}

void DeferredRenderingScene::Initialize()
{
	mGpuProfiler.Initialize();
	mGpuName = (const char*)glGetString(GL_RENDERER);

	// Load shaders
	mUnlitShaderProgram = ShaderLoader::CreateProgram("UnlitShaderProgram",
		"Resources/Shaders/Unlit.vert", "Resources/Shaders/Unlit.frag");

	mPointShadowMappingShaderProgram = ShaderLoader::CreateProgram("PointShadowDepth",
		"Resources/Shaders/PointShadowDepth.vert", "Resources/Shaders/PointShadowDepth.frag");

	mGeometryPassShaderProgram = ShaderLoader::CreateProgram("GeometryPassShader",
		"Resources/Shaders/GeometryPass.vert", "Resources/Shaders/GeometryPass.frag");

	mScreenSpaceRenderPassShaderProgram = ShaderLoader::CreateProgram("ScreenSpaceRenderPass",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/ScreenSpaceRenderPass.frag");

	mSSGIShaderProgram = ShaderLoader::CreateProgram("SSGI_Pass",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/SSGI_Pass.frag");

	mTemporalShaderProgram = ShaderLoader::CreateProgram("TemporalShaderProgram",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/TemporalShader.frag");

	mFinalCompositeShader = ShaderLoader::CreateProgram("FinalCompositeShaderProgram",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/FinalComposite.frag");

	mATrousShaderProgram = ShaderLoader::CreateProgram("ATrousFilter",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/ATrousFilter.frag");

	mVarianceShaderProgram = ShaderLoader::CreateProgram("VarianceUpdate",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/VarianceUpdate.frag");

	mDownsampleMotionShaderProgram = ShaderLoader::CreateProgram("DownsampleMotion",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/DownsampleMotion.frag");

	mDirShadowShaderProgram = ShaderLoader::CreateProgram("DirShadowDepth",
		"Resources/Shaders/DirShadowDepth.vert", "Resources/Shaders/DirShadowDepth.frag");

	mTonemapShaderProgram = ShaderLoader::CreateProgram("Tonemap",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/Tonemap.frag");

	mBloomDownShaderProgram = ShaderLoader::CreateProgram("BloomDownsample",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/BloomDownsample.frag");

	mBloomUpShaderProgram = ShaderLoader::CreateProgram("BloomUpsample",
		"Resources/Shaders/Fullscreen.vert", "Resources/Shaders/BloomUpsample.frag");

	mSunShadowMap.Initialize(4096);

	// Load blue noise texture for SSGI shader
	mBlueNoiseTex.Load("Resources/Textures/BlueNoiseRGBA.png");

	// Initialize G-Buffer
	mGBuffer.Initialize();

	GLsizei w = Application::GetInstance()->GetWindowWidth();
	GLsizei h = Application::GetInstance()->GetWindowHeight();

	FBAttachmentDesc hdrColor = { GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
	mDirectLightingFB.Initialize(w, h, { hdrColor }, GL_DEPTH_COMPONENT32F);

	// Create HDR framebuffer
	mHdrFB.Initialize(w, h, { hdrColor }, 0);
	
	// Create Bloom Mips
	CreateBloomMips(w, h, 6);

	mSsgiW = int(w * mSSGIResolutionScale);
	mSsgiH = int(h * mSSGIResolutionScale);

	FBAttachmentDesc ssgiColor = { GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
	mRawSSGI_FB.Initialize(mSsgiW, mSsgiH, { ssgiColor }, 0);

	mSSGIHistoryFB.Initialize(mSsgiW, mSsgiH, { ssgiColor }, 0);
	mSSGIHistoryFB_Prev.Initialize(mSsgiW, mSsgiH, { ssgiColor }, 0);

	// Half-res depth, current + previous frame (format must match G-buffer depth for the blit)
	mHalfDepthFB[0].Initialize(mSsgiW, mSsgiH, {}, GL_DEPTH_COMPONENT24);
	mHalfDepthFB[1].Initialize(mSsgiW, mSsgiH, {}, GL_DEPTH_COMPONENT24);

	// Create framebuffer for A-Trous Filter
	mATrousBlurFB_A.Initialize(mSsgiW, mSsgiH, { ssgiColor }, 0);
	mATrousBlurFB_B.Initialize(mSsgiW, mSsgiH, { ssgiColor }, 0);


	// Variance FBO
	FBAttachmentDesc meanDesc = { GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
	FBAttachmentDesc mean2Desc = meanDesc;
	FBAttachmentDesc varDesc = { GL_R16F,    GL_RED,  GL_HALF_FLOAT, GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
	mVarianceFB[0].Initialize(mSsgiW, mSsgiH, { meanDesc, mean2Desc, varDesc }, 0);
	mVarianceFB[1].Initialize(mSsgiW, mSsgiH, { meanDesc, mean2Desc, varDesc }, 0);

	// Motion downsample FBO (RG16F) for SSGI reprojection
	FBAttachmentDesc motionDesc = { GL_RG16F, GL_RG, GL_HALF_FLOAT, GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE };
	mMotionSSGIFB.Initialize(mSsgiW, mSsgiH, { motionDesc }, 0);

	for (int s = 0; s < kMaxPointShadows; s++)
	{
		mPointShadowMaps[s].Initialize(1024);
	}

	mScreenQuadNode = Factory::GetInstance()->InstantiatePrimitive(PrimitiveType::FULLSCREENQUAD, "ScreenSpaceQuad");

	// Load scene models
	mCornellModel = Factory::GetInstance()->InstantiateObjModel(
		"Resources/Models/CornellBox-Original.obj", "Resources/Models/", "CornellBox-Original");

	mSponzaModel = Factory::GetInstance()->InstantiateObjModel(
		"Resources/Models/sponza/sponza.obj", "Resources/Models/sponza/", "Sponza");

	mSponzaModel.first->GetTransform().SetScale(glm::vec3(0.01f));
	
	mBreakfastRoomModel = Factory::GetInstance()->InstantiateObjModel(
		"Resources/Models/breakfast_room/breakfast_room.obj", "Resources/Models/breakfast_room/", "BreakfastRoom");
	
	mEmissiveSphere = Factory::GetInstance()->InstantiatePrimitive(PrimitiveType::SPHERE, "EmissiveSphere");
	mEmissiveSphere->GetTransform().SetPosition(glm::vec3(-8.0f, 1.5f, 3.8f));
	mEmissiveSphere->GetTransform().SetScale(glm::vec3(0.5f));
	Material* sphereMat = mEmissiveSphere->GetAttachedGameObject()->GetMesh()->GetMaterial();
	sphereMat->SetAlbedoColor(0.05f, 0.05f, 0.05f);
	sphereMat->SetEmissiveColor(glm::vec3(0.0f, 1.0f, 1.0f));

	// Point light for scene
	Ref<PointLight> pointLight1 = CreateRef<PointLight>();
	pointLight1->mNearPlane = 0.1f;
	LightManager::GetInstance()->AddPointLight(pointLight1);
	
	// Sun/Direction light for scene 
	Ref<DirectionalLight> directionalLight = CreateRef<DirectionalLight>();
	directionalLight->mPosition = glm::vec3(0.0f, 12.0f, 0.0f);
	directionalLight->mDiffuseColor = glm::vec3(1.0f, 0.95f, 0.85f);
	directionalLight->mIntensity = 20.0f;
	LightManager::GetInstance()->AddDirectionalLight(directionalLight);
	
	LightManager::GetInstance()->Initialize();

	mSmoothedAlpha = mAlpha;
	ApplyScenePreset(ScenePreset::CORNELL);
}

void DeferredRenderingScene::Update(float _deltaTime)
{
	mScreenQuadNode->Update(_deltaTime);

	if (mShowEmissiveSpheres)
	{
		if (mAnimateSphere)
		{
			mSphereTime += _deltaTime;
		}

		glm::vec3 pos = mSphereBasePos + glm::vec3(mSphereAmplitude * sin(mSphereTime * mSphereSpeed), 0.0f, 0.0f);
		mEmissiveSphere->GetTransform().SetPosition(pos);

		if (mSphereLight)
		{
			mSphereLight->mPosition = pos;
		}

		mEmissiveSphere->Update(_deltaTime);
	}

	// mSceneModel holds either Sponza or the Cornell box
	mSceneModel.first->Update(_deltaTime);

	// Update Lights
	LightManager::GetInstance()->Update(_deltaTime);

	// Update fade on preset switch
	mPresetFade = std::min(1.0f, mPresetFade + _deltaTime / mPresetFadeDuration);

	// Play camera animation
	UpdateCameraPath(_deltaTime);
}

void DeferredRenderingScene::Render(const Ref<Camera>& _camera)
{
	mGpuProfiler.BeginFrame();

	const int w = Application::GetInstance()->GetWindowWidth();
	const int h = Application::GetInstance()->GetWindowHeight();

	glm::mat4 invViewProjMatrix = glm::inverse(_camera->GetProjectionMatrix() * _camera->GetViewMatrix());

#pragma region Sun Shadow pass
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Sun Shadow Pass");
	mGpuProfiler.Begin(GpuPass::SunShadow);

	Ref<DirectionalLight> sun = GetSun();

	if (sun->mEnabled && sun->mCastShadow)
	{
		sun->UpdateDirection();
		glm::vec3 toSun = -sun->mDirection;

		glm::vec3 up = (abs(toSun.y) > 0.99f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
		glm::vec3 eye = mSunTarget + toSun * 50.0f;

		glm::mat4 sunView = glm::lookAt(eye, mSunTarget, up);
		glm::mat4 sunProj = glm::ortho(-mSunOrthoSize, mSunOrthoSize, -mSunOrthoSize, mSunOrthoSize, 1.0f, 100.0f);
		mSunViewProj = sunProj * sunView;

		mSunShadowMap.Bind();                    // Binds FBO + sets viewport to shadow map size

		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LESS);
		glDisable(GL_CULL_FACE);                 // Sponza has open/thin geometry

		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(2.0f, 4.0f);

		mDirShadowShaderProgram->Enable();
		mDirShadowShaderProgram->SetMat4("u_LightViewProj", mSunViewProj);
		mSceneModel.first->Render(mDirShadowShaderProgram);

		glDisable(GL_POLYGON_OFFSET_FILL);
		glEnable(GL_CULL_FACE);

		mSunShadowMap.Unbind();
	}

	mGpuProfiler.End(GpuPass::SunShadow);
	glPopDebugGroup();
#pragma endregion

#pragma region Point Shadow pass 
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Point Shadow Pass");
	mGpuProfiler.Begin(GpuPass::PointShadow);

	const auto& shadowLights = LightManager::GetInstance()->GetPointLights();
	mPointShadowSlots.assign(shadowLights.size(), -1);
	int shadowSlot = 0;

	for (size_t li = 0; li < shadowLights.size(); li++)
	{
		const Ref<PointLight>& pointLight = shadowLights[li];

		if (!pointLight->mEnabled || !pointLight->mCastShadow)
		{
			continue;
		}

		if (shadowSlot >= kMaxPointShadows)
		{
			break;
		}

		PointShadowMap& shadowMap = mPointShadowMaps[shadowSlot];
		mPointShadowSlots[li] = shadowSlot;
		shadowSlot++;

		// PointShadowCache for static point light
		PointShadowCache& cache = mPointShadowCache[mPointShadowSlots[li]];
		if (cache.light == pointLight.get() && cache.position == pointLight->mPosition && cache.farPlane == pointLight->mFarPlane)
		{
			continue;
		}
		cache.light = pointLight.get();
		cache.position = pointLight->mPosition;
		cache.farPlane = pointLight->mFarPlane;

		float nearPlane = pointLight->mNearPlane;
		float farPlane = pointLight->mFarPlane;

		glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, nearPlane, farPlane);

		std::vector<glm::mat4> shadowTransforms;
		glm::vec3 pos = pointLight->mPosition;

		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(1, 0, 0), glm::vec3(0, -1, 0)));
		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(-1, 0, 0), glm::vec3(0, -1, 0)));
		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(0, 1, 0), glm::vec3(0, 0, 1)));
		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(0, -1, 0), glm::vec3(0, 0, -1)));
		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(0, 0, 1), glm::vec3(0, -1, 0)));
		shadowTransforms.push_back(shadowProj * glm::lookAt(pos, pos + glm::vec3(0, 0, -1), glm::vec3(0, -1, 0)));

		mPointShadowMappingShaderProgram->Enable();
		mPointShadowMappingShaderProgram->SetVec3("u_LightPos", pos);
		mPointShadowMappingShaderProgram->SetFloat("u_FarPlane", farPlane);

		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glDepthMask(GL_TRUE);

		glDisable(GL_CULL_FACE);

		// Render 6 faces
		for (int i = 0; i < 6; i++)
		{
			shadowMap.Bind(i);

			mPointShadowMappingShaderProgram->SetMat4(("u_ShadowMatrices[" + std::to_string(i) + "]").c_str(), shadowTransforms[i]);
			mPointShadowMappingShaderProgram->SetInt("u_FaceIndex", i);

			glClear(GL_DEPTH_BUFFER_BIT);

			mSceneModel.first->Render(mPointShadowMappingShaderProgram);
		}

		glEnable(GL_CULL_FACE);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		shadowMap.Unbind();
	}

	mGpuProfiler.End(GpuPass::PointShadow);
	glPopDebugGroup();
#pragma endregion

#pragma region Geometry pass -> Outputs G buffer data
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Geometry Pass");
	mGpuProfiler.Begin(GpuPass::GBuffer);

	// Bind G-Buffer
	mGBuffer.Bind();

	// Clear all G-buffer attachments explicitly
	const float zero4[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	glClearBufferfv(GL_COLOR, 0, zero4);	// Normal
	glClearBufferfv(GL_COLOR, 1, zero4);	// Albedo
	glClearBufferfv(GL_COLOR, 2, zero4);	// MR / AO
	glClearBufferfv(GL_COLOR, 3, zero4);	// Motion
	glClearBufferfv(GL_COLOR, 4, zero4);	// Emissive
	glClear(GL_DEPTH_BUFFER_BIT);

	glViewport(0, 0, w, h);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);

	mGeometryPassShaderProgram->Enable();

	_camera->Render(mGeometryPassShaderProgram);

	// Render scene (Cornell box, Sponza, or Beeakfast_Room)
	mSceneModel.first->Render(mGeometryPassShaderProgram);
	
	// Show emissive sphere
	if (mShowEmissiveSpheres)
	{
		mEmissiveSphere->Render(mGeometryPassShaderProgram);
	}

	// Unbind G-Buffer
	mGBuffer.Unbind();

	mGpuProfiler.End(GpuPass::GBuffer);
	glPopDebugGroup();
#pragma endregion

#pragma region Downsample motion
	// Downsample motion (full-res motion -> ssgi-res motion)
	glViewport(0, 0, mSsgiW, mSsgiH);
	mGpuProfiler.Begin(GpuPass::MotionDownsample);

	mDownsampleMotionShaderProgram->Enable();
	mDownsampleMotionShaderProgram->SetTextureForUniformSampler("u_MotionFull", 0, mGBuffer.GetMotionTexture());

	mMotionSSGIFB.Bind();
	mScreenQuadNode->Render(mDownsampleMotionShaderProgram);
	mMotionSSGIFB.Unbind();
	mGpuProfiler.End(GpuPass::MotionDownsample);
#pragma endregion

#pragma region ScreenSpaceRenderPass -> Outputs Direct lighting Texture
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Direct Lighting Pass");
	mGpuProfiler.Begin(GpuPass::DirectLighting);

	// Bind FIRST, so the clear goes to the lighting buffer (not the default framebuffer)
	mDirectLightingFB.Bind();

	glViewport(0, 0, w, h);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	mScreenSpaceRenderPassShaderProgram->Enable();

	mScreenSpaceRenderPassShaderProgram->SetVec3("u_ViewPos", _camera->GetPosition());
	LightManager::GetInstance()->Render(mScreenSpaceRenderPassShaderProgram);

	mScreenSpaceRenderPassShaderProgram->SetMat4("u_InvViewProjMatrix", invViewProjMatrix);

	// Sky Color And Intensity
	mScreenSpaceRenderPassShaderProgram->SetVec3("u_SkyColor", mSkyColor);
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_SkyIntensity", mSkyIntensity);
	
	// Shadow Radius 
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_MaxShadowRadius", mMaxShadowRadius);
	
	// Specular & Emissive Scale
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_SpecularScale", mSpecularScale);
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_EmissiveScale", mEmissiveScale);
	mScreenSpaceRenderPassShaderProgram->SetBool("u_EmissiveInGI", mEmissiveInGI);

	// Bind G-buffer textures
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_TextureNormal", 0, mGBuffer.GetNormalTexture());
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_TextureAlbedo", 1, mGBuffer.GetAlbedoTexture());
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_TextureDepth", 2, mGBuffer.GetDepthTexture());
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_TextureMR_AO", 3, mGBuffer.GetSpecColorTexture());

	// Point shadow maps (one cubemap per shadow slot)
	{
		mScreenSpaceRenderPassShaderProgram->SetCubeMapForUniformSampler("u_PointShadowMaps[0]", 4, mPointShadowMaps[0].GetCubemap());
		mScreenSpaceRenderPassShaderProgram->SetCubeMapForUniformSampler("u_PointShadowMaps[1]", 7, mPointShadowMaps[1].GetCubemap());

		const auto& pointLights = LightManager::GetInstance()->GetPointLights();
		for (size_t li = 0; li < pointLights.size(); li++)
		{
			int slot = mPointShadowSlots[li];
			std::string base = "u_PointLights[" + std::to_string(li) + "].";
			mScreenSpaceRenderPassShaderProgram->SetInt((base + "shadowIndex").c_str(), slot);

			if (slot >= 0)
			{
				std::string sb = "u_PointShadows[" + std::to_string(slot) + "].";
				mScreenSpaceRenderPassShaderProgram->SetFloat((sb + "farPlane").c_str(), pointLights[li]->mFarPlane);
				mScreenSpaceRenderPassShaderProgram->SetFloat((sb + "lightSize").c_str(), pointLights[li]->mLightSize);
				mScreenSpaceRenderPassShaderProgram->SetFloat((sb + "kernelScale").c_str(), pointLights[li]->mKernelScale);
			}
		}
	}

	// Pass Sun Light Info To Shader
	mScreenSpaceRenderPassShaderProgram->SetMat4("u_SunViewProj", mSunViewProj);
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_SunShadowBias", mSunShadowBias);
	mScreenSpaceRenderPassShaderProgram->SetFloat("u_SunNormalOffset", mSunNormalOffset);
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_SunShadowMap", 5, mSunShadowMap.GetShadowTextureId());

	// Pass EmissiveColor To Shader
	mScreenSpaceRenderPassShaderProgram->SetTextureForUniformSampler("u_TextureEmissive", 6, mGBuffer.GetEmissiveTexture());

	// Render fullscreen quad
	mScreenQuadNode->Render(mScreenSpaceRenderPassShaderProgram);

	mDirectLightingFB.Unbind();

	// Assign labels for texture to show in RenderDoc
	glObjectLabel(GL_TEXTURE, mGBuffer.GetNormalTexture(), -1, "GBuffer_Normal");
	glObjectLabel(GL_TEXTURE, mGBuffer.GetAlbedoTexture(), -1, "GBuffer_Albedo");
	glObjectLabel(GL_TEXTURE, mGBuffer.GetDepthTexture(), -1, "GBuffer_Depth");
	glObjectLabel(GL_TEXTURE, mGBuffer.GetSpecColorTexture(), -1, "GBuffer_MR_AO");

	mGpuProfiler.End(GpuPass::DirectLighting);
	glPopDebugGroup();
#pragma endregion

#pragma region Fullscreen pass for SSGI -> Outputs Indirect lighting texture
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "SSGI Pass");
	mGpuProfiler.Begin(GpuPass::SSGITrace);

	// Input	:	G-Buffer, Direct light result
	// Output	:	Indirect diffuse lighting
	glViewport(0, 0, mSsgiW, mSsgiH);

	mRawSSGI_FB.Bind();
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	mSSGIShaderProgram->Enable();

	mSSGIShaderProgram->SetVec2("u_ScreenSize", glm::vec2(mSsgiW, mSsgiH));

	mSSGIShaderProgram->SetMat4("u_Proj", _camera->GetProjectionMatrix());
	mSSGIShaderProgram->SetMat4("u_ViewMatrix", _camera->GetViewMatrix());
	mSSGIShaderProgram->SetMat4("u_InvViewProjMatrix", invViewProjMatrix);

	mFrameIndex = (mFrameIndex + 1) & 1023;
	mSSGIShaderProgram->SetInt("u_FrameIndex", mFrameIndex);

	mSSGIShaderProgram->SetInt("u_NumRays", mNumRays);
	mSSGIShaderProgram->SetFloat("u_GiStrength", mGiStrength);
	mSSGIShaderProgram->SetInt("u_MaxSteps", mMaxSteps);
	mSSGIShaderProgram->SetFloat("u_StepSize", mStepSize);
	mSSGIShaderProgram->SetFloat("u_MaxDistance", mMaxDistance);
	mSSGIShaderProgram->SetFloat("u_Thickness", mThickness);
	mSSGIShaderProgram->SetFloat("u_Falloff", mFalloff);
	mSSGIShaderProgram->SetFloat("u_FireflyClamp", mFireflyClamp);

	mSSGIShaderProgram->SetTextureForUniformSampler("u_TextureNormal", 0, mGBuffer.GetNormalTexture());						// Normal
	mSSGIShaderProgram->SetTextureForUniformSampler("u_TextureAlbedo", 1, mGBuffer.GetAlbedoTexture());						// Albedo
	mSSGIShaderProgram->SetTextureForUniformSampler("u_TextureDepth", 2, mGBuffer.GetDepthTexture());						// Depth
	mSSGIShaderProgram->SetTextureForUniformSampler("u_TextureDirectLighting", 3, mDirectLightingFB.GetColorTexture(0));	// Direct lighting render texture
	mSSGIShaderProgram->SetTextureForUniformSampler("u_BlueNoiseTex", 4, mBlueNoiseTex.GetId());							// Blue Noise

	// Render fullscreen quad to produce raw SSGI
	mScreenQuadNode->Render(mSSGIShaderProgram);
	mRawSSGI_FB.Unbind();

	mGpuProfiler.End(GpuPass::SSGITrace);
	glPopDebugGroup();
#pragma endregion

#pragma region Variance update pass
	mGpuProfiler.Begin(GpuPass::Variance);

	// Ping-pong: read last frame's mean/mean2 from the previous buffer,
	// write this frame's into the current one (never read and write the same texture)
	mVarianceIndex = 1 - mVarianceIndex;

	// Variance update: compute running mean, mean2 and variance
	glViewport(0, 0, mSsgiW, mSsgiH);
	mVarianceShaderProgram->Enable();
	float resetAlpha = 1.0f / float(mFramesSinceReset + 1);
	mVarianceShaderProgram->SetFloat("u_MeanAlpha", std::max(mMeanAlpha, resetAlpha));
	mVarianceShaderProgram->SetTextureForUniformSampler("u_RawSSGI", 0, mRawSSGI_FB.GetColorTexture(0));
	mVarianceShaderProgram->SetTextureForUniformSampler("u_MeanPrev", 1, GetPreviousVarianceFB().GetColorTexture(0));
	mVarianceShaderProgram->SetTextureForUniformSampler("u_Mean2Prev", 2, GetPreviousVarianceFB().GetColorTexture(1));
	GetCurrentVarianceFB().Bind();
	mScreenQuadNode->Render(mVarianceShaderProgram);
	GetCurrentVarianceFB().Unbind();

	mGpuProfiler.End(GpuPass::Variance);
#pragma endregion

	// Half-res depth ping-pong: current frame for SSGI, previous frame for temporal reprojection
	mHalfDepthIndex = 1 - mHalfDepthIndex;
	glBindFramebuffer(GL_READ_FRAMEBUFFER, mGBuffer.GetFBO());
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, GetCurrentHalfDepthFB().GetFBO());
	glBlitFramebuffer(0, 0, w, h, 0, 0, mSsgiW, mSsgiH, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

#pragma region Temporal Accumulation
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Temporal Accumulation");
	mGpuProfiler.Begin(GpuPass::Temporal);
	glViewport(0, 0, mSsgiW, mSsgiH);

	mCurrViewProj = _camera->GetProjectionMatrix() * _camera->GetViewMatrix();
	glm::mat4 currInvViewProj = invViewProjMatrix;

	if (mTemporalIndex > 0)
	{
		mTemporalShaderProgram->Enable();

		// Compute mSmoothedAlpha
		{
			// Compute camera motion metric (translation + rotation via forward vector)
			glm::vec3 currPos = _camera->GetPosition();
			glm::mat4 view = _camera->GetViewMatrix();

			// Extract forward from view matrix: view's 3rd column is -forward in OpenGL convention
			glm::vec3 currForward = -glm::vec3(view[2][0], view[2][1], view[2][2]);
			if (glm::length(currForward) < 1e-6f)
			{
				currForward = glm::vec3(0.0f, 0.0f, -1.0f);
			}
			currForward = glm::normalize(currForward);

			// Translation delta (world units)
			float trans = glm::length(currPos - mPrevCameraPos);

			// Rotation delta: angle between forward vectors (radians)
			float dotF = glm::clamp(glm::dot(currForward, mPrevCameraForward), -1.0f, 1.0f);
			float rot = acos(dotF); // radians

			// Combine rotation and translation into one metric (tune rotScale)
			float rotScale = 0.5f; // adjust to map rotation to translation-like units
			float motionMetric = std::max(trans, rotScale * rot);

			// Map motionMetric to alpha (smoothstep / lerp)
			float minAlpha = mAlpha;
			float maxAlpha = std::max(0.5f, mAlpha);
			float low = 0.01f;
			float high = 0.5f;
			float t = glm::clamp((motionMetric - low) / (high - low), 0.0f, 1.0f);
			float dynamicAlpha = glm::mix(minAlpha, maxAlpha, t);

			// Low-pass to avoid jitter
			float smoothFactor = 0.08f;
			mSmoothedAlpha = glm::mix(mSmoothedAlpha, dynamicAlpha, smoothFactor);

			if (motionMetric > mCameraCutThreshold)
			{
				ReseedTemporalHistory();
				mSmoothedAlpha = mAlpha;
			}

			// Store current camera state for next frame
			mPrevCameraPos = currPos;
			mPrevCameraForward = currForward;
		}

		mTemporalShaderProgram->SetFloat("u_DepthDiffThreshold", mDepthDiffThreshold);
		mTemporalShaderProgram->SetFloat("u_ClampGamma", mClampGamma);
		mTemporalShaderProgram->SetFloat("u_Alpha", std::max(mSmoothedAlpha, resetAlpha));
		mTemporalShaderProgram->SetFloat("u_OutlierScale", mOutlierScale);

		// Each frame swap which is current and which is history
		mSSGIHistoryPingPong = !mSSGIHistoryPingPong;

		mTemporalShaderProgram->SetTextureForUniformSampler("u_CurrentSSGI", 0, mRawSSGI_FB.GetColorTexture(0));
		mTemporalShaderProgram->SetTextureForUniformSampler("u_HistorySSGI", 1, GetPreviousHistoryFB().GetColorTexture(0));
		mTemporalShaderProgram->SetTextureForUniformSampler("u_Depth", 2, GetCurrentHalfDepthFB().GetDepthTexture());
		mTemporalShaderProgram->SetTextureForUniformSampler("u_HistoryDepth", 3, GetPreviousHalfDepthFB().GetDepthTexture());
		mTemporalShaderProgram->SetTextureForUniformSampler("u_Normal", 4, mGBuffer.GetNormalTexture());

		// Matrices
		mTemporalShaderProgram->SetMat4("u_InvViewProjMatrix", currInvViewProj);
		mTemporalShaderProgram->SetMat4("u_PrevViewProj", mPrevViewProj);
		mTemporalShaderProgram->SetMat4("u_PrevInvViewProjMatrix", mPrevInvViewProjMatrix);

		// Render
		GetCurrentHistoryFB().Bind();
		mScreenQuadNode->Render(mTemporalShaderProgram);
		GetCurrentHistoryFB().Unbind();
	}
	else
	{
		GetCurrentHistoryFB().Bind();
		mRawSSGI_FB.CopyToFramebuffer(mSsgiW, mSsgiH, GetCurrentHistoryFB());
		GetCurrentHistoryFB().Unbind();

		GetPreviousHistoryFB().Bind();
		mRawSSGI_FB.CopyToFramebuffer(mSsgiW, mSsgiH, GetPreviousHistoryFB());
		GetPreviousHistoryFB().Unbind();
	}

	mGpuProfiler.End(GpuPass::Temporal);
	glPopDebugGroup();
#pragma endregion

#pragma region A-Trous Filter
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "A-Trous Blur Pass");
	mGpuProfiler.Begin(GpuPass::ATrous);

	// 0 passes -> composite reads accumulated directly
	FrameBuffer* finalIndirect = &GetCurrentHistoryFB();

	if (mATrousNumPasses > 0)
	{
		mATrousShaderProgram->Enable();

		mATrousShaderProgram->SetTextureForUniformSampler("u_TextureNormal", 1, mGBuffer.GetNormalTexture());
		mATrousShaderProgram->SetTextureForUniformSampler("u_TextureDepth", 2, mGBuffer.GetDepthTexture());
		mATrousShaderProgram->SetTextureForUniformSampler("u_Variance", 3, GetCurrentVarianceFB().GetColorTexture(2));

		mATrousShaderProgram->SetVec2("u_ScreenSize", glm::vec2(mSsgiW, mSsgiH));
		mATrousShaderProgram->SetFloat("u_SigmaL", mATrousSigmaL);
		mATrousShaderProgram->SetFloat("u_SigmaN", mATrousSigmaN);
		mATrousShaderProgram->SetFloat("u_SigmaD", mATrousSigmaD);
		mATrousShaderProgram->SetFloat("u_Near", _camera->GetNearClip());  // for depth linearization
		mATrousShaderProgram->SetFloat("u_Far", _camera->GetFarClip());
		mATrousShaderProgram->SetBool("u_UseVariance", true);
		mATrousShaderProgram->SetFloat("u_MaxLuminance", 6.0f);
		mATrousShaderProgram->SetFloat("u_VarianceScale", 1.0f);

		mPing = &mATrousBlurFB_A;
		mPong = &mATrousBlurFB_B;

		FrameBuffer* src = &GetCurrentHistoryFB();  // first read = accumulated temporal result
		for (int i = 0; i < mATrousNumPasses; i++)
		{
			mATrousShaderProgram->SetTextureForUniformSampler("u_InputTex", 0, src->GetColorTexture(0));
			mATrousShaderProgram->SetInt("u_StepWidth", 1 << i);
			mPing->Bind();
			mScreenQuadNode->Render(mATrousShaderProgram);
			mPing->Unbind();
			src = mPing;
			std::swap(mPing, mPong);
		}
		finalIndirect = src;  // last buffer written
	}

	mGpuProfiler.End(GpuPass::ATrous);
	glPopDebugGroup();
#pragma endregion	

	// Save state for next frame
	mPrevViewProj = mCurrViewProj;
	mPrevInvViewProjMatrix = currInvViewProj;
	mTemporalIndex++;

#pragma region Composition Pass 
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Composite Pass");
	mGpuProfiler.Begin(GpuPass::Composite);

	glBindFramebuffer(GL_FRAMEBUFFER, mHdrFB.GetFBO());
	glViewport(0, 0, w, h);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	mFinalCompositeShader->Enable();
	mFinalCompositeShader->SetTextureForUniformSampler("u_DirectLighting", 0, mDirectLightingFB.GetColorTexture(0));
	float t = std::max(mPresetFade, 0.0f);
	float fade = t * t * (3.0f - 2.0f * t);
	mFinalCompositeShader->SetInt("u_GiEnabled", mGiEnabled ? 1 : 0);
	mFinalCompositeShader->SetBool("u_EmissiveInGI", mEmissiveInGI);
	mFinalCompositeShader->SetTextureForUniformSampler("u_Emissive", 2, mGBuffer.GetEmissiveTexture());
	mFinalCompositeShader->SetFloat("u_EmissiveScale", mEmissiveScale);
	mFinalCompositeShader->SetInt("u_DebugDepth", mDebugView == DebugView::DEPTH ? 1 : 0);
	mFinalCompositeShader->SetFloat("u_Near", _camera->GetNearClip());
	mFinalCompositeShader->SetFloat("u_Far", _camera->GetFarClip());
	mFinalCompositeShader->SetFloat("u_DepthRange", mDepthRange);

	GLuint tex = 0;

	switch (mDebugView)
	{
	case DebugView::RAWSSGI:
		tex = mRawSSGI_FB.GetColorTexture(0);
		break;

	case DebugView::HISTORY:
		tex = GetCurrentHistoryFB().GetColorTexture(0);
		break;

	case DebugView::VARIANCE:
		tex = GetCurrentVarianceFB().GetColorTexture(2);
		break;

	case DebugView::DEPTH:
		tex = mGBuffer.GetDepthTexture();
		break;
	
	case DebugView::FINAL_GI:
		tex = finalIndirect->GetColorTexture(0);
		break;

	default:
		tex = finalIndirect->GetColorTexture(0); // final blurred GI
		break;
	}

	mFinalCompositeShader->SetTextureForUniformSampler("u_IndirectGI", 1, tex);

	// Debug views show ONLY the debug texture (no direct light mixed in)
	mFinalCompositeShader->SetInt("u_DebugView", mDebugView == DebugView::NONE ? 0 : 1);
	
	mScreenQuadNode->Render(mFinalCompositeShader);

	mGpuProfiler.End(GpuPass::Composite);
	glPopDebugGroup();
#pragma endregion

#pragma region Bloom Pass
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Bloom Pass");
	mGpuProfiler.Begin(GpuPass::Bloom);

	if (mBloomEnabled && mDebugView == DebugView::NONE)
	{
		RenderBloom(mHdrFB.GetColorTexture(0), w, h);
	}

	mGpuProfiler.End(GpuPass::Bloom);
	glPopDebugGroup();
#pragma endregion

#pragma region Tonemap Pass
	glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, "Tonemap Pass");
	mGpuProfiler.Begin(GpuPass::Tonemap);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, w, h);

	mTonemapShaderProgram->Enable();
	mTonemapShaderProgram->SetTextureForUniformSampler("u_HdrColor", 0, mHdrFB.GetColorTexture(0));
	mTonemapShaderProgram->SetFloat("u_Exposure", mExposure * fade);
	mTonemapShaderProgram->SetTextureForUniformSampler("u_Bloom", 1, mBloomMips[0].texture);
	mTonemapShaderProgram->SetInt("u_BloomEnabled", mBloomEnabled ? 1 : 0);
	mTonemapShaderProgram->SetFloat("u_BloomStrength", mBloomStrength);
	mTonemapShaderProgram->SetInt("u_DebugActive", mDebugView != DebugView::NONE ? 1 : 0);
	mScreenQuadNode->Render(mTonemapShaderProgram);

	mGpuProfiler.End(GpuPass::Tonemap);
	glPopDebugGroup();
#pragma endregion
	
	if (mScreenshotRequested)
	{
		SaveScreenshot(w, h);
		mScreenshotRequested = false;
	}

	mFramesSinceReset++;
}

void DeferredRenderingScene::RenderGui(const Ref<Camera>& _camera)
{
	// Use unlit shader for gizmos
	mUnlitShaderProgram->Enable();

	// Position the ImGui window at bottom-left with fixed width 400
	ImGuiIO& io = ImGui::GetIO();
	const float margin = 0.0f;
	ImVec2 windowPos = ImVec2(margin, io.DisplaySize.y - margin);
	ImVec2 windowPivot = ImVec2(0.0f, 1.0f);

	ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always, windowPivot);
	ImGui::SetNextWindowSize(ImVec2(400.0f, 0.0f), ImGuiCond_Always);
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove;

	ImGui::Begin("SSGI", nullptr, windowFlags);

	ImGui::PushID("GI");
	ImGui::Checkbox("Enabled (G)", &mGiEnabled);
	ImGui::SameLine(220);
	ImGui::PushItemWidth(150);
	ImGui::DragFloat("##GI Strength", &mGiStrength, 0.01f, 0.0f, 5.0f, "Strength: %.2f");
	ImGui::PopItemWidth();
	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("Overall intensity of the indirect lighting.");
	}
	ImGui::Checkbox("Emissive Lights GI", &mEmissiveInGI);
	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("On: emissive surfaces light the scene through SSGI.\nOff: they only glow on screen.");
	}
	ImGui::PopID();

	ImGui::Separator();

	// Rays per pixel with compact +/- buttons
	ImGui::PushID("Rays");
	ImGui::TextUnformatted("Rays Per Pixel");
	ImGui::SameLine(140);
	if (ImGui::Button(" - "))
	{
		mNumRays = std::max(1, mNumRays - 1);
	}
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(0.9f, 0.9f, 0.9f, 1.0f), " %d ", mNumRays);
	ImGui::SameLine();
	if (ImGui::Button(" + "))
	{
		mNumRays = std::min(8, mNumRays + 1);
	}
	if (ImGui::IsItemHovered()) ImGui::SetTooltip("Increase/decrease rays per pixel (performance vs quality).");
	ImGui::PopID();

	ImGui::Spacing();

	// SSGI sampling and ray settings
	if (ImGui::CollapsingHeader("Sampling & Rays", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::PushItemWidth(200);
		ImGui::SliderInt("Max Steps", &mMaxSteps, 1, 64);
		ImGui::DragFloat("Step Size", &mStepSize, 0.005f, 0.005f, 0.5f, "%.3f");
		ImGui::DragFloat("Max Distance", &mMaxDistance, 0.05f, 0.1f, 20.0f, "%.2f");
		ImGui::DragFloat("Thickness", &mThickness, 0.005f, 0.0f, 1.0f, "%.3f");
		ImGui::DragFloat("Falloff", &mFalloff, 0.01f, 0.0f, 2.0f);
		ImGui::DragFloat("Firefly Clamp", &mFireflyClamp, 0.5f, 1.0f, 100.0f, "%.1f");
		ImGui::PopItemWidth();
	}

	ImGui::Separator();

	// A-Trous parameters
	ImGui::BeginGroup();
	ImGui::TextUnformatted("A-Trous Filter");
	ImGui::SameLine(220);
	if (ImGui::Button("Reset"))
	{
		mATrousSigmaL = mInitATrousSigmaL;
		mATrousSigmaN = mInitATrousSigmaN;
		mATrousSigmaD = mInitATrousSigmaD;
		mATrousNumPasses = mInitATrousNumPasses;
	}
	ImGui::Spacing();
	ImGui::PushItemWidth(200);
	ImGui::SliderFloat("Sigma L (luminance)", &mATrousSigmaL, 0.1f, 20.0f);
	ImGui::SliderFloat("Sigma N (normal power)", &mATrousSigmaN, 1.0f, 256.0f);
	ImGui::SliderFloat("Sigma D (rel. depth)", &mATrousSigmaD, 0.005f, 0.5f, "%.3f");
	ImGui::SliderInt("Num Passes", &mATrousNumPasses, 0, 6);
	ImGui::PopItemWidth();
	ImGui::EndGroup();

	ImGui::Separator();

	// Temporal properties
	ImGui::BeginGroup();
	ImGui::TextUnformatted("Temporal");
	ImGui::SameLine(220);
	if (ImGui::Button("Reset##Temporal"))
	{
		mAlpha = mInitAlpha;
		mDepthDiffThreshold = mInitDepthDiffThreshold;
		mClampGamma = mInitClampGamma;
	}
	ImGui::Spacing();
	ImGui::PushItemWidth(200);
	// Edit the base alpha (mSmoothedAlpha is recalculated every frame, so editing it did nothing)
	ImGui::DragFloat("Alpha", &mAlpha, 0.005f, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("Depth Diff Threshold", &mDepthDiffThreshold, 0.005f, 0.01f, 0.5f, "%.3f");
	ImGui::DragFloat("Clamp Gamma", &mClampGamma, 0.05f, 0.5f, 5.0f, "%.2f");
	ImGui::DragFloat("Outlier Scale", &mOutlierScale, 0.1f, 0.5f, 100.0f, "%.1f");
	ImGui::PopItemWidth();
	ImGui::EndGroup();

	ImGui::Separator();

	// Quick actions and diagnostics
	ImGui::BeginGroup();
	if (ImGui::Button("Seed History (copy current)"))
	{
		ReseedTemporalHistory();
	}
	ImGui::SameLine();

	const char* debugNames[] = {
	"None", "Raw SSGI", "History", "Variance", "Depth", "Final GI"
	};

	if (ImGui::BeginCombo("Debug View", debugNames[(int)mDebugView]))
	{
		for (int i = 0; i < 6; i++)
		{
			bool selected = (mDebugView == (DebugView)i);
			if (ImGui::Selectable(debugNames[i], selected))
			{
				mDebugView = (DebugView)i;
			}
			if (selected)
			{
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}
	ImGui::EndGroup();

	if (mDebugView == DebugView::DEPTH)
	{
		ImGui::SliderFloat("Depth Range", &mDepthRange, 1.0f, 100.0f, "%.1f");
	}

	ImGui::Spacing();
	ImGui::TextDisabled("Tip: Use lower Rays/Steps for faster performance.\nIncrease A-Trous passes to reduce residual noise.");

	ImGui::End(); // SSGI Settings

	// Render gizmos and unlit elements
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	SceneManager::GetInstance()->GetDefaultCamera()->Render(mUnlitShaderProgram);
	LightManager::GetInstance()->RenderGizmo(mUnlitShaderProgram);
	glDisable(GL_BLEND);
}

void DeferredRenderingScene::RenderSettingsGui()
{
	ImGui::Separator();

	ImGui::TextUnformatted("Scene (1 / 2 / 3 / 4 / 5)");
	
	if (ImGui::RadioButton("Cornell Box", mActivePreset == ScenePreset::CORNELL))
	{
		ApplyScenePreset(ScenePreset::CORNELL);
	}
	
	//ImGui::SameLine();
	
	if (ImGui::RadioButton("Sponza Day", mActivePreset == ScenePreset::SPONZA_DAY))
	{
		ApplyScenePreset(ScenePreset::SPONZA_DAY);
	}
	
	ImGui::SameLine();
	
	if (ImGui::RadioButton("Sponza Night", mActivePreset == ScenePreset::SPONZA_NIGHT))
	{
		ApplyScenePreset(ScenePreset::SPONZA_NIGHT);
	}
	
	//ImGui::SameLine();
	
	if (ImGui::RadioButton("Breakfast Room Day", mActivePreset == ScenePreset::BREAKFAST_ROOM_DAY))
	{
		ApplyScenePreset(ScenePreset::BREAKFAST_ROOM_DAY);
	}

	ImGui::SameLine();

	if (ImGui::RadioButton("Breakfast Room Night", mActivePreset == ScenePreset::BREAKFAST_ROOM_NIGHT))
	{
		ApplyScenePreset(ScenePreset::BREAKFAST_ROOM_NIGHT);
	}

	ImGui::Separator();

	ImGui::PushItemWidth(200);
	ImGui::ColorEdit3("Sky Color", &mSkyColor.x);
	ImGui::SliderFloat("Sky Intensity", &mSkyIntensity, 0.0f, 1.0f);
	ImGui::SliderFloat("Exposure", &mExposure, 0.1f, 4.0f);
	ImGui::SliderFloat("Specular Scale", &mSpecularScale, 0.0f, 1.0f);
	ImGui::SliderFloat("Emissive Scale", &mEmissiveScale, 0.0f, 10.0f);
	ImGui::SliderFloat("Shadow Softness", &mMaxShadowRadius, 0.0f, 0.15f, "%.3f");
	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("Caps the point-light PCF disk. 0 = hard shadows, higher = softer.");
	}
	ImGui::Checkbox("Bloom (B)", &mBloomEnabled);
	ImGui::SliderFloat("Bloom Strength", &mBloomStrength, 0.0f, 0.5f, "%.3f");
	ImGui::SliderFloat("Bloom Radius", &mBloomFilterRadius, 0.001f, 0.02f, "%.3f");
	ImGui::PopItemWidth();

	Ref<DirectionalLight> sun = GetSun();
	if (ImGui::CollapsingHeader("Sun"))
	{
		ImGui::PushItemWidth(200);

		ImGui::Checkbox("Enabled##Sun", &sun->mEnabled);

		float azimuth = 90.0f - sun->mEulerAngles.y;
		float elevation = -sun->mEulerAngles.x;
		bool changed = false;
		changed |= ImGui::SliderFloat("Azimuth", &azimuth, 0.0f, 360.0f);
		changed |= ImGui::SliderFloat("Elevation", &elevation, 5.0f, 89.0f);
		if (changed)
		{
			SetSunAngles(azimuth, elevation);
		}

		ImGui::ColorEdit3("Color##Sun", &sun->mDiffuseColor.x);
		ImGui::SliderFloat("Intensity##Sun", &sun->mIntensity, 0.0f, 50.0f);

		ImGui::Separator();
		ImGui::TextDisabled("Shadow Map");
		ImGui::DragFloat("Shadow Bias", &mSunShadowBias, 0.0001f, 0.0f, 0.02f, "%.4f");
		ImGui::DragFloat("Normal Offset", &mSunNormalOffset, 0.005f, 0.0f, 0.2f, "%.3f");
		ImGui::DragFloat("Ortho Size", &mSunOrthoSize, 0.5f, 5.0f, 60.0f);

		ImGui::PopItemWidth();
	}

	if (ImGui::CollapsingHeader("Camera"))
	{
		Ref<Camera> cam = SceneManager::GetInstance()->GetDefaultCamera();
		if (cam)
		{
			glm::vec3 p = cam->GetPosition();
			glm::vec3 e = cam->GetEulerAngles();
			ImGui::Text("Pos   %.3f, %.3f, %.3f", p.x, p.y, p.z);
			ImGui::Text("Euler %.3f, %.3f, %.3f", e.x, e.y, e.z);
		}
	}
	
	if (ImGui::CollapsingHeader("Controls"))
	{
		ImGui::Text("Arrow Keys      : Move camera");
		ImGui::Text("Space / LShift  : Up / Down");
		ImGui::Text("Right Mouse     : Rotate");
		ImGui::Text("1 - 5           : Switch scene");
		ImGui::Text("G               : Toggle GI");
		ImGui::Text("B               : Toggle bloom");
		ImGui::Text("K / L           : Set camera path start / end");
		ImGui::Text("P               : Play camera path");
		ImGui::Text("F1              : Show/Hide UI");
		ImGui::Text("F2              : Screenshot (no UI)");
	}

	if (ImGui::CollapsingHeader("GPU Timings", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("GPU: %s", mGpuName.c_str());

		ImGui::Text("Resolution: %dx%d (SSGI %dx%d)",
			Application::GetInstance()->GetWindowWidth(),
			Application::GetInstance()->GetWindowHeight(), mSsgiW, mSsgiH);

		for (int p = 0; p < GpuProfiler::kPassCount; ++p)
		{
			ImGui::Text("%-18s %6.3f ms", GpuProfiler::GetName((GpuPass)p), mGpuProfiler.GetMs((GpuPass)p));
		}

		ImGui::Separator();
		ImGui::Text("%-18s %6.3f ms", "Total GPU", mGpuProfiler.GetTotalMs());
	}
	
	if (ImGui::Button("Copy Preset Values"))
	{
		CopyPresetToClipboard();
	}
}

void DeferredRenderingScene::Input(GLFWwindow* _window, float _deltaTime)
{

}

void DeferredRenderingScene::KeyCallback(int _key, int _action)
{
	if (ImGui::GetIO().WantCaptureKeyboard || _action != GLFW_PRESS)
	{
		return;
	}

	if (_key == GLFW_KEY_1)
	{
		ApplyScenePreset(ScenePreset::CORNELL);
	}
	else if (_key == GLFW_KEY_2)
	{
		ApplyScenePreset(ScenePreset::SPONZA_DAY);
	}
	else if (_key == GLFW_KEY_3)
	{
		ApplyScenePreset(ScenePreset::SPONZA_NIGHT);
	}
	else if (_key == GLFW_KEY_4)
	{
		ApplyScenePreset(ScenePreset::BREAKFAST_ROOM_DAY);
	}
	else if (_key == GLFW_KEY_5)
	{
		ApplyScenePreset(ScenePreset::BREAKFAST_ROOM_NIGHT);
	}
	else if (_key == GLFW_KEY_G)
	{
		mGiEnabled = !mGiEnabled;
	}
	else if (_key == GLFW_KEY_B)
	{
		mBloomEnabled = !mBloomEnabled;
	}
	else if (_key == GLFW_KEY_K)
	{
		Ref<Camera> cam = SceneManager::GetInstance()->GetDefaultCamera();
		mPathStart = { cam->GetPosition(), cam->GetEulerAngles() };
	}
	else if (_key == GLFW_KEY_L)
	{
		Ref<Camera> cam = SceneManager::GetInstance()->GetDefaultCamera();
		mPathEnd = { cam->GetPosition(), cam->GetEulerAngles() };
	}
	else if (_key == GLFW_KEY_P)
	{
		mPathTime = 0.0f;
	}
	else if (_key == GLFW_KEY_F2)
	{
		mScreenshotRequested = true;
	}
}

void DeferredRenderingScene::MousePressCallback(double _mouseX, double _mouseY)
{

}

void DeferredRenderingScene::MouseReleaseCallback()
{

}

void DeferredRenderingScene::ReseedTemporalHistory()
{
	mFramesSinceReset = 0;

	// Mark temporal as freshly seeded
	mTemporalIndex = 0;

	// Ensure history ping/pong is in a known state
	mSSGIHistoryPingPong = false;

	// Copy current raw SSGI into both history buffers
	GetCurrentHistoryFB().Bind();
	mRawSSGI_FB.CopyToFramebuffer(mSsgiW, mSsgiH, GetCurrentHistoryFB());
	GetCurrentHistoryFB().Unbind();

	GetPreviousHistoryFB().Bind();
	mRawSSGI_FB.CopyToFramebuffer(mSsgiW, mSsgiH, GetPreviousHistoryFB());
	GetPreviousHistoryFB().Unbind();

	// Reset temporal smoothing state
	mSmoothedAlpha = mAlpha;
}

void DeferredRenderingScene::ApplyScenePreset(ScenePreset _preset)
{
	for (PointShadowCache& cache : mPointShadowCache)
	{
		cache = PointShadowCache();
	}

	mFramesSinceReset = 0;
	mPresetFade = -0.3f;
	mActivePreset = _preset;

	Ref<DirectionalLight> sun = GetSun();

	if (_preset == ScenePreset::CORNELL)
	{
		mDepthRange = 5.0f;

		mSceneModel = mCornellModel;
		mBloomStrength = 0.06f;

		mShowEmissiveSpheres = false;
		mEmissiveInGI = true;

		mSpecularScale = 0.0f;
		mMaxShadowRadius = 0.035f;
		mMaxDistance = 3.0f;
		mMaxSteps = 16;
		mThickness = 0.15f;
		mNumRays = 4;
		mAlpha = 0.1f;
		mATrousNumPasses = 3;
		mEmissiveScale = 1.0f;
		mFireflyClamp = 10.0f;
		mOutlierScale = 10.0f;

		sun->mEnabled = false;
		mSkyColor = glm::vec3(0.55f, 0.52f, 0.48f);
		mSkyIntensity = 0.0f;
		mExposure = 1.0f;
		mGiStrength = 1.0f;

		const auto& lamps = EnsurePointLightCount(1);
		lamps[0]->mEnabled = true;
		lamps[0]->mPosition = glm::vec3(0.0f, 1.828f, 0.0f);
		lamps[0]->mDiffuseColor = glm::vec3(252.0f / 255.0f, 249.0f / 255.0f, 217.0f / 255.0f);
		lamps[0]->mRange = 10.0f;
		lamps[0]->mIntensity = 2.2f;
		lamps[0]->mLightSize = 1.0f;
		lamps[0]->mKernelScale = 1.0f;
		lamps[0]->mCastShadow = true;

		ApplyCameraView(mCornellView);
	}
	else if (_preset == ScenePreset::BREAKFAST_ROOM_DAY || _preset == ScenePreset::BREAKFAST_ROOM_NIGHT)
	{
		mDepthRange = 14.5f;
		bool night = (_preset == ScenePreset::BREAKFAST_ROOM_NIGHT);

		mSceneModel = mBreakfastRoomModel;
		
		mShowEmissiveSpheres = false;
		mEmissiveInGI = false;
		mSphereLight = nullptr;

		mSpecularScale = 1.0f;
		mMaxShadowRadius = 0.05f;
		mMaxDistance = 2.5f;
		mMaxSteps = 16;
		mThickness = 0.15f;
		mNumRays = 8;
		mAlpha = 0.05f;
		mATrousNumPasses = 3;
		mEmissiveScale = 1.0f;
		mOutlierScale = 10.0f;
		sun->mEnabled = !night;
		sun->mIntensity = 3.100f;
		sun->mDiffuseColor = glm::vec3(1.0f, 0.8f, 0.55f);
		SetSunAngles(22.087f, 12.452f);
		mSunTarget = glm::vec3(-0.6f, 1.5f, -1.9f);
		mSunOrthoSize = 9.000f;
		
		if (night)
		{
			mBloomStrength = 0.06f;
			
			mSkyColor = glm::vec3(0.35f, 0.45f, 0.65f);
			mSkyIntensity = 0.015f;
			mExposure = 1.5f;
			mFireflyClamp = 10.0f;
		}
		else
		{
			mBloomStrength = 0.04f;
			
			mSkyColor = glm::vec3(0.75f, 0.82f, 1.0f);
			mSkyIntensity = 0.06f;
			mExposure = 1.5f;
			mFireflyClamp = 5.0f;
		}

		mGiStrength = 1.500f;

		const auto& lamps = EnsurePointLightCount(2);

		lamps[0]->mEnabled = night;
		lamps[0]->mPosition = glm::vec3(-2.182f, 3.810f, -1.868f);
		lamps[0]->mDiffuseColor = glm::vec3(1.0f, 0.75f, 0.45f);
		lamps[0]->mRange = 5.5f;
		lamps[0]->mIntensity = 3.5f;
		lamps[0]->mLightSize = 1.000f;
		lamps[0]->mKernelScale = 1.000f;
		lamps[0]->mCastShadow = true;
		lamps[0]->mShadowStrength = 1.000f;

		lamps[1]->mEnabled = night;
		lamps[1]->mPosition = glm::vec3(0.931f, 3.810f, -1.868f);
		lamps[1]->mDiffuseColor = glm::vec3(1.0f, 0.75f, 0.45f);
		lamps[1]->mRange = 5.5f;
		lamps[1]->mIntensity = 3.5f;
		lamps[1]->mLightSize = 1.000f;
		lamps[1]->mKernelScale = 1.000f;
		lamps[1]->mCastShadow = true;
		lamps[1]->mShadowStrength = 1.000f;

		ApplyCameraView(mBreakfastRoomView);
	}
	else
	{
		mDepthRange = 30.0f;
		mSceneModel = mSponzaModel;

		mSpecularScale = 1.0f;
		mMaxShadowRadius = 0.05f;
		mMaxDistance = 4.0f;
		mMaxSteps = 16;
		mThickness = 0.3f;
		mEmissiveScale = 1.0f;
		mSunTarget = glm::vec3(0.0f, 6.0f, 0.0f);
		mSunOrthoSize = 22.0f;

		if (_preset == ScenePreset::SPONZA_DAY)
		{
			mBloomStrength = 0.04f;

			mNumRays = 4;
			mAlpha = 0.1f;
			mATrousNumPasses = 3;

			mFireflyClamp = 5.0f;
			mOutlierScale = 4.0f;
			mShowEmissiveSpheres = false;
			mEmissiveInGI = false;

			sun->mEnabled = true;
			sun->mIntensity = 20.0f;
			SetSunAngles(97.0f, 74.5f);
			mSkyColor = glm::vec3(0.55f, 0.52f, 0.48f);
			mSkyIntensity = 0.2f;
			mExposure = 1.16f;
			mGiStrength = 1.0f;

			EnsurePointLightCount(0);
		}
		else
		{
			mBloomStrength = 0.06f;

			mNumRays = 8;
			mAlpha = 0.05f;
			mATrousNumPasses = 4;

			mFireflyClamp = 10.0f;
			mOutlierScale = 10.0f;

			mShowEmissiveSpheres = true;
			mEmissiveInGI = true;
			mEmissiveScale = 4.0f;

			sun->mEnabled = false;
			sun->mIntensity = 20.000f;
			sun->mDiffuseColor = glm::vec3(1.000f, 0.950f, 0.850f);
			SetSunAngles(97.000f, 74.500f);
			mSunTarget = glm::vec3(0.000f, 6.000f, 0.000f);
			mSunOrthoSize = 22.000f;
			mSkyColor = glm::vec3(0.350f, 0.450f, 0.650f);
			mSkyIntensity = 0.015f;
			mExposure = 1.265f;
			mGiStrength = 1.000f;

			const auto& lamps = EnsurePointLightCount(2);

			lamps[0]->mEnabled = true;
			lamps[0]->mPosition = glm::vec3(-8.994f, 2.521f, -0.876f);
			lamps[0]->mDiffuseColor = glm::vec3(1.000f, 0.970f, 0.850f);
			lamps[0]->mRange = 10.000f;
			lamps[0]->mIntensity = 1.500f;
			lamps[0]->mLightSize = 1.000f;
			lamps[0]->mKernelScale = 1.000f;
			lamps[0]->mCastShadow = true;
			lamps[0]->mShadowStrength = 1.000f;

			lamps[1]->mEnabled = true;
			lamps[1]->mPosition = glm::vec3(-8.000f, 1.500f, 3.800f);
			lamps[1]->mDiffuseColor = glm::vec3(0.000f, 1.000f, 1.000f);
			lamps[1]->mRange = 4.500f;
			lamps[1]->mIntensity = 1.500f;
			lamps[1]->mLightSize = 1.000f;
			lamps[1]->mKernelScale = 1.000f;
			lamps[1]->mCastShadow = true;
			lamps[1]->mShadowStrength = 1.000f;

			mSphereBasePos = glm::vec3(0.0f, 1.5f, 3.8f);
			mSphereTime = 0.0f;
			mSphereLight = lamps[1];
		}

		ApplyCameraView(mSponzaView);
	}

	for (const auto& light : LightManager::GetInstance()->GetPointLights())
	{
		light->mFarPlane = light->mRange;
		light->UpdateAttenutationParams();
	}

	mTemporalIndex = 0;
}

void DeferredRenderingScene::ApplyCameraView(const CameraView& _cameraView)
{
	Ref<Camera> camera = SceneManager::GetInstance()->GetDefaultCamera();
	if (!camera)
	{
		return;
	}

	camera->SetPosition(_cameraView.position);
	camera->SetEulerAngles(_cameraView.eulerAngles.x, _cameraView.eulerAngles.y, _cameraView.eulerAngles.z);
	camera->Update(0.0f);

	mPrevCameraPos = camera->GetPosition();

	glm::mat4 view = camera->GetViewMatrix();
	mPrevCameraForward = -glm::vec3(view[2][0], view[2][1], view[2][2]);
	if (glm::length(mPrevCameraForward) < 1e-6f)
	{
		mPrevCameraForward = glm::vec3(0.0f, 0.0f, -1.0f);
	}
	mPrevCameraForward = glm::normalize(mPrevCameraForward);
}

void DeferredRenderingScene::SetSunAngles(float _azimuthDeg, float _elevationDeg)
{
	Ref<DirectionalLight> sun = GetSun();
	if (!sun)
	{
		return;
	}

	sun->mEulerAngles = glm::vec3(-_elevationDeg, 90.0f - _azimuthDeg, 0.0f);
	sun->UpdateDirection();
}

const std::vector<Ref<PointLight>>& DeferredRenderingScene::EnsurePointLightCount(size_t _count)
{
	LightManager* lm = LightManager::GetInstance();
	
	while (lm->GetNumPointLights() < _count)
	{
		Ref<PointLight> light = CreateRef<PointLight>();
		light->mNearPlane = 0.1f;
		light->mCastShadow = false;
		light->Initialize();
		lm->AddPointLight(light);
	}

	for (const auto& light : lm->GetPointLights())
	{
		light->mEnabled = false;
	}

	return lm->GetPointLights();
}

void DeferredRenderingScene::UpdateCameraPath(float _deltaTime)
{
	if (mPathTime < 0.0f)
	{
		return;
	}

	Ref<Camera> cam = SceneManager::GetInstance()->GetDefaultCamera();
	if (!cam)
	{
		return;
	}

	mPathTime += _deltaTime;
	float t = glm::clamp(mPathTime / mPathDuration, 0.0f, 1.0f);
	float s = t * t * (3.0f - 2.0f * t);

	glm::vec3 startRot = mPathStart.eulerAngles;
	glm::vec3 endRot = mPathEnd.eulerAngles;
	float yawDelta = std::fmod(endRot.y - startRot.y + 540.0f, 360.0f) - 180.0f;
	endRot.y = startRot.y + yawDelta;

	glm::vec3 pos = glm::mix(mPathStart.position, mPathEnd.position, s);
	glm::vec3 rot = glm::mix(startRot, endRot, s);

	cam->SetPosition(pos);
	cam->SetEulerAngles(rot.x, rot.y, rot.z);
	cam->Update(0.0f);

	if (t >= 1.0f)
	{
		mPathTime = -1.0f;
	}
}

void DeferredRenderingScene::CopyPresetToClipboard()
{
	Ref<DirectionalLight> sun = GetSun();
	Ref<Camera> cam = SceneManager::GetInstance()->GetDefaultCamera();
	if (!cam || !sun)
	{
		return;
	}

	std::string text;
	char buf[1024];

	snprintf(buf, sizeof(buf),
		"sun->mEnabled = %s;\n"
		"sun->mIntensity = %.3ff;\n"
		"sun->mDiffuseColor = glm::vec3(%.3ff, %.3ff, %.3ff);\n"
		"SetSunAngles(%.3ff, %.3ff);\n"
		"mSunTarget = glm::vec3(%.3ff, %.3ff, %.3ff);\n"
		"mSunOrthoSize = %.3ff;\n"
		"mSkyColor = glm::vec3(%.3ff, %.3ff, %.3ff);\n"
		"mSkyIntensity = %.3ff;\n"
		"mExposure = %.3ff;\n"
		"mGiStrength = %.3ff;\n\n",
		sun->mEnabled ? "true" : "false",
		sun->mIntensity,
		sun->mDiffuseColor.x, sun->mDiffuseColor.y, sun->mDiffuseColor.z,
		90.0f - sun->mEulerAngles.y, -sun->mEulerAngles.x,
		mSunTarget.x, mSunTarget.y, mSunTarget.z,
		mSunOrthoSize,
		mSkyColor.x, mSkyColor.y, mSkyColor.z,
		mSkyIntensity,
		mExposure,
		mGiStrength);
	text += buf;

	const auto& lamps = LightManager::GetInstance()->GetPointLights();
	text += "const auto& lamps = EnsurePointLightCount(" + std::to_string(lamps.size()) + ");\n\n";
	for (size_t i = 0; i < lamps.size(); i++)
	{
		text += LampPresetText(i, lamps[i]);
	}

	glm::vec3 p = cam->GetPosition();
	glm::vec3 e = cam->GetEulerAngles();
	snprintf(buf, sizeof(buf),
		"// CameraView: { glm::vec3(%.3ff, %.3ff, %.3ff), glm::vec3(%.3ff, %.3ff, %.3ff) }\n",
		p.x, p.y, p.z, e.x, e.y, e.z);
	text += buf;

	ImGui::SetClipboardText(text.c_str());
}

Ref<DirectionalLight> DeferredRenderingScene::GetSun() const
{
	const auto& dirLights = LightManager::GetInstance()->GetDirectionalLights();
	return dirLights.empty() ? nullptr : dirLights[0];
}

void DeferredRenderingScene::CreateBloomMips(int _width, int _height, int _numMips)
{
	glGenFramebuffers(1, &mBloomFBO);

	int w = _width;
	int h = _height;

	for (int i = 0; i < _numMips; i++)
	{
		w = std::max(1, w / 2);
		h = std::max(1, h / 2);

		BloomMip mip;
		mip.width = w;
		mip.height = h;

		glGenTextures(1, &mip.texture);
		glBindTexture(GL_TEXTURE_2D, mip.texture);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, w, h, 0, GL_RGB, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glObjectLabel(GL_TEXTURE, mip.texture, -1, ("BloomMip_" + std::to_string(i)).c_str());

		mBloomMips.push_back(mip);
	}

	glBindTexture(GL_TEXTURE_2D, 0);
}

void DeferredRenderingScene::DeleteBloomMips()
{
	for (BloomMip& mip : mBloomMips)
	{
		glDeleteTextures(1, &mip.texture);
	}
	mBloomMips.clear();

	if (mBloomFBO != 0)
	{
		glDeleteFramebuffers(1, &mBloomFBO);
		mBloomFBO = 0;
	}
}

void DeferredRenderingScene::RenderBloom(GLuint _hdrTexture, int _width, int _height)
{
	glBindFramebuffer(GL_FRAMEBUFFER, mBloomFBO);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	mBloomDownShaderProgram->Enable();

	GLuint source = _hdrTexture;
	glm::vec2 srcSize((float)_width, (float)_height);

	for (size_t i = 0; i < mBloomMips.size(); i++)
	{
		const BloomMip& mip = mBloomMips[i];

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mip.texture, 0);
		glViewport(0, 0, mip.width, mip.height);

		mBloomDownShaderProgram->SetTextureForUniformSampler("u_Source", 0, source);
		mBloomDownShaderProgram->SetVec2("u_SrcTexelSize", 1.0f / srcSize);
		mBloomDownShaderProgram->SetInt("u_FirstMip", i == 0 ? 1 : 0);
		mScreenQuadNode->Render(mBloomDownShaderProgram);

		source = mip.texture;
		srcSize = glm::vec2((float)mip.width, (float)mip.height);
	}

	mBloomUpShaderProgram->Enable();
	mBloomUpShaderProgram->SetFloat("u_FilterRadius", mBloomFilterRadius);

	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE);
	glBlendEquation(GL_FUNC_ADD);

	for (size_t i = mBloomMips.size() - 1; i > 0; i--)
	{
		const BloomMip& smallMip = mBloomMips[i];
		const BloomMip& bigMip = mBloomMips[i - 1];

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bigMip.texture, 0);
		glViewport(0, 0, bigMip.width, bigMip.height);

		mBloomUpShaderProgram->SetTextureForUniformSampler("u_Source", 0, smallMip.texture);
		mScreenQuadNode->Render(mBloomUpShaderProgram);
	}

	glDisable(GL_BLEND);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, _width, _height);
}