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
#include "LightManager.h"

enum class ScenePreset
{
	CORNELL,
	SPONZA_DAY,
	SPONZA_NIGHT,
	BREAKFAST_ROOM_DAY,
	BREAKFAST_ROOM_NIGHT
};

struct CameraView
{
	glm::vec3 position;
	glm::vec3 eulerAngles;
};

enum class DebugView
{
	NONE,
	RAWSSGI,
	HISTORY,
	VARIANCE,
	DEPTH,
	FINAL_GI
};

class DeferredRenderingScene : public Scene
{
public:
	DeferredRenderingScene(std::string _name, int _index);
	~DeferredRenderingScene();

	void Initialize() override;
	void Update(float _deltaTime) override;
	void Render(const Ref<Camera>& _camera) override;
	void RenderGui(const Ref<Camera>& _camera) override;
	void RenderSettingsGui() override;

	void Input(GLFWwindow* _window, float _deltaTime) override;
	void KeyCallback(int _key, int _action) override;
	void MousePressCallback(double _mouseX, double _mouseY) override;
	void MouseReleaseCallback() override;
private:
	FrameBuffer& GetCurrentHistoryFB() { return mSSGIHistoryPingPong ? mSSGIHistoryFB : mSSGIHistoryFB_Prev; }
	FrameBuffer& GetPreviousHistoryFB() { return mSSGIHistoryPingPong ? mSSGIHistoryFB_Prev : mSSGIHistoryFB; }
	FrameBuffer& GetCurrentVarianceFB() { return mVarianceFB[mVarianceIndex]; }
	FrameBuffer& GetPreviousVarianceFB() { return mVarianceFB[1 - mVarianceIndex]; }

	FrameBuffer mHalfDepthFB[2];
	int mHalfDepthIndex = 0;
	FrameBuffer& GetCurrentHalfDepthFB() { return mHalfDepthFB[mHalfDepthIndex]; }
	FrameBuffer& GetPreviousHalfDepthFB() { return mHalfDepthFB[1 - mHalfDepthIndex]; }

	void ReseedTemporalHistory();
	
	void ApplyScenePreset(ScenePreset _preset);

	void ApplyCameraView(const CameraView& _cameraView);

	Ref<DirectionalLight> GetSun() const;

	void SetSunAngles(float _azimuthDeg, float _elevationDeg);

	const std::vector<Ref<PointLight>>& EnsurePointLightCount(size_t _count);

	void UpdateCameraPath(float _deltaTime);

	void CopyPresetToClipboard();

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
	// Shader for Tone mapping the output
	Ref<ShaderProgram> mTonemapShaderProgram;

	Ref<Node>	mScreenQuadNode;
	Ref<Node>	mEmissiveSphere;
	bool		mShowEmissiveSpheres;

	std::pair<Ref<Node>, Ref<Model>> mSponzaModel;
	std::pair<Ref<Node>, Ref<Model>> mCornellModel;
	std::pair<Ref<Node>, Ref<Model>> mBreakfastRoomModel;

	// Active scene model (Cornell box, Sponza, or Breakfast_Room)
	std::pair<Ref<Node>, Ref<Model>> mSceneModel;
	ScenePreset mActivePreset = ScenePreset::CORNELL;

	GeometryBuffer mGBuffer;

	FrameBuffer mDirectLightingFB;

	uint32_t  mFrameIndex;

	bool mSSGIHistoryPingPong = false;

	FrameBuffer mSSGIHistoryFB;
	FrameBuffer mSSGIHistoryFB_Prev;
	FrameBuffer mRawSSGI_FB;

	FrameBuffer mATrousBlurFB_A;
	FrameBuffer mATrousBlurFB_B;

	FrameBuffer mHdrFB;

	// Variance ping-pong: read last frame's mean/mean2 from one, write this frame's into the other
	FrameBuffer mVarianceFB[2];
	int         mVarianceIndex = 0;
	
	int		mFramesSinceReset = 0;
	float	mPresetFade = 0.0f;
	float	mPresetFadeDuration = 0.35f;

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
	std::string mGpuName;

	// SSGI Pass Params
	bool	mGiEnabled = true;
	float	mGiStrength;
	int		mMaxSteps;
	int		mNumRays;
	float	mStepSize;
	float	mMaxDistance;
	float	mThickness;
	float	mFalloff;
	float	mFireflyClamp;

	// Composite
	float	mExposure;

	// Temporal Pass Params
	float	mAlpha;
	float	mDepthDiffThreshold;
	float	mClampGamma;

	float	mInitAlpha;
	float	mInitDepthDiffThreshold;
	float	mInitClampGamma;

	float	mSSGIResolutionScale;

	float mCameraCutThreshold;
	
	float mOutlierScale = 4.0f;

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

	// Sky params
	glm::vec3 mSkyColor;
	float mSkyIntensity;

	// Sun shadow
	ShadowMap		mSunShadowMap;
	float			mSunShadowBias		= 0.002f;
	float			mSunNormalOffset	= 0.03f;
	float			mSunOrthoSize		= 22.0f;
	glm::vec3		mSunTarget			= glm::vec3(0.0f, 6.0f, 0.0f);
	glm::mat4		mSunViewProj		= glm::mat4(1.0f);
	
	// Point shadow
	static const int	kMaxPointShadows = 2;
	PointShadowMap		mPointShadowMaps[kMaxPointShadows];
	std::vector<int>	mPointShadowSlots;

	float	mMaxShadowRadius = 0.05f;

	float	mSpecularScale = 1.0f;
	float	mEmissiveScale = 1.0f;
	bool	mEmissiveInGI = false;

	DebugView mDebugView = DebugView::NONE;
	float mDepthRange = 30.0f;

	int mSsgiW;
	int mSsgiH;

	CameraView mCornellView = { glm::vec3(0.0f, 1.0f, 2.74f), glm::vec3(0.0f) };
	CameraView mSponzaView = { glm::vec3(-11.334f, 2.770f, 0.893f), glm::vec3(-5.277f, -67.278f, 0.000f) };;
	CameraView mBreakfastRoomView = { glm::vec3(-4.076f, 3.166f, 6.274f), glm::vec3(-5.951f, -32.415f, 0.000f) };

	// Camera animation variables
	CameraView mPathStart;
	CameraView mPathEnd;
	float mPathTime = -1.0f;
	float mPathDuration = 8.0f;

	// Animate emissive sphere variables
	float mSphereAmplitude = 10.0f;
	float mSphereSpeed = 0.3f;
	Ref<PointLight> mSphereLight;
	glm::vec3 mSphereBasePos = glm::vec3(0.0f);
	float mSphereTime = 0.0f;
	bool mAnimateSphere = true;

	// Bloom
	struct BloomMip
	{
		GLuint texture = 0;
		int width = 0;
		int height = 0;
	};

	void CreateBloomMips(int _width, int _height, int _numMips);
	void DeleteBloomMips();
	void RenderBloom(GLuint _hdrTexture, int _width, int _height);

	std::vector<BloomMip> mBloomMips;
	GLuint mBloomFBO = 0;
	Ref<ShaderProgram> mBloomDownShaderProgram;
	Ref<ShaderProgram> mBloomUpShaderProgram;

	bool mBloomEnabled = true;
	float mBloomStrength = 0.04f;
	float mBloomFilterRadius = 0.005f;

	struct PointShadowCache
	{
		PointLight* light = nullptr;
		glm::vec3 position = glm::vec3(0.0f);
		float farPlane = -1.0f;
	};
	PointShadowCache mPointShadowCache[kMaxPointShadows];

	bool mScreenshotRequested = false;
};