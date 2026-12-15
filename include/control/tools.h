#pragma once
#pragma once

#include <SFML/Graphics/Color.hpp>
#include "utility/vec.h"

class Tools {
public:
	static Tools& Get() {
		static Tools instance;
		return instance;
	}




private:
	Tools() = default;

	Tools(const Tools&) = delete;
	Tools& operator=(const Tools&) = delete;
};
