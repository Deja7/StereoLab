#pragma once
//#include "solids/solid.h"
#include <vector>
#include <string>
#include <SFML/System/Vector3.hpp>
class Solid;

#define RT_SOLID 0
#define RT_TOOLTIP 1
#define RT_ICON 2

class RenderTask {
public:
	int priority = -1;
	int type = -1;
	virtual ~RenderTask() = default;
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

class RenderTooltip : public RenderTask {
public:
	std::string text;
	float x = 0.0f;
	float y = 0.0f;
	RenderTooltip() {
		type = RT_TOOLTIP;
		priority = 4;
	}
};

class RenderIcon : public RenderTask {
public:
	float x = 0.0f;
	float y = 0.0f;
	
	float size = 0.0f;
	std::vector<std::string> tex;
	RenderIcon() {
		type = RT_ICON;
		priority = 6;
	}
};