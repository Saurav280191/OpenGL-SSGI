/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : DeferredRenderingScene.h
 * Description : Header to show DeferredRenderingScene with SSGI output
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "Base.h"
#include "Scene.h"
#include "Node.h"
#include "Factory.h"
#include "GeometryBuffer.h"
#include "Framebuffer.h"
#include "ShadowMap.h"
#include "PointShadowMap.h"
#include "GpuProfiler.h"

class DeferredRenderingScene : public Scene
{
public:
	DeferredRenderingScene(std::string _name, int _index);
	~DeferredRenderingScene();

	void Initialize() override;
	void Update(float _deltaTime) override;
	void Render(const Ref<Camera>& _camera) override;
	void RenderGui(const Ref<Camera>& _camera) override;

	void Input(GLFWwindow* _window, float _deltaTime) override;
	void KeyCallback(int _key, int _action) override;
	void MousePressCallback(double _mouseX, double _mouseY) override;
	void MouseReleaseCallback() override;
private:
	FrameBuffer& GetCurrentHistoryFB() { return mSSGIHistoryPingPong ? mSSGIHistoryFB : mSSGIHistoryFB_Prev; }
	FrameBuffer& GetPreviousHistoryFB() { return mSSGIHistoryPingPong ? mSSGIHistoryFB_Prev : mSSGIHistoryFB; }

	void ReseedTemporalHistory();

	// Shader to render scene without lighting
	Ref<ShaderProgram> mUnlitShaderProgram;
	// Shader to handle point shadow mapping
	Ref<ShaderProgram> mPointShadowMappingShaderProgram;
	// Populates the textures with the pixel information(no lighting calculations)
	Ref<ShaderProgram> mGeometryPassShaderProgram;
	// Shader to get textures from G-Buffer and calculate point lights for the scene using deferred shading
	Ref<ShaderProgram> mScreenSpaceRenderPassShaderProgram;
	// Shader to calculate indirect lighting
	Ref<ShaderProgram> mSSGIShaderProgram;
	// Shader to do temporal accumulation and filter noise
	Ref<ShaderProgram> mTemporalShaderProgram;
	// Shader to do tone mapping of the color output from temporal shader 
	Ref<ShaderProgram> mFinalCompositeShader;
	// Shader for A-Trous filter 
	Ref<ShaderProgram> mATrousShaderProgram;
	// Shader for variance
	Ref<ShaderProgram> mVarianceShaderProgram;
	// Shader for motion vector
	Ref<ShaderProgram> mDownsampleMotionShaderProgram;

	// Active scene model (Sponza or Cornell box, chosen by mUseSponza)
	std::pair<Ref<Node>, Ref<Model>> mSceneModel;

	bool mUseSponza = true;

	Ref<Node> mScreenQuadNode;

	GeometryBuffer mGBuffer;
	ShadowMap mShadowMap;
	PointShadowMap mPointShadowMap;

	FrameBuffer mDirectLightingFB;

	uint32_t  mFrameIndex;

	bool mSSGIHistoryPingPong = false;

	FrameBuffer mSSGIHistoryFB;
	FrameBuffer mSSGIHistoryFB_Prev;
	FrameBuffer mDepthHistoryFB;
	FrameBuffer mRawSSGI_FB;

	FrameBuffer mATrousBlurFB_A;
	FrameBuffer mATrousBlurFB_B;

	// Variance ping-pong: read last frame's mean/mean2 from one, write this frame's into the other
	FrameBuffer mVarianceFB[2];
	int         mVarianceIndex = 0;
	FrameBuffer& GetCurrentVarianceFB() { return mVarianceFB[mVarianceIndex]; }
	FrameBuffer& GetPreviousVarianceFB() { return mVarianceFB[1 - mVarianceIndex]; }

	FrameBuffer mMotionSSGIFB;

	int mTemporalIndex = 0;

	glm::mat4 mCurrViewProj = glm::mat4(1.0f);
	glm::mat4 mPrevViewProj = glm::mat4(1.0f);
	glm::mat4 mPrevInvViewProjMatrix = glm::mat4(1.0f);

	// Blue Noise Texture For SSGI Shader
	Texture mBlueNoiseTex;

	FrameBuffer* mPing = nullptr;
	FrameBuffer* mPong = nullptr;

	GpuProfiler mGpuProfiler;

	// SSGI Pass Params
	float	mGiStrength;
	int		mMaxSteps;
	int		mNumRays;
	float	mStepSize;
	float	mMaxDistance;
	float	mThickness;
	float	mFalloff;

	// Composite
	float	mExposure;

	// Temporal Pass Params
	float	mAlpha;
	float	mDepthDiffThreshold;
	float	mClampEpsilon;

	float	mInitAlpha;
	float	mInitDepthDiffThreshold;
	float	mInitClampEpsilon;

	float	mSSGIResolutionScale;

	float mCameraCutThreshold;

	// A-Trous Filter Pass Params
	float	mATrousSigmaL;		// Color Weight
	float	mATrousSigmaN;		// Normal Weight
	float	mATrousSigmaD;		// Depth Weight
	int		mATrousNumPasses;

	float	mInitATrousSigmaL;
	float	mInitATrousSigmaN;
	float	mInitATrousSigmaD;
	int		mInitATrousNumPasses;

	float mMeanAlpha;

	glm::vec3 mPrevCameraPos;
	glm::vec3 mPrevCameraForward;
	float mSmoothedAlpha;

	Ref<ShaderProgram> mDirShadowShaderProgram;

	glm::vec3 mSkyColor;
	float mSkyIntensity;

	bool		mSunEnabled = true;
	float		mSunAzimuth = 20.0f;		// Degrees, around Y
	float		mSunElevation = 40.0f;	// Degrees above horizon
	glm::vec3	mSunColor = glm::vec3(1.0f, 0.95f, 0.85f);
	float		mSunIntensity = 6.0f;
	float		mSunShadowBias = 0.002f;
	float		mSunNormalOffset = 0.03f;
	float		mSunOrthoSize = 22.0f;   // Half-size of the shadow box (Sponza at 0.01 scale)
	glm::vec3	mSunTarget = glm::vec3(0.0f, 6.0f, 0.0f);
	glm::vec3	mSunDirection = glm::vec3(0.0f, -1.0f, 0.0f);
	glm::mat4	mSunViewProj = glm::mat4(1.0f);
	
	float		mMaxShadowRadius = 0.05f;
	float		mSpecularScale = 1.0f;

	enum class DebugView {
		NONE,
		RAWSSGI,
		HISTORY,
		VARIANCE,
		MOTION,
		DEPTH
	};

	DebugView mDebugView = DebugView::NONE;

	int mSsgiW;
	int mSsgiH;
};