/***
 * SSGI Demo - Real-time Screen-Space Global Illumination (OpenGL 4.6)
 * File        : GpuProfiler.h
 * Description : Per-pass GPU timing with GL_TIMESTAMP queries.
 * Author      : Saurav Sikarwar
 * Contact     : sauravsikarwar28@hotmail.com
 * Copyright (c) 2026 Saurav Sikarwar. Licensed under the MIT License (see LICENSE).
 */
#pragma once
#include "afx.h"

enum class GpuPass : int
{
	SunShadow,
	PointShadow,
	GBuffer,
	MotionDownsample,
	DirectLighting,
	SSGITrace,
	Variance,
	Temporal,
	ATrous,
	Composite,
	Bloom,
	Tonemap,
	Count
};

class GpuProfiler
{
public:
	static constexpr int kLatency   = 5;
	static constexpr int kPassCount = (int)GpuPass::Count;

	void Initialize()
	{
		glGenQueries(kLatency * kPassCount * 2, &mQueries[0][0][0]);
		mInitialized = true;
	}

	void Shutdown()
	{
		if (!mInitialized)
		{
			return;
		}
		glDeleteQueries(kLatency * kPassCount * 2, &mQueries[0][0][0]);
		mInitialized = false;
	}

	void BeginFrame()
	{
		mFrame = (mFrame + 1) % kLatency;

		for (int p = 0; p < kPassCount; ++p)
		{
			if (!mIssued[mFrame][p])
			{
				continue;
			}

			GLint available = 0;
			glGetQueryObjectiv(mQueries[mFrame][p][1], GL_QUERY_RESULT_AVAILABLE, &available);
			if (available)
			{
				GLuint64 t0 = 0;
				GLuint64 t1 = 0;
				glGetQueryObjectui64v(mQueries[mFrame][p][0], GL_QUERY_RESULT, &t0);
				glGetQueryObjectui64v(mQueries[mFrame][p][1], GL_QUERY_RESULT, &t1);
				const float ms = float(t1 - t0) / 1.0e6f;

				mMs[p] = (mMs[p] == 0.0f) ? ms : mMs[p] + (ms - mMs[p]) * kSmoothing;
				mIssued[mFrame][p] = false;
			}
		}
	}

	void Begin(GpuPass _pass)
	{
		const int p = (int)_pass;
		mRecording[p] = !mIssued[mFrame][p];
		if (mRecording[p])
		{
			glQueryCounter(mQueries[mFrame][p][0], GL_TIMESTAMP);
		}
	}

	void End(GpuPass _pass)
	{
		const int p = (int)_pass;
		if (!mRecording[p])
		{
			return;
		}
		glQueryCounter(mQueries[mFrame][p][1], GL_TIMESTAMP);
		mIssued[mFrame][p] = true;
		mRecording[p] = false;
	}

	float GetMs(GpuPass _pass) const
	{
		return mMs[(int)_pass];
	}

	float GetTotalMs() const
	{
		float total = 0.0f;
		for (int p = 0; p < kPassCount; ++p)
		{
			total += mMs[p];
		}
		return total;
	}

	static const char* GetName(GpuPass _pass)
	{
		static const char* names[kPassCount] = {
			"Sun Shadow", "Point Shadow", "G-Buffer", "Motion Downsample", "Direct Lighting",
			"SSGI Trace", "Variance", "Temporal", "A-Trous", "Composite", "Bloom", "Tonemap"
		};
		return names[(int)_pass];
	}

	static_assert(kPassCount == 12, "Update GetName() when adding passes");

private:
	static constexpr float kSmoothing = 0.1f;

	GLuint mQueries[kLatency][kPassCount][2] = {};
	bool   mIssued[kLatency][kPassCount]     = {};
	float  mMs[kPassCount]                   = {};
	bool   mRecording[kPassCount]            = {};
	int    mFrame       = 0;
	bool   mInitialized = false;
};

struct GpuScope
{
	GpuScope(GpuProfiler& _profiler, GpuPass _pass) : mProfiler(_profiler), mPass(_pass)
	{
		mProfiler.Begin(mPass);
	}

	~GpuScope()
	{
		mProfiler.End(mPass);
	}

	GpuProfiler& mProfiler;
	GpuPass      mPass;
};