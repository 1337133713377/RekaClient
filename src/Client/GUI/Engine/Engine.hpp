#pragma once

// Split header includes for better compilation performance
#include "EngineCore.hpp"
#include "EngineDirectX.hpp" 
#include "EngineImGui.hpp"

namespace FlarialGUI {
	template<typename T>
	void lerp(T& a, const T& b, float t);
}
