#pragma once
#pragma once

#include <SFML/Graphics/Color.hpp>
#include <string>
#include <vector>
#include "utility/vec.h"
#include "control/ClickManager.h"
#include "render/rendertask.h"
#include "render/renderqueue.h"


#define TOOLGROUP_VIEW 0

class Tool : public Clickable {
public:
	std::string tex;
	float x = 0.0f;
	float y = 0.0f;
	float size = 64.0f;
	bool enabled = false;

	bool active = false;

	int group = -1;

	ClickZoneCircle czc;

	Tool() {
		czc.x = x;
		czc.y = y;
		czc.r = size / 1.8f;
		czc.target = this;
	}

	void enable() {
		CM::Get().RegisterZone((ClickZone*)&czc);
		enabled = true;
	}

	void disable(){
		CM::Get().RemoveZone((ClickZone*)&czc);
		enabled = false;
	}

	void draw() {
		RenderIcon* ri = new RenderIcon();
		ri->tex = active ? std::vector<std::string>{ tex, "Active" } : std::vector<std::string>{ tex };
		ri->x = x;
		ri->y = y;
		ri->size = size;
		RQ::Get().queue.push(ri);
	}
};

class Interface {
public:
	static Interface& Get() {
		static Interface instance;
		return instance;
	}

	std::vector<Tool*>tools;

	void hideAll() {
		for(Tool * t : tools) 
			t->disable();
	}

	void enableGroup(int group) {
		for(Tool * t : tools)
			if(t->group == group) t->enable();
	}

	void drawEnabled() {
		for (Tool* t : tools)
			if(t->enabled) t->draw();
	}

private:
	Interface() = default;

	Interface(const Interface&) = delete;
	Interface& operator=(const Interface&) = delete;
};
