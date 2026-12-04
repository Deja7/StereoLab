#pragma once
#include "solids/solid.h"

class RenderTask {
public:
	int priority = 3;
};

class RenderSolid : public RenderTask {
	Solid* solid;
};