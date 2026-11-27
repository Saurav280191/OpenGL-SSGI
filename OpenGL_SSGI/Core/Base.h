#pragma once
#include <memory>
#include <intrin.h>

// Base
#ifdef S2D_DEBUG
	#if defined(S2D_PLATFORM_WINDOWS)
		#define S2D_DEBUGBREAK() __debugbreak()
	#endif
#define S2D_ENABLE_ASSERTS
#endif

#define S2D_EXPAND_MACRO(x) x
#define S2D_STRINGIFY_MACRO(x) #x

#define BIT(x) (1 << x)

// Macro to bind events
#define S2D_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

// Unique pointer template
template<typename T>
using Scope = std::unique_ptr<T>;

template<typename T, typename ... Args>
constexpr Scope<T> CreateScope(Args&& ... args)
{
	return std::make_unique<T>(std::forward<Args>(args) ...);
}

// Shared pointer template
template<typename T>
using Ref = std::shared_ptr<T>;
template<typename T, typename ... Args>
constexpr Ref<T> CreateRef(Args&& ... args)
{
	return std::make_shared<T>(std::forward<Args>(args)...);
}