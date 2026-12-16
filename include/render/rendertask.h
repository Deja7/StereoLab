#pragma once
//#include "solids/solid.h"
#include <vector>
#include <string>
#include <utility>
#include <SFML/System/Vector3.hpp>
#include "utility/num.h"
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

struct TooltipPart {
	std::string text; 
	NP::Ptr expr;     

	static TooltipPart Text(std::string s) {
		TooltipPart p;
		p.text = std::move(s);
		return p;
	}
	static TooltipPart Math(NP::Ptr e) {
		TooltipPart p;
		p.expr = std::move(e);
		return p;
	}
};

class RenderTooltip : public RenderTask {
public:
	std::string text;
	NP::Ptr expr;                  // opcjonalne gotowe drzewo Var::Value (rysowane po prefiksie text)
	std::vector<TooltipPart> parts; // opcjonalna lista mieszanych segmentow tekst + NP::Ptr
	float x = 0.0f;
	float y = 0.0f;
	bool centerY = false;          // true => (x, y) to dokladny srodek ramki (zarowno w poziomie, jak i w pionie)
	unsigned int fontSize = 24;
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