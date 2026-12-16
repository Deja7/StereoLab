#pragma once

#include <SFML/Graphics/Color.hpp>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "utility/vec.h"
#include "control/ClickManager.h"
#include "render/rendertask.h"
#include "render/renderqueue.h"

#define TOOLGROUP_VIEW 0
#define TOOLGROUP_TOOLS 1

enum class ToolMode {
	Action, // jednorazowe klikniecie (nie zostaje active)
	Toggle, // przelacznik ON / OFF (np. Grid, Wireframe)
	Radio   // wzajemnie wykluczajace sie narzedzia w tej samej grupie (np. Select, Length, Angle)
};

class Tool : public Clickable {
public:
	std::string tex;
	float x = 0.0f;
	float y = 0.0f;
	float size = 64.0f;
	bool enabled = false;
	bool active = false;
	int group = -1;
	ToolMode mode = ToolMode::Toggle;

	std::function<void(bool)> onExecute;
	std::function<void(Tool*)> onRadioSelect;

	ClickZoneCircle czc;

	Tool() {
		syncClickZone();
	}

	Tool(std::string texName, float px, float py, float iconSize, int toolGroup,
		ToolMode toolMode, bool initialActive, std::function<void(bool)> callback)
		: tex(std::move(texName)),
		  x(px),
		  y(py),
		  size(iconSize),
		  active(initialActive),
		  group(toolGroup),
		  mode(toolMode),
		  onExecute(std::move(callback)) {
		syncClickZone();
	}

	~Tool() override {
		disable();
	}

	void syncClickZone() {
		czc.x = x;
		czc.y = y;
		czc.r = size / 1.8f;
		czc.target = this;
		czc.priority = ClickZoneCircle::UI_PRIORITY;
	}

	void setPosition(float px, float py) {
		x = px;
		y = py;
		syncClickZone();
	}

	void setSize(float iconSize) {
		size = iconSize;
		syncClickZone();
	}

	void enable() {
		syncClickZone();
		CM::Get().RegisterZone(&czc);
		enabled = true;
	}

	void disable() {
		CM::Get().RemoveZone(&czc);
		enabled = false;
	}

	void OnClick() override {
		if (mode == ToolMode::Toggle) {
			active = !active;
			if (onExecute) onExecute(active);
		}
		else if (mode == ToolMode::Action) {
			if (onExecute) onExecute(true);
		}
		else if (mode == ToolMode::Radio) {
			const bool changed = !active;
			if (onRadioSelect) {
				onRadioSelect(this);
			}
			else {
				active = true;
			}
			if (changed) {
				CM::Get().UnClickAll();
			}
			if (onExecute) onExecute(active);
		}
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

	std::vector<Tool*> tools;

	Tool* addTool(const std::string& tex, float x, float y, int group, ToolMode mode,
		bool initialActive, std::function<void(bool)> callback, float size = 64.0f) {
		auto tool = std::make_unique<Tool>(tex, x, y, size, group, mode, initialActive, std::move(callback));
		Tool* raw = tool.get();
		if (mode == ToolMode::Radio) {
			raw->onRadioSelect = [this](Tool* selected) {
				selectRadioTool(selected);
			};
		}
		ownedTools.push_back(std::move(tool));
		tools.push_back(raw);
		return raw;
	}

	Tool* addToggle(const std::string& tex, float x, float y, int group,
		bool initialActive, std::function<void(bool)> callback, float size = 64.0f) {
		return addTool(tex, x, y, group, ToolMode::Toggle, initialActive, std::move(callback), size);
	}

	Tool* addAction(const std::string& tex, float x, float y, int group,
		std::function<void()> callback, float size = 64.0f) {
		return addTool(tex, x, y, group, ToolMode::Action, false,
			[cb = std::move(callback)](bool) {
				if (cb) cb();
			},
			size);
	}

	Tool* addRadio(const std::string& tex, float x, float y, int group,
		bool initialActive, std::function<void(bool)> callback, float size = 64.0f) {
		Tool* t = addTool(tex, x, y, group, ToolMode::Radio, initialActive, std::move(callback), size);
		if (initialActive) {
			selectRadioTool(t);
		}
		return t;
	}

	void selectRadioTool(Tool* selected) {
		if (!selected) return;
		for (Tool* t : tools) {
			if (t && t->mode == ToolMode::Radio && t->group == selected->group) {
				t->active = (t == selected);
			}
		}
	}

	void hideAll() {
		for (Tool* t : tools) {
			if (t) t->disable();
		}
	}

	void enableGroup(int group) {
		for (Tool* t : tools) {
			if (t && t->group == group) t->enable();
		}
	}

	void disableGroup(int group) {
		for (Tool* t : tools) {
			if (t && t->group == group) t->disable();
		}
	}

	void drawEnabled() {
		for (Tool* t : tools) {
			if (t && t->enabled) t->draw();
		}
	}

	void clear() {
		hideAll();
		tools.clear();
		ownedTools.clear();
	}

private:
	std::vector<std::unique_ptr<Tool>> ownedTools;

	Interface() = default;
	~Interface() {
		clear();
	}

	Interface(const Interface&) = delete;
	Interface& operator=(const Interface&) = delete;
};
