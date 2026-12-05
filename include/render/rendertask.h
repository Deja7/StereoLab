#pragma once
#include "solids/solid.h"


#define RT_SOLID 0

class RenderTask {
public:
	int priority = -1;
	int type = -1;
};

class RenderSolid : public RenderTask {
public:
	Solid* solid;
	std::vector<sf::Vector3f>triangles;

	RenderSolid() {
		type = RT_SOLID;
		priority = 3;
	}
};